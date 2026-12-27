#include <algorithm>
#include <clingo-lpx/parsing.hh>

#include <clingo/ast.hh>
#include <clingo/control.hh>
#include <clingo/core.hh>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <sstream>

namespace ClingoLPX::Test {

namespace {

template <typename T> auto str(T &&x) -> std::string {
    std::ostringstream oss;
    oss << std::forward<T>(x);
    return oss.str();
}

struct Fixture {
    Fixture() { ctl.parse_string(THEORY); }
    auto evaluate(std::string_view prg) {
        ctl.parse_string(prg);
        ctl.ground();
        evaluate_theory(lib, ctl.base().theory(), Fixture::mapper, Fixture::split, Fixture::implies, vars, eqs,
                        objective, integers);
    }
    static auto mapper(std::optional<Clingo::ProgramLiteral> lit) -> Clingo::ProgramLiteral {
        static_cast<void>(lit);
        return 1;
    };
    static auto split(Clingo::ProgramLiteral lit) -> std::pair<Clingo::ProgramLiteral, Clingo::ProgramLiteral> {
        static_cast<void>(lit);
        return {2, 3};
    };
    static void implies(Clingo::ProgramLiteral a, Clingo::ProgramLiteral b) {
        static_cast<void>(a);
        static_cast<void>(b);
    };

    Clingo::Library lib;
    Clingo::Control ctl{lib};
    VarMap vars;
    std::vector<Inequality> eqs;
    std::vector<Term> objective;
    std::vector<Clingo::Symbol> integers;
};

} // namespace

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
TEST_CASE_METHOD(Fixture, "parsing simple") {
    evaluate("&sum { x2; x3 } >= 10.\n");
    REQUIRE(eqs.size() == 1);
    REQUIRE(objective.empty());
    REQUIRE(str(eqs.front()) == "x2 + x3 >= 10");
}

TEST_CASE_METHOD(Fixture, "parsing disequality") {
    evaluate("&sum { x } != 1.\n");
    REQUIRE(eqs.size() == 2);
    REQUIRE(str(eqs[0]) == "x < 1");
    REQUIRE(eqs[0].lit == 2);
    REQUIRE(str(eqs[1]) == "x > 1");
    REQUIRE(eqs[1].lit == 3);
}

TEST_CASE_METHOD(Fixture, "parsing sign") {
    evaluate("&sum { -x } <= 0.\n");
    REQUIRE(eqs.size() == 1);
    REQUIRE(objective.empty());
    REQUIRE(str(eqs.front()) == "-x <= 0");
}

TEST_CASE_METHOD(Fixture, "parsing rational") {
    evaluate("&sum {  -x; -2/(-3)*y } = -1.\n");
    REQUIRE(eqs.size() == 1);
    REQUIRE(objective.empty());
    REQUIRE(str(eqs.front()) == "-x + 2/3*y = -1");
}

TEST_CASE_METHOD(Fixture, "parsing objective") {
    evaluate("&minimize { 3*x }. &maximize { -y }.");
    REQUIRE(eqs.empty());
    REQUIRE(objective.size() == 2);
    std::ranges::sort(
        objective, [](auto &a, auto &b) -> auto { return std::make_pair(a.var, a.co) < std::make_pair(b.var, b.co); });
    REQUIRE(str(Inequality{objective, 0, Relation::Equal, 0}) == "-3*x + -y = 0");
}

TEST_CASE_METHOD(Fixture, "parsing complex") {
    evaluate("&sum { 2*(x+3*y)/7; 10 } = x*3-z.\n");
    REQUIRE(eqs.size() == 1);
    REQUIRE(objective.empty());
    REQUIRE(str(eqs.front()) == "-19/7*x + 6/7*y + z = -10");
}

TEST_CASE_METHOD(Fixture, "parsing integer") {
    evaluate("&int { x; y(1) }. &int { x }. &sum { x; z } >= 1.");
    REQUIRE(eqs.size() == 1);
    REQUIRE(integers.size() == 3);
    std::ranges::sort(integers);
    REQUIRE(str(integers[0]) == "x");
    REQUIRE(str(integers[1]) == "x");
    REQUIRE(str(integers[2]) == "y(1)");
    REQUIRE_THROWS(evaluate("&int { 1 }."));
}

TEST_CASE_METHOD(Fixture, "parsing string rational") {
    evaluate(R"(&sum { x } = "123.0".)");
    REQUIRE(eqs.size() == 1);
    REQUIRE(objective.empty());
    REQUIRE(str(eqs.front()) == "x = 123");
}

TEST_CASE_METHOD(Fixture, "parsing string escapes") {
    evaluate(R"(&sum { "a\"b\\c\nd\te" } <= 0. &sum { f("\u{41}") } <= 1. &sum { "" } <= 2.)");
    REQUIRE(eqs.size() == 3);
    std::ranges::sort(eqs, {}, &Inequality::rhs);
    REQUIRE(str(eqs[0]) == R"("a\"b\\c\nd\te" <= 0)");
    REQUIRE(str(eqs[1]) == R"(f("A") <= 1)");
    REQUIRE(str(eqs[2]) == R"("" <= 2)");
}

