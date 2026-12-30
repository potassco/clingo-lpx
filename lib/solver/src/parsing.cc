#include <algorithm>
#include <clingo-lpx/parsing.hh>
#include <clingo-lpx/util.hh>

#include <clingo/core.hh>
#include <clingo/symbol.hh>

#include <iterator>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <variant>

namespace ClingoLPX {

namespace {

constexpr auto dec_radix = 10;

template <typename T = void> [[nodiscard]] auto throw_syntax_error(char const *message = "Invalid Syntax") -> T {
    throw std::runtime_error(message);
}

void check_syntax(bool condition, char const *message = "Invalid Syntax") {
    if (!condition) {
        throw_syntax_error(message);
    }
}

[[nodiscard]] auto match(Clingo::TheoryTerm const &term, std::string_view name, size_t arity) -> bool {
    return (term.type() == Clingo::TheoryTermType::symbol && term.name() == name && arity == 0) ||
           (term.type() == Clingo::TheoryTermType::function && term.name() == name && term.arguments().size() == arity);
}

[[nodiscard]] auto is_string(std::string_view name) -> bool {
    return name.size() >= 2 && name.starts_with('"') && name.ends_with('"');
}

[[nodiscard]] auto is_string(Clingo::TheoryTerm const &term) -> bool {
    return term.type() == Clingo::TheoryTermType::symbol && is_string(term.name());
}

[[nodiscard]] auto evaluate_cmp(std::string_view rel) -> Relation {
    if (rel == "<=") {
        return Relation::LessEqual;
    }
    if (rel == ">=") {
        return Relation::GreaterEqual;
    }
    if (rel == "=") {
        return Relation::Equal;
    }
    if (rel == ">") {
        return Relation::Greater;
    }
    if (rel == "<") {
        return Relation::Less;
    }
    return throw_syntax_error<Relation>();
}

template <class F> struct EB {
    explicit EB(F &f) : f{f} {}
    auto operator()(Rational &&a, Rational &&b) -> Rational { return f(std::move(a), std::move(b)); }
    template <class A, class B> auto operator()([[maybe_unused]] A &&a, [[maybe_unused]] B &&b) -> Rational {
        return throw_syntax_error<Rational>("Invalid Syntax: arithmetic operations need numbers");
    }
    F &f;
};

struct EU {
    auto operator()(Rational &&a) -> std::variant<Rational, Clingo::Symbol> { return -std::move(a); }
    auto operator()(Clingo::Symbol const &a) -> std::variant<Rational, Clingo::Symbol> {
        if (a.type() == Clingo::SymbolType::function) {
            return Clingo::Function(lib, a.name(), a.arguments(), !a.is_positive());
        }
        return throw_syntax_error<Clingo::Symbol>("Invalid Syntax: invalid argument for unary minus");
    }
    Clingo::Library const &lib;
};

struct AS {
    auto operator()(Rational const &a) -> Clingo::Symbol {
        if (auto v = a.num().as_int(); a.den() == 1 && v) {
            return Clingo::Number(*v);
        }
        return throw_syntax_error<Clingo::Symbol>("Invalid Syntax: arguments must be integers or symbols");
    }
    auto operator()(Clingo::Symbol a) -> Clingo::Symbol { return a; }
};

[[nodiscard]] auto as_sym(std::variant<Rational, Clingo::Symbol> &&x) -> Clingo::Symbol {
    return std::visit(AS{}, std::move(x));
}

[[nodiscard]] auto as_num(std::string_view name) -> std::optional<Rational> {
    assert(is_string(name));
    name = name.substr(1, name.size() - 2);
    bool negative = name.starts_with('-');
    if (negative) {
        name = name.substr(1);
    }
    auto dot = name.find('.');
    auto lhs = (dot != std::string_view::npos) ? name.substr(0, dot) : name;
    auto rhs = (dot != std::string_view::npos) ? name.substr(dot + 1) : "0";
    auto is_digit = [](char c) -> bool { return c >= '0' && c <= '9'; };
    if (lhs.empty() || rhs.empty() || !std::ranges::all_of(lhs, is_digit) || !std::ranges::all_of(rhs, is_digit)) {
        return std::nullopt;
    }
    std::string a = {lhs.begin(), lhs.end()};
    if (auto dot = rhs.find_last_not_of('0'); dot != std::string_view::npos) {
        rhs = rhs.substr(0, dot + 1);
    }
    if (!rhs.empty()) {
        a.append(rhs.begin(), rhs.end());
        a += "/1";
        a.append(rhs.size(), '0');
    }
    // NOLINTNEXTLINE(cppcoreguidelines-avoid-magic-numbers)
    Rational n{a, dec_radix};
    if (negative) {
        n.neg();
    }
    n.canonicalize();
    return n;
}

[[nodiscard]] auto evaluate(Clingo::Library const &lib, bool num_str, Clingo::TheoryTerm const &term)
    -> std::variant<Rational, Clingo::Symbol>;

template <class F>
[[nodiscard]] auto evaluate(Clingo::Library const &lib, bool num_str, Clingo::TheoryTerm const &a,
                            Clingo::TheoryTerm const &b, F f) -> Rational {
    return std::visit(EB{f}, evaluate(lib, num_str, a), evaluate(lib, num_str, b));
}

auto evaluate(Clingo::Library const &lib, bool num_str, Clingo::TheoryTerm const &term)
    -> std::variant<Rational, Clingo::Symbol> {
    if (term.type() == Clingo::TheoryTermType::symbol) {
        auto name = term.name();
        if (num_str && is_string(name)) {
            if (auto res = as_num(name); res) {
                return *std::move(res);
            }
        }
        if (name.starts_with('"') || name.starts_with('#')) {
            return Clingo::parse_term(lib, name); // strings, #inf, and #sup
        }
        return Clingo::Function(lib, name, {});
    }

    if (term.type() == Clingo::TheoryTermType::number) {
        return Rational(term.number());
    }

    if (match(term, "+", 2)) {
        return evaluate(lib, num_str, term.arguments().front(), term.arguments().back(),
                        [](Rational &&a, Rational const &b) -> Rational { return std::move(a) + b; });
    }
    if (match(term, "-", 2)) {
        return evaluate(lib, num_str, term.arguments().front(), term.arguments().back(),
                        [](Rational &&a, Rational const &b) -> Rational { return std::move(a) - b; });
    }
    if (match(term, "*", 2)) {
        return evaluate(lib, num_str, term.arguments().front(), term.arguments().back(),
                        [](Rational &&a, Rational const &b) -> Rational { return std::move(a) * b; });
    }
    if (match(term, "/", 2)) {
        return evaluate(lib, num_str, term.arguments().front(), term.arguments().back(),
                        [](Rational &&a, Rational const &b) -> Rational {
                            check_syntax(b != 0, "Invalid Syntax: division by zero");
                            return std::move(a) / b;
                        });
    }

    if (match(term, "-", 1)) {
        return std::visit(EU{lib}, evaluate(lib, num_str, term.arguments().front()));
    }

    check_syntax(!match(term, "..", 2), "Invalid Syntax: unexpected operator ..");

    if (term.type() == Clingo::TheoryTermType::tuple || term.type() == Clingo::TheoryTermType::function) {
        auto args = std::vector<Clingo::Symbol>{};
        args.reserve(term.arguments().size());
        for (auto const &arg : term.arguments()) {
            args.emplace_back(as_sym(evaluate(lib, false, arg)));
        }
        return term.type() == Clingo::TheoryTermType::function ? Clingo::Function(lib, term.name(), args)
                                                               : Clingo::Tuple(lib, args);
    }

    return throw_syntax_error<Clingo::Symbol>("Invalid Syntax: unexpected term");
}

struct EvaluateVar {
    auto operator()([[maybe_unused]] Rational const &a) -> Clingo::Symbol {
        return throw_syntax_error<Clingo::Symbol>("Invalid Syntax: variable expected");
    }
    auto operator()(Clingo::Symbol a) -> Clingo::Symbol {
        check_syntax(a.type() != Clingo::SymbolType::infimum && a.type() != Clingo::SymbolType::supremum,
                     "Invalid Syntax: #inf and #sup are not variables");
        return a;
    }
};

[[nodiscard]] auto evaluate_var(Clingo::Library const &lib, Clingo::TheoryTerm const &term) -> Clingo::Symbol {
    return std::visit(EvaluateVar{}, evaluate(lib, false, term));
}

struct EvaluateNum {
    auto operator()(Rational &&a) -> Rational { return std::move(a); }
    auto operator()([[maybe_unused]] Clingo::Symbol &&a) -> Rational {
        return throw_syntax_error<Rational>("Invalid Syntax: number expected");
    }
};

[[nodiscard]] auto evaluate_num(Clingo::Library const &lib, Clingo::TheoryTerm const &term) -> Rational {
    return std::visit(EvaluateNum{}, evaluate(lib, true, term));
}

//! Negate the coefficients of the terms starting at the given position.
void negate_from(std::vector<Term> &terms, size_t pos) {
    for (auto it = terms.begin() + static_cast<ptrdiff_t>(pos), ie = terms.end(); it != ie; ++it) {
        it->co.neg();
    }
}

//! Add a number or a variable with coefficient 1 or -1 to the terms.
void add_term(std::vector<Term> &terms, std::variant<Rational, Clingo::Symbol> x, bool negative) {
    if (auto *num = std::get_if<Rational>(&x)) {
        if (negative) {
            num->neg();
        }
        terms.emplace_back(Term{std::move(*num), constant_symbol()});
    } else {
        terms.emplace_back(Term{Rational{negative ? -1 : 1}, EvaluateVar{}(std::get<Clingo::Symbol>(x))});
    }
}

auto parse_diff_elem(Clingo::Library const &lib, Clingo::TheoryTerm const &term) -> std::vector<Term> {
    check_syntax(match(term, "-", 2), "Invalid Syntax: invalid difference constraint");
    std::vector<Term> res;
    auto args = term.arguments();
    add_term(res, evaluate(lib, true, args.front()), false);
    add_term(res, evaluate(lib, true, args.back()), true);
    return res;
}

void parse_sum_elem(Clingo::Library const &lib, Clingo::TheoryTerm const &term, std::vector<Term> &res) {
    if (term.type() == Clingo::TheoryTermType::number) {
        res.emplace_back(Term{term.number(), constant_symbol()});
    } else if (match(term, "+", 2)) {
        auto args = term.arguments();
        parse_sum_elem(lib, args.front(), res);
        parse_sum_elem(lib, args.back(), res);
    } else if (match(term, "-", 2)) {
        auto args = term.arguments();
        parse_sum_elem(lib, args.front(), res);
        auto pos = res.size();
        parse_sum_elem(lib, args.back(), res);
        negate_from(res, pos);
    } else if (match(term, "-", 1)) {
        auto pos = res.size();
        parse_sum_elem(lib, term.arguments().front(), res);
        negate_from(res, pos);
    } else if (match(term, "+", 1)) {
        parse_sum_elem(lib, term.arguments().front(), res);
    } else if (match(term, "*", 2)) {
        auto args = term.arguments();
        std::vector<Term> lhs;
        std::vector<Term> rhs;
        parse_sum_elem(lib, args.front(), lhs);
        parse_sum_elem(lib, args.back(), rhs);
        for (auto &[l_co, l_var] : lhs) {
            for (auto &[r_co, r_var] : rhs) {
                check_syntax(is_constant(l_var) || is_constant(r_var), "Invalid Syntax: nonlinear term");
                auto var = is_constant(l_var) ? r_var : l_var;
                res.emplace_back(Term{l_co * r_co, var});
            }
        }
    } else if (match(term, "/", 2)) {
        auto args = term.arguments();
        std::vector<Term> lhs;
        parse_sum_elem(lib, args.front(), lhs);
        auto rhs = evaluate_num(lib, args.back());
        check_syntax(rhs != 0, "Invalid Syntax: division by zero");
        for (auto &[co, var] : lhs) {
            res.emplace_back(Term{std::move(co) / rhs, var});
        }
    } else if (is_string(term)) {
        if (auto num = as_num(term.name())) {
            res.emplace_back(Term{*num, constant_symbol()});
        } else {
            res.emplace_back(Term{1, evaluate_var(lib, term)});
        }
    } else if (term.type() == Clingo::TheoryTermType::symbol || term.type() == Clingo::TheoryTermType::function ||
               term.type() == Clingo::TheoryTermType::tuple) {
        res.emplace_back(Term{1, evaluate_var(lib, term)});
    } else {
        throw_syntax_error("Invalid Syntax: invalid sum constraint");
    }
}

//! Get the variable that is equal to var if the literal is true and zero otherwise.
[[nodiscard]] auto conditional_var(VarMap &var_map, std::vector<Inequality> &iqs, Clingo::Symbol const &var,
                                   Clingo::SolverLiteral lit) -> Clingo::Symbol {
    auto [it, added] =
        var_map.try_emplace(std::make_pair(var, lit), Clingo::Number(safe_cast<int>(var_map.size() + 1)));
    if (added) {
        iqs.emplace_back(Inequality{{{1, it->second}}, 0, Relation::Equal, -lit});
        if (!is_constant(var)) {
            iqs.emplace_back(Inequality{{{1, it->second}, {-1, var}}, 0, Relation::Equal, lit});
        } else {
            iqs.emplace_back(Inequality{{{1, it->second}}, 1, Relation::Equal, lit});
        }
    }
    return it->second;
}

[[nodiscard]] auto parse_sum_elems(Clingo::Library const &lib, LitMapper const &mapper, VarMap &var_map,
                                   std::vector<Inequality> &iqs, std::span<Clingo::TheoryElement const> elements)
    -> std::vector<Term> {
    std::vector<Term> lhs;
    for (auto &&elem : elements) {
        // the remaining terms of the tuple are added by rewrite() to ensure multiset semantics
        auto tup = elem.tuple();
        check_syntax(!tup.empty());
        auto term = tup.front();
        size_t n = lhs.size();
        parse_sum_elem(lib, term, lhs);
        if (auto cond_id = elem.condition_id(); cond_id) {
            auto cond_lit = mapper(cond_id);
            for (auto it = lhs.begin() + static_cast<ptrdiff_t>(n), ie = lhs.end(); it != ie; ++it) {
                it->var = conditional_var(var_map, iqs, it->var, cond_lit);
            }
        }
    }
    return lhs;
}

auto simplify(std::unordered_map<Clingo::Symbol, Term &> &cos, std::vector<Term> &terms) -> Rational {
    auto ib = terms.begin();
    auto ie = terms.end();

    auto rhs = Rational{0};
    // combine cofficients
    cos.clear();
    std::for_each(ib, ie, [&cos, &rhs](Term &term) -> void {
        if (is_constant(term.var)) {
            rhs -= term.co;
            term.co = 0;
        } else if (auto [jt, res] = cos.emplace(term.var, term); !res) {
            jt->second.co += term.co;
            term.co = 0;
        }
    });

    // remove terms with zero coeffcients
    terms.erase(std::remove_if(ib, ie, [](Term const &term) -> bool { return term.co == 0; }), ie);

    return rhs;
}

[[nodiscard]] auto negate_cmp(std::string_view rel) -> std::string_view {
    if (rel == "<=") {
        return ">";
    }
    if (rel == ">=") {
        return "<";
    }
    if (rel == "<") {
        return ">=";
    }
    if (rel == ">") {
        return "<=";
    }
    if (rel == "=") {
        return "!=";
    }
    if (rel == "!=") {
        return "=";
    }
    return throw_syntax_error<std::string_view>();
}

//! Add the constraint lhs rel rhs implied by lit to the inequalities.
void add_constraint(LitSplitter const &split, std::vector<Inequality> &iqs, std::vector<Term> lhs, Rational rhs,
                    std::string_view rel, Clingo::ProgramLiteral lit) {
    if (rel == "!=") {
        check_syntax(split != nullptr, "relation != not enabled (try option --rewrite-constraints)");
        auto [lt, gt] = split(lit);
        iqs.emplace_back(Inequality{lhs, rhs, Relation::Less, lt});
        iqs.emplace_back(Inequality{std::move(lhs), std::move(rhs), Relation::Greater, gt});
    } else {
        iqs.emplace_back(Inequality{std::move(lhs), std::move(rhs), evaluate_cmp(rel), lit});
    }
}

//! Add the inequality lhs rel rhs to the inequalities.
//!
//! The terms of the right-hand side are moved to the left and the constants
//! to the right. Constraints in bodies are equivalent to their literal.
void add_inequality(Clingo::Library const &lib, std::unordered_map<Clingo::Symbol, Term &> &cos,
                    LitSplitter const &split, std::vector<Inequality> &iqs, std::vector<Term> lhs, std::string_view rel,
                    Clingo::TheoryTerm const &rhs, Clingo::ProgramLiteral lit, bool body) {
    auto pos = lhs.size();
    parse_sum_elem(lib, rhs, lhs);
    negate_from(lhs, pos);
    auto bound = simplify(cos, lhs);
    if (body) {
        check_syntax(split != nullptr, "constraints in rule bodies not enabled (try option --rewrite-constraints)");
        add_constraint(split, iqs, lhs, bound, negate_cmp(rel), -lit);
    }
    add_constraint(split, iqs, std::move(lhs), std::move(bound), rel, lit);
}

//! Add the constraints restricting var to the union of the intervals in elems.
//!
//! For each gap between two intervals, the literal of the atom is split into
//! a literal for values below and a literal for values above the gap. Like
//! the literals in an order encoding, the literals for values above the gaps
//! are connected by implications from right to left.
void add_dom(Clingo::Library const &lib, LitSplitter const &split, LitImplier const &implies,
             std::vector<Inequality> &iqs, Clingo::TheoryElementVector const &elems, Clingo::Symbol const &var,
             Clingo::ProgramLiteral lit) {
    auto intervals = std::vector<std::pair<Rational, Rational>>{};
    for (auto &&elem : elems) {
        auto tuple = elem.tuple();
        check_syntax(tuple.size() == 1 && elem.condition().empty(), "&dom expects intervals or numbers");
        auto const &term = tuple.front();
        if (match(term, "..", 2)) {
            auto args = term.arguments();
            auto lower = evaluate_num(lib, args.front());
            auto upper = evaluate_num(lib, args.back());
            if (lower <= upper) {
                intervals.emplace_back(std::move(lower), std::move(upper));
            }
        } else {
            auto value = evaluate_num(lib, term);
            intervals.emplace_back(value, value);
        }
    }
    if (intervals.empty()) {
        iqs.emplace_back(Inequality{{}, Rational{-1}, Relation::LessEqual, lit});
        return;
    }
    // sort and merge overlapping intervals
    std::ranges::sort(intervals);
    auto merged = std::vector<std::pair<Rational, Rational>>{};
    for (auto &interval : intervals) {
        if (!merged.empty() && interval.first <= merged.back().second) {
            merged.back().second = std::max(merged.back().second, interval.second);
        } else {
            merged.emplace_back(std::move(interval));
        }
    }
    check_syntax(merged.size() == 1 || split != nullptr,
                 "&dom with several intervals not enabled (try option --rewrite-constraints)");
    iqs.emplace_back(Inequality{{{1, var}}, merged.back().second, Relation::LessEqual, lit});
    iqs.emplace_back(Inequality{{{1, var}}, merged.front().first, Relation::GreaterEqual, lit});
    auto prev = std::optional<Clingo::ProgramLiteral>{};
    for (auto it = merged.begin(), ie = merged.end() - 1; it != ie; ++it) {
        auto [below, above] = split(lit);
        iqs.emplace_back(Inequality{{{1, var}}, it->second, Relation::LessEqual, below});
        iqs.emplace_back(Inequality{{{1, var}}, std::next(it)->first, Relation::GreaterEqual, above});
        if (prev.has_value()) {
            implies(above, *prev);
        }
        prev = above;
    }
}

// NOLINTBEGIN(bugprone-unchecked-optional-access)

//! Add the constraint or directive represented by the given atom.
void parse_atom(Clingo::Library const &lib, Clingo::TheoryAtom const &atom, LitMapper const &mapper,
                LitSplitter const &split, LitImplier const &implies, VarMap &var_map,
                std::unordered_map<Clingo::Symbol, Term &> &cos, std::vector<Inequality> &iqs,
                std::vector<Term> &objective, std::vector<Clingo::Symbol> &integers) {
    auto name = atom.name();
    if (match(name, "dom", 0)) {
        auto guard = atom.guard();
        check_syntax(guard.has_value(), "&dom constraints need guards");
        add_dom(lib, split, implies, iqs, atom.elements(), evaluate_var(lib, guard->second), mapper(atom.literal()));
    } else if (match(name, "diff", 0) || match(name, "__diff_b", 0)) {
        auto guard = atom.guard();
        auto elems = atom.elements();
        check_syntax(guard.has_value() && elems.size() == 1, "&diff invalid difference constraint");
        auto tuple = elems.front().tuple();
        check_syntax(tuple.size() == 1 && elems.front().condition().empty(), "&diff invalid difference constraint");
        add_inequality(lib, cos, split, iqs, parse_diff_elem(lib, tuple.front()), guard->first, guard->second,
                       mapper(atom.literal()), match(name, "__diff_b", 0));
    } else if (match(name, "sum", 0) || match(name, "__sum_b", 0)) {
        auto guard = atom.guard();
        check_syntax(guard.has_value(), "&sum constraints need guards");
        auto lhs = parse_sum_elems(lib, mapper, var_map, iqs, atom.elements());
        add_inequality(lib, cos, split, iqs, std::move(lhs), guard->first, guard->second, mapper(atom.literal()),
                       match(name, "__sum_b", 0));
    } else if (match(name, "minimize", 0) || match(name, "maximize", 0)) {
        auto lhs = parse_sum_elems(lib, mapper, var_map, iqs, atom.elements());
        if (match(name, "minimize", 0)) {
            negate_from(lhs, 0);
        }
        // make sure that there is an objective even if there are no elements
        objective.emplace_back(Term{0, constant_symbol()});
        std::ranges::move(lhs, std::back_inserter(objective));
    } else if (match(name, "int", 0)) {
        for (auto &&elem : atom.elements()) {
            auto tuple = elem.tuple();
            check_syntax(tuple.size() == 1 && elem.condition().empty(), "&int expects variables");
            integers.emplace_back(evaluate_var(lib, tuple.front()));
        }
    }
}

// NOLINTEND(bugprone-unchecked-optional-access)

//! Get a string representation of an atom for error messages.
//!
//! This removes the tag added to atoms in bodies by rewrite().
auto to_string(Clingo::TheoryAtom const &atom) -> std::string {
    auto str = atom.to_string();
    for (std::string_view tagged : {"&__sum_b", "&__diff_b"}) {
        if (str.starts_with(tagged)) {
            str.erase(tagged.size() - 2, 2);
            str.erase(1, 2);
        }
    }
    return str;
}

void parse_theory(Clingo::Library const &lib, Clingo::TheoryBase const &theory, LitMapper const &mapper,
                  LitSplitter const &split, LitImplier const &implies, VarMap &var_map, std::vector<Inequality> &iqs,
                  std::vector<Term> &objective, std::vector<Clingo::Symbol> &integers) {
    std::unordered_map<Clingo::Symbol, Term &> cos;
    for (auto &&atom : theory) {
        try {
            parse_atom(lib, atom, mapper, split, implies, var_map, cos, iqs, objective, integers);
        } catch (std::runtime_error const &e) {
            throw std::runtime_error(std::string{e.what()} + "\n  in " + to_string(atom));
        }
    }
    // The objective is a variable in the tableau. Hence, a constant is
    // represented by a variable that is always one. This variable is also used
    // to keep the objective if all terms cancel.
    if (!objective.empty()) {
        auto add_constant = [&](Rational co) -> void {
            objective.emplace_back(
                Term{std::move(co), conditional_var(var_map, iqs, constant_symbol(), mapper(std::nullopt))});
        };
        if (auto rhs = simplify(cos, objective); rhs != 0) {
            add_constant(-rhs);
            std::ignore = simplify(cos, objective);
        }
        if (objective.empty()) {
            add_constant(0);
        }
    }
}

} // namespace

void evaluate_theory(Clingo::Library const &lib, Clingo::TheoryBase const &theory, LitMapper const &mapper,
                     LitSplitter const &split, LitImplier const &implies, VarMap &var_map, std::vector<Inequality> &iqs,
                     std::vector<Term> &objective, std::vector<Clingo::Symbol> &integers) {
    parse_theory(lib, theory, mapper, split, implies, var_map, iqs, objective, integers);
}

namespace {

using VarSet = std::set<std::string_view>;

void collect_variables(VarSet &vars, Clingo::AST::Node const &ast) {
    using namespace Clingo::AST;
    if (ast.type() == NodeType::term_variable || ast.type() == NodeType::theory_term_variable) {
        vars.emplace(ast.string(Attribute::name));
    } else {
        ast.accept([&vars](Node const &child) -> void { collect_variables(vars, child); });
    }
}

auto collect_variables(std::span<Clingo::AST::Node const> nodes) -> VarSet {
    VarSet vars;
    for (auto const &node : nodes) {
        collect_variables(vars, node);
    }
    return vars;
}

//! Unpool literals and terms.
class Unpooler {
  public:
    explicit Unpooler(Clingo::Library const &lib) : lib_{&lib} {}