TEST_CASE_METHOD(Fixture, "parsing division by zero") {
    auto const *prg = GENERATE("&sum { x } = 1/0.", "&sum { x } = 1/(1/0).", "&sum { x/(1-1) } = 1.",
                               "&sum { f(1/0) } = 1.", "&diff { x - (1/0) } <= 1.", "&dom { 1/0..2 } = x.",
                               "&dom { 1..2 } = f(1/0).", "&int { f(1/0) }.", "&minimize { f(1/0) }.");
    REQUIRE_THROWS_WITH(evaluate(prg), Catch::Matchers::StartsWith("Invalid Syntax: division by zero"));
}

TEST_CASE_METHOD(Fixture, "parsing infimum and supremum") {
    SECTION("arguments") {
        evaluate("&sum { f(#inf,#sup) } <= 0.");
        REQUIRE(eqs.size() == 1);
        REQUIRE(str(eqs.front()) == "f(#inf,#sup) <= 0");
    }
    SECTION("variables") {
        auto const *prg =
            GENERATE("&sum { #inf } <= 0.", "&sum { x } = #sup.", "&sum { -#inf } <= 0.", "&sum { 2*#sup } <= 0.",
                     "&diff { x - #inf } <= 0.", "&diff { #sup - x } <= 0.", "&dom { 1..2 } = #sup.",
                     "&dom { #inf..1 } = x.", "&int { #inf }.", "&maximize { #sup }.");
        REQUIRE_THROWS(evaluate(prg));
    }
}

TEST_CASE_METHOD(Fixture, "parsing errors") {
    SECTION("head") {
        REQUIRE_THROWS_WITH(evaluate("&sum { x*y } <= 0."), "Invalid Syntax: nonlinear term\n  in &sum { (x*y) } <= 0");
    }
    SECTION("body") {
        REQUIRE_THROWS_WITH(evaluate("{ a }. b :- a, &__sum_b { z/0 } <= 0."),
                            "Invalid Syntax: division by zero\n  in &sum { (z/0) } <= 0");
    }
}

} // namespace ClingoLPX::Test

namespace ClingoLPX::Test {

TEST_CASE("rewrite body") {
    using namespace Clingo::AST;
    auto lib = Clingo::Library{};
    auto state = RewriteState{};
    auto rewritten = [&](Node const &stm) -> std::string {
        auto res = std::string{};
        rewrite(lib, stm, state, [&](Node const &ast) -> void { res = ast.to_string(); });
        return res;
    };
    auto stm = parse(lib, "a :- &sum { x } >= 1; &dom { 0..1 } = y.");
    REQUIRE(rewritten(stm) == "a :- &__sum_b { x } >= 1; &dom { 0 .. 1 } = y.");
    REQUIRE(rewritten(parse(lib, "&sum { x } >= 1.")) == "&sum { x } >= 1.");

    // the name of a theory atom can also be a symbolic term
    Transformer trans = [&](Node const &ast) -> std::optional<Node> {
        if (ast.type() == NodeType::body_theory_atom) {
            return ast.update<NodeType::body_theory_atom>(lib, [&]<Attribute Attr>() -> auto {
                if constexpr (Attr == Attribute::name) {
                    auto name = ast.node(Attribute::name);
                    return Node::create<NodeType::term_symbolic>(lib, name.location(Attribute::location),
                                                                 Clingo::Function(lib, "diff", {}));
                }
            });
        }
        return ast.accept(lib, trans);
    };
    auto sym = trans(parse(lib, "a :- &sum { x } >= 1."));
    REQUIRE(sym.has_value());
    REQUIRE(rewritten(*sym) == "a :- &__diff_b { x } >= 1.");
}

} // namespace ClingoLPX::Test