    //! Unpool a sequence of nodes into all combinations of unpooled nodes.
    [[nodiscard]] auto unpool(std::span<Clingo::AST::Node const> nodes) const
        -> std::vector<std::vector<Clingo::AST::Node>> {
        using namespace Clingo::AST;
        std::vector<std::vector<Node>> result(1);
        for (auto const &node : nodes) {
            auto unpooled = unpool(node);
            std::vector<std::vector<Node>> next;
            next.reserve(result.size() * unpooled.size());
            for (auto const &partial : result) {
                for (auto const &elem : unpooled) {
                    next.emplace_back(partial);
                    next.back().emplace_back(elem);
                }
            }
            result = std::move(next);
        }
        return result;
    }

    //! Unpool a single node.
    [[nodiscard]] auto unpool(Clingo::AST::Node const &node) const -> std::vector<Clingo::AST::Node> {
        using namespace Clingo::AST;
        auto const &lib = *lib_;
        std::vector<Node> result;
        switch (node.type()) {
            case NodeType::argument_tuple: {
                for (auto const &args : unpool(node.nodes(Attribute::arguments))) {
                    result.emplace_back(Node::create<NodeType::argument_tuple>(lib, args));
                }
                break;
            }
            case NodeType::right_guard: {
                for (auto const &term : unpool(node.node(Attribute::term))) {
                    result.emplace_back(node.update<NodeType::right_guard>(lib, [&]<Attribute Attr>() -> auto {
                        if constexpr (Attr == Attribute::term) {
                            return term;
                        }
                    }));
                }
                break;
            }
            case NodeType::term_function: {
                for (auto const &pool : node.nodes(Attribute::pool)) {
                    for (auto const &args : unpool(pool)) {
                        result.emplace_back(node.update<NodeType::term_function>(lib, [&]<Attribute Attr>() -> auto {
                            if constexpr (Attr == Attribute::pool) {
                                return std::vector{args};
                            }
                        }));
                    }
                }
                break;
            }
            case NodeType::term_format_string: {
                for (auto const &fields : unpool(node.nodes(Attribute::elements))) {
                    result.emplace_back(node.update<NodeType::term_format_string>(lib, [&]<Attribute Attr>() -> auto {
                        if constexpr (Attr == Attribute::elements) {
                            return fields;
                        }
                    }));
                }
                break;
            }
            case NodeType::format_field_expression: {
                for (auto const &term : unpool(node.node(Attribute::left))) {
                    result.emplace_back(
                        node.update<NodeType::format_field_expression>(lib, [&]<Attribute Attr>() -> auto {
                            if constexpr (Attr == Attribute::left) {
                                return term;
                            }
                        }));
                }
                break;
            }
            case NodeType::term_absolute: {
                for (auto const &pool : node.nodes(Attribute::pool)) {
                    for (auto const &term : unpool(pool)) {
                        result.emplace_back(node.update<NodeType::term_absolute>(lib, [&]<Attribute Attr>() -> auto {
                            if constexpr (Attr == Attribute::pool) {
                                return std::vector{term};
                            }
                        }));
                    }
                }
                break;
            }
            case NodeType::term_tuple: {
                for (auto const &pool : node.nodes(Attribute::pool)) {
                    for (auto const &args : unpool(pool)) {
                        result.emplace_back(node.update<NodeType::term_tuple>(lib, [&]<Attribute Attr>() -> auto {
                            if constexpr (Attr == Attribute::pool) {
                                return std::vector{args};
                            }
                        }));
                    }
                }
                break;
            }
            case NodeType::term_unary_operation: {
                for (auto const &rhs : unpool(node.node(Attribute::right))) {
                    result.emplace_back(node.update<NodeType::term_unary_operation>(lib, [&]<Attribute Attr>() -> auto {
                        if constexpr (Attr == Attribute::right) {
                            return rhs;
                        }
                    }));
                }
                break;
            }
            case NodeType::term_binary_operation: {
                for (auto const &lhs : unpool(node.node(Attribute::left))) {
                    for (auto const &rhs : unpool(node.node(Attribute::right))) {
                        result.emplace_back(
                            node.update<NodeType::term_binary_operation>(lib, [&]<Attribute Attr>() -> auto {
                                if constexpr (Attr == Attribute::left) {
                                    return lhs;
                                }
                                if constexpr (Attr == Attribute::right) {
                                    return rhs;
                                }
                            }));
                    }
                }
                break;
            }
            case NodeType::literal_comparison: {
                for (auto const &lhs : unpool(node.node(Attribute::left))) {
                    for (auto const &rhs : unpool(node.nodes(Attribute::right))) {
                        result.emplace_back(
                            node.update<NodeType::literal_comparison>(lib, [&]<Attribute Attr>() -> auto {
                                if constexpr (Attr == Attribute::left) {
                                    return lhs;
                                }
                                if constexpr (Attr == Attribute::right) {
                                    return rhs;
                                }
                            }));
                    }
                }
                break;
            }
            case NodeType::literal_symbolic: {
                for (auto const &atom : unpool(node.node(Attribute::atom))) {
                    result.emplace_back(node.update<NodeType::literal_symbolic>(lib, [&]<Attribute Attr>() -> auto {
                        if constexpr (Attr == Attribute::atom) {
                            return atom;
                        }
                    }));
                }
                break;
            }
            default: {
                // nodes without pools
                result.emplace_back(node);
                break;
            }
        }
        return result;
    }

  private:
    Clingo::Library const *lib_;
};

//! Replace intervals, external functions, and anonymous variables in positive
//! literals in the condition of an element by fresh variables.
//!
//! Intervals and external functions are bound by additional comparisons. This
//! way, the fresh variables can be added to the tuple of the element.
auto lift(Clingo::Library const &lib, Clingo::AST::Node const &elem) -> Clingo::AST::Node {
    using namespace Clingo::AST;
    std::vector<Node> lifted;
    int number = 0;
    bool positive = false;
    auto fresh = [&](Node const &node) -> Node {
        return Node::create<NodeType::term_variable>(lib, node.location(Attribute::location),
                                                     "__LPX_" + std::to_string(number++), false);
    };
    Transformer trans = [&](Node const &node) -> std::optional<Node> {
        auto type = node.type();
        auto outer = positive;
        if (type == NodeType::literal_symbolic || type == NodeType::literal_comparison ||
            type == NodeType::literal_boolean) {
            positive = type == NodeType::literal_symbolic && node.number(Attribute::sign) == Sign::no_sign;
        }
        auto sub = node.accept(lib, trans);
        positive = outer;
        auto const &cur = sub.has_value() ? *sub : node;
        if ((type == NodeType::term_binary_operation &&
             cur.number(Attribute::operator_type) == BinaryOperator::interval) ||
            (type == NodeType::term_function && cur.number(Attribute::external) == 1)) {
            auto var = fresh(cur);
            auto guard = std::vector{Node::create<NodeType::right_guard>(lib, Clingo::AST::Relation::equal, cur)};
            lifted.emplace_back(Node::create<NodeType::literal_comparison>(lib, cur.location(Attribute::location),
                                                                           Sign::no_sign, var, guard));
            return var;
        }
        if (positive && type == NodeType::term_variable && cur.number(Attribute::anonymous) == 1) {
            return fresh(cur);
        }
        return sub;
    };
    auto condition = elem.nodes(Attribute::condition);
    bool changed = false;
    for (auto &lit : condition) {
        if (auto res = trans(lit); res.has_value()) {
            lit = *res;
            changed = true;
        }
    }
    if (!changed) {
        return elem;
    }
    condition.insert(condition.end(), lifted.begin(), lifted.end());
    return elem.update<NodeType::theory_atom_element>(lib, [&]<Attribute Attr>() -> auto {
        if constexpr (Attr == Attribute::condition) {
            return condition;
        }
    });
}

//! Rewrite the elements of a theory atom to obtain multiset semantics.
//!
//! Since the elements of theory atoms form a set, the grounder merges
//! identical elements. To count each element and each of its ground instances
//! separately, the index of the element and the variables of its condition
//! not occurring in its term are appended to its tuple. Pools in conditions
//! are unpooled before and intervals, external functions, and anonymous
//! variables are replaced by named variables.
//!
//! Furthermore, the grounder merges identical theory atoms. For objective
//! directives, the directive number and the parameters of the program part
//! are appended to the tuples to keep directives and instances of program
//! parts apart.
template <Clingo::AST::NodeType T>
auto rewrite_elements(Clingo::Library const &lib, Clingo::AST::Node const &atom, std::optional<size_t> directive,
                      std::span<std::string const> params) -> Clingo::AST::Node {
    using namespace Clingo::AST;
    auto unpooler = Unpooler{lib};
    std::vector<Node> elems;
    for (auto const &elem : atom.nodes(Attribute::elements)) {
        for (auto const &condition : unpooler.unpool(elem.nodes(Attribute::condition))) {
            elems.emplace_back(lift(lib, elem.update<NodeType::theory_atom_element>(lib, [&]<Attribute Attr>() -> auto {
                if constexpr (Attr == Attribute::condition) {
                    return condition;
                }
            })));
        }
    }
    bool enumerate = elems.size() > 1;
    for (size_t i = 0; i < elems.size(); ++i) {
        auto &elem = elems[i];
        auto tuple = elem.nodes(Attribute::tuple);
        check_syntax(tuple.size() == 1, "Invalid Syntax: theory elements must consist of a single term");
        auto vars = collect_variables(elem.nodes(Attribute::condition));
        for (auto const &name : collect_variables(tuple)) {
            vars.erase(name);
        }
        if (!enumerate && vars.empty() && !directive.has_value()) {
            continue;
        }
        auto loc = tuple.front().location(Attribute::location);
        if (directive.has_value()) {
            tuple.emplace_back(
                Node::create<NodeType::theory_term_symbolic>(lib, loc, Clingo::Number(safe_cast<int>(*directive))));
            for (auto const &param : params) {
                tuple.emplace_back(
                    Node::create<NodeType::theory_term_symbolic>(lib, loc, Clingo::Function(lib, param, {})));
            }
        }
        if (enumerate) {
            tuple.emplace_back(
                Node::create<NodeType::theory_term_symbolic>(lib, loc, Clingo::Number(safe_cast<int>(i))));
        }
        for (auto const &name : vars) {
            tuple.emplace_back(Node::create<NodeType::theory_term_variable>(lib, loc, name, false));
        }
        elem = elem.update<NodeType::theory_atom_element>(lib, [&]<Attribute Attr>() -> auto {
            if constexpr (Attr == Attribute::tuple) {
                return tuple;
            }
        });
    }
    return atom.template update<T>(lib, [&]<Attribute Attr>() -> auto {
        if constexpr (Attr == Attribute::elements) {
            return elems;
        }
    });
}

//! Get the name of a theory atom without arguments.
auto theory_name(Clingo::AST::Node const &name) -> std::optional<std::string_view> {
    using namespace Clingo::AST;
    if (name.type() == NodeType::term_symbolic) {
        auto sym = name.symbol(Attribute::symbol);
        if (sym.type() == Clingo::SymbolType::function && sym.arguments().empty()) {
            return sym.name();
        }
    }
    if (name.type() == NodeType::term_function && name.number(Attribute::external) == 0) {
        auto pool = name.nodes(Attribute::pool);
        if (pool.size() == 1 && pool.front().nodes(Attribute::arguments).empty()) {
            return name.string(Attribute::name);
        }
    }
    return std::nullopt;
}

//! Rename a theory atom name as returned by theory_name.
auto rename(Clingo::Library const &lib, Clingo::AST::Node const &name, std::string const &str) -> Clingo::AST::Node {
    using namespace Clingo::AST;
    if (name.type() == NodeType::term_symbolic) {
        return Node::create<NodeType::term_symbolic>(lib, name.location(Attribute::location),
                                                     Clingo::Function(lib, str, {}));
    }
    return name.update<NodeType::term_function>(lib, [&]<Attribute Attr>() -> auto {
        if constexpr (Attr == Attribute::name) {
            return str;
        }
    });
}

//! Rewrite the elements of sum-like theory atoms and tag sum and diff
//! constraints in bodies.
template <Clingo::AST::NodeType T>
auto rewrite_atom(Clingo::Library const &lib, Clingo::AST::Node const &atom, RewriteState &state)
    -> std::optional<Clingo::AST::Node> {
    using namespace Clingo::AST;
    auto name = theory_name(atom.node(Attribute::name));
    if (!name.has_value() || (*name != "sum" && *name != "diff" && *name != "minimize" && *name != "maximize")) {
        return std::nullopt;
    }
    auto directive = std::optional<size_t>{};
    if (*name == "minimize" || *name == "maximize") {
        directive = state.directives++;
    }
    auto res = rewrite_elements<T>(lib, atom, directive, state.params);
    if (T == NodeType::body_theory_atom && (*name == "sum" || *name == "diff")) {
        auto tagged = rename(lib, atom.node(Attribute::name), "__" + std::string{*name} + "_b");
        res = res.template update<T>(lib, [&]<Attribute Attr>() -> auto {
            if constexpr (Attr == Attribute::name) {
                return tagged;
            }
        });
    }
    return res;
}

} // namespace

void rewrite(Clingo::Library const &lib, Clingo::AST::Node const &ast, RewriteState &state, NodeCallback const &cb) {
    using namespace Clingo::AST;
    if (ast.type() == NodeType::statement_program) {
        auto params = ast.strings(Attribute::arguments);
        state.params.assign(params.begin(), params.end());
    }
    Transformer trans = [&](Node const &node) -> std::optional<Node> {
        if (node.type() == NodeType::body_theory_atom) {
            return rewrite_atom<NodeType::body_theory_atom>(lib, node, state);
        }
        if (node.type() == NodeType::head_theory_atom) {
            return rewrite_atom<NodeType::head_theory_atom>(lib, node, state);
        }
        return node.accept(lib, trans);
    };
    auto res = trans(ast);
    cb(res.has_value() ? *res : ast);
}

} // namespace ClingoLPX