namespace ClingoLPX::Test {

TEST_CASE("rewrite elements") {
    using namespace Clingo::AST;
    auto lib = Clingo::Library{};
    auto state = RewriteState{};
    auto rewritten = [&](std::string_view prg) -> std::string {
        auto res = std::string{};
        rewrite(lib, parse(lib, prg), state, [&](Node const &ast) -> void { res = ast.to_string(); });
        std::erase(res, ' ');
        return res;
    };
    REQUIRE(rewritten("&sum { x } >= 1.") == "&sum{x}>=1.");
    REQUIRE(rewritten("&sum { x; x } >= 1.") == "&sum{x,0;x,1}>=1.");
    REQUIRE(rewritten("&sum { x : p(X) } >= 1.") == "&sum{x,X:p(X)}>=1.");
    REQUIRE(rewritten("&sum { X*x : p(X,Y) } >= 1.") == "&sum{X*x,Y:p(X,Y)}>=1.");
    REQUIRE(rewritten("&sum { x : p(1;2) } >= 1.") == "&sum{x,0:p(1);x,1:p(2)}>=1.");
    REQUIRE(rewritten("&sum { x : p(1..2) } >= 1.") == "&sum{x,__LPX_0:p(__LPX_0),__LPX_0=1..2}>=1.");
    REQUIRE(rewritten("&sum { x : p(@f(1)) } >= 1.") == "&sum{x,__LPX_0:p(__LPX_0),__LPX_0=@f(1)}>=1.");
    REQUIRE(rewritten("&sum { C : c(_,C) } >= 1.") == "&sum{C,__LPX_0:c(__LPX_0,C)}>=1.");
    REQUIRE(rewritten("a :- &sum { x : p(X) } >= 1.") == "a:-&__sum_b{x,X:p(X)}>=1.");
    REQUIRE(rewritten("&maximize { x : p(X) }.") == "&maximize{x,0,X:p(X)}.");
    REQUIRE(rewritten("&minimize { x; y }.") == "&minimize{x,1,0;y,1,1}.");
    REQUIRE(rewritten("&sum { x : p(f\"{(1;2)}\") } >= 1.") == "&sum{x,0:p(f\"{1}\");x,1:p(f\"{2}\")}>=1.");
    REQUIRE(rewritten("&sum { x : p(f\"{1..2}\") } >= 1.") == "&sum{x,__LPX_0:p(f\"{__LPX_0}\"),__LPX_0=1..2}>=1.");
    REQUIRE(rewritten("&int { x : p(X) }.") == "&int{x:p(X)}.");
    // directives in program parts with parameters
    REQUIRE(rewritten("#program step(k,l).") == "#programstep(k,l).");
    REQUIRE(rewritten("&maximize { x }.") == "&maximize{x,2,k,l}.");
    REQUIRE(rewritten("&sum { x } >= 1.") == "&sum{x}>=1.");
    REQUIRE(rewritten("#program base.") == "#programbase.");
    REQUIRE(rewritten("&maximize { x }.") == "&maximize{x,3}.");
    // constants are kept and not simplified
    REQUIRE(rewritten("&sum { x : p(n+1); x : p(1) } >= 1.") == "&sum{x,0:p(n+1);x,1:p(1)}>=1.");
    REQUIRE_THROWS(rewritten("&sum { x, y } >= 1."));
}

} // namespace ClingoLPX::Test
