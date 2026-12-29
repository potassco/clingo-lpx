// {{{ MIT License
//
// Copyright Roland Kaminski, Philipp Wanko, and Max Ostrowski
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to
// deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
// sell copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
// IN THE SOFTWARE.
//
// }}}

#include <clingo-lpx.h>

#include <clingo/theory.hh>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <iostream>

namespace ClingoLPX {

using namespace std::string_view_literals;

namespace {

//! Get the number of threads to use in a test.
//!
//! Note: There are no threads on WebAssembly.
constexpr auto thread_option([[maybe_unused]] char const *threads) -> char const * {
#ifdef __EMSCRIPTEN__
    return "1";
#else
    return threads;
#endif
}

struct Fixture {
    //! A DL assignment.
    using A = std::pair<Clingo::Symbol, Clingo::Symbol>;
    //! A vector of DL assignments.
    using AV = std::vector<A>;
    //! A vector of symbols.
    using SV = std::vector<Clingo::Symbol>;
    //! A solution in form of a pair of DL assignments and symbols.
    using SP = std::pair<AV, SV>;
    //! A vector solutions.
    using RV = std::vector<SP>;

    //! Encoding for the job shop problem.
    static constexpr char const *ENC = R"(
task(T):-executionTime(T,_,_).
machine(M):-executionTime(_,M,_).

% decide which operation first
{seq((T,ST1),(T,ST2),Time1)} :- assign(T,ST1,M1), assign(T,ST2,M2), ST1<ST2, executionTime(T,ST1,Time1), executionTime(T,ST2,Time2).
seq((T,ST2),(T,ST1),Time2) :- assign(T,ST1,M1), assign(T,ST2,M2), ST1<ST2, executionTime(T,ST1,Time1), executionTime(T,ST2,Time2), not seq((T,ST1),(T,ST2),Time1).

% decide which task first on machine
{seq((T1,ST1),(T2,ST2),Time1)} :- assign(T1,ST1,M), assign(T2,ST2,M), T1<T2, executionTime(T1,ST1,Time1), executionTime(T2,ST2,Time2).
seq((T2,ST2),(T1,ST1),Time2) :- assign(T1,ST1,M), assign(T2,ST2,M), T1<T2, executionTime(T1,ST1,Time1), executionTime(T2,ST2,Time2), not seq((T1,ST1),(T2,ST2),Time1).

&diff{T1-T2}<= -Time:-seq(T1,T2,Time).

&diff{0-(T,M)} <= 0 :- task(T), machine(M), bound(B).
&diff{(T,M)-0} <= B :- task(T), machine(M), bound(B).

dom((T,ST1);(T,ST2)) :- executionTime(T,ST1,_), executionTime(T,ST2,_).
dom(T,M) :- task(T), machine(M).

&minimize{ X: dom(X) }.

#show seq/3.

executionTime(1,1,54).
executionTime(1,2,34).
executionTime(1,3,61).
executionTime(1,4,2).
executionTime(2,1,9).
executionTime(2,2,15).
executionTime(2,3,89).
executionTime(2,4,70).
executionTime(3,1,38).
executionTime(3,2,19).
executionTime(3,3,28).
executionTime(3,4,87).
assign(1,1,3).
assign(1,2,1).
assign(1,3,4).
assign(1,4,2).
assign(2,1,4).
assign(2,2,1).
assign(2,3,2).
assign(2,4,3).
assign(3,1,1).
assign(3,2,2).
assign(3,3,3).
assign(3,4,4).
bound(104).
)";

    Fixture() { theory.register_theory(ctl); }

    //! Create a symbol for sequence atoms of task/machine pairs.
    [[nodiscard]] auto seq(int a, int b, int c, int d, int e) const -> Clingo::Symbol {
        return Clingo::Function(lib, "seq",
                                {
                                    Clingo::Tuple(lib, {Clingo::Number(a), Clingo::Number(b)}),
                                    Clingo::Tuple(lib, {Clingo::Number(c), Clingo::Number(d)}),
                                    Clingo::Number(e),
                                });
    }

    //! A DL assignment for task/machine pairs.
    [[nodiscard]] auto ass(int a, int b, int c) const -> A {
        return A(Clingo::Tuple(lib, {Clingo::Number(a), Clingo::Number(b)}), num(c));
    }

    [[nodiscard]] auto sols() const -> RV {
        return {
            SP{{
                   ass(1, 1, 100), ass(1, 2, 0), ass(1, 3, 34), ass(1, 4, 95), // NOLINT
                   ass(2, 1, 95), ass(2, 2, 72), ass(2, 3, 104), ass(2, 4, 0), // NOLINT
                   ass(3, 1, 34), ass(3, 2, 0), ass(3, 3, 72), ass(3, 4, 104)  // NOLINT
               },
               {
                   seq(1, 2, 1, 1, 34), seq(1, 2, 1, 3, 34), seq(1, 2, 1, 4, 34), // NOLINT
                   seq(1, 2, 2, 2, 34), seq(1, 2, 3, 1, 34), seq(1, 3, 1, 1, 61), // NOLINT
                   seq(1, 3, 1, 4, 61), seq(1, 3, 2, 1, 61), seq(1, 3, 3, 4, 61), // NOLINT
                   seq(1, 4, 1, 1, 2),  seq(1, 4, 2, 3, 2),                       // NOLINT
                   seq(2, 1, 2, 3, 9),  seq(2, 1, 3, 4, 9),  seq(2, 2, 2, 1, 15), // NOLINT
                   seq(2, 2, 2, 3, 15), seq(2, 4, 1, 1, 70), seq(2, 4, 2, 1, 70), // NOLINT
                   seq(2, 4, 2, 2, 70), seq(2, 4, 2, 3, 70), seq(2, 4, 3, 3, 70), // NOLINT
                   seq(3, 1, 2, 2, 38), seq(3, 1, 3, 3, 38), seq(3, 1, 3, 4, 38), // NOLINT
                   seq(3, 2, 1, 4, 19), seq(3, 2, 2, 3, 19), seq(3, 2, 3, 1, 19), // NOLINT
                   seq(3, 2, 3, 3, 19), seq(3, 2, 3, 4, 19), seq(3, 3, 1, 1, 28), // NOLINT
                   seq(3, 3, 3, 4, 28),                                           // NOLINT
               }},
            SP{{
                   ass(1, 1, 104), ass(1, 2, 70), ass(1, 3, 9), ass(1, 4, 0), // NOLINT
                   ass(2, 1, 0), ass(2, 2, 9), ass(2, 3, 98), ass(2, 4, 28),  // NOLINT
                   ass(3, 1, 28), ass(3, 2, 66), ass(3, 3, 0), ass(3, 4, 85)  // NOLINT
               },
               {
                   seq(1, 2, 1, 1, 34), seq(1, 3, 1, 1, 61), seq(1, 3, 1, 2, 61), // NOLINT
                   seq(1, 3, 3, 4, 61), seq(1, 4, 1, 1, 2),  seq(1, 4, 1, 2, 2),  // NOLINT
                   seq(1, 4, 1, 3, 2),  seq(1, 4, 2, 3, 2),  seq(1, 4, 3, 2, 2),  // NOLINT
                   seq(2, 1, 1, 3, 9),  seq(2, 1, 2, 2, 9),  seq(2, 1, 2, 3, 9),  // NOLINT
                   seq(2, 1, 2, 4, 9),  seq(2, 1, 3, 4, 9),  seq(2, 2, 1, 2, 15), // NOLINT
                   seq(2, 2, 2, 3, 15), seq(2, 2, 2, 4, 15), seq(2, 2, 3, 1, 15), // NOLINT
                   seq(2, 4, 1, 1, 70), seq(2, 4, 2, 3, 70), seq(3, 1, 1, 2, 38), // NOLINT
                   seq(3, 1, 3, 2, 38), seq(3, 1, 3, 4, 38), seq(3, 2, 2, 3, 19), // NOLINT
                   seq(3, 2, 3, 4, 19), seq(3, 3, 1, 1, 28), seq(3, 3, 2, 4, 28), // NOLINT
                   seq(3, 3, 3, 1, 28), seq(3, 3, 3, 2, 28), seq(3, 3, 3, 4, 28), // NOLINT
               }},
        };
    }
    //! Solutions to the task assignment problem.
    //! A handler to gather statistics in a DL theory.
    class Handler : public Clingo::SolveEventHandler {
      public:
        explicit Handler(Clingo::Theory &theory) : theory_{&theory} {}
        //! Add theory specific statistics.
        void do_stats(Clingo::Stats step, Clingo::Stats accu) override { theory_->stats(step, accu); }

      private:
        Clingo::Theory *theory_; //!< The DL theory.
    };

    //! Solve a given DL problem returning all models.
    auto solve(Clingo::Control &ctl) -> RV {
        theory.prepare(ctl);
        using namespace Clingo;
        RV result;
        for (auto &&m : ctl.start_solve({}, Clingo::SolveFlags::yield, Handler{theory})) {
            result.emplace_back();
            auto &sol = result.back().first;
            auto &sol_bool = result.back().second;
            for (auto &[key, value] : theory.assignment(m.thread_id())) {
                if (auto *sym = std::get_if<Clingo::Symbol>(&value)) {
                    sol.emplace_back(key, *sym);
                } else {
                    REQUIRE(false);
                }
            }
            std::ranges::sort(sol);
            for (auto const &s : m.symbols()) {
                sol_bool.emplace_back(s);
            }
            std::ranges::sort(sol_bool);
        }
        std::ranges::sort(result);
        return result;
    }

    [[maybe_unused]] static void print(RV const &result) {
        for (auto const &[ass, syms] : result) {
            std::cerr << "solution:\n";
            std::cerr << "  symbols:";
            for (const auto &sym : syms) {
                std::cerr << " " << sym;
            }
            std::cerr << '\n';
            std::cerr << "  assignment:";
            for (const auto &[sym, val] : ass) {
                std::cerr << " " << sym << "=" << val;
            }
            std::cerr << '\n';
        }
    }

    [[nodiscard]] auto num(int num) const -> Clingo::Symbol { return Clingo::String(lib, std::to_string(num)); }

    [[nodiscard]] auto num(int num, int delta) const -> Clingo::Symbol {
        auto oss = std::ostringstream{};
        if (num != 0 || delta == 0) {
            oss << num;
        }
        if (delta > 0) {
            if (num != 0) {
                oss << "+";
            }
            if (delta != 1) {
                oss << delta;
            }
            oss << "e";
        }
        return Clingo::String(lib, oss.view());
    }

    [[nodiscard]] auto rat(int num, int den) const -> Clingo::Symbol {
        assert(den != 0);
        auto oss = std::ostringstream{};
        oss << num;
        if (den != 1) {
            oss << "/" << den;
        }
        return Clingo::String(lib, oss.view());
    }

    Clingo::Library lib;
    Clingo::Theory theory{lib, clingolpx_create};
    Clingo::Control ctl{lib, {"0"}};
    Clingo::Config cfg = ctl.config();
    Clingo::Symbol sym_a = Function(lib, "a");
    Clingo::Symbol sym_b = Function(lib, "b");
    Clingo::Symbol sym_c = Function(lib, "c");
    Clingo::Symbol sym_d = Function(lib, "d");
    Clingo::Symbol sym_e = Function(lib, "e");
    Clingo::Symbol sym_f = Tuple(lib, {Function(lib, "f"), Function(lib, "f")});
};

} // namespace

TEST_CASE_METHOD(Fixture, "solving base") { // NOLINT
    theory.rewrite(lib, ctl,
                   "1 { a; b } 1. &diff { a - b } <= 3.\n"
                   "&diff { 0 - a } <= -5 :- a.\n"
                   "&diff { 0 - b } <= -7 :- b.\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == (RV{
                          {{{sym_a, num(0)}, {sym_b, num(7)}}, {sym_b}},
                          {{{sym_a, num(5)}, {sym_b, num(2)}}, {sym_a}},
                      }));

    theory.rewrite(lib, ctl,
                   "#program ext.\n"
                   "&diff { a - 0 } <= 4.\n");
    ctl.ground({{"ext", {}}});
    result = solve(ctl);
    REQUIRE(result == (RV{{{{sym_a, num(0)}, {sym_b, num(7)}}, {sym_b}}}));
}

TEST_CASE_METHOD(Fixture, "solving strict") {
    cfg["lpx.strict"] = "on";
    theory.rewrite(lib, ctl, "{ a }.  &sum { b } > 5 :- not a.\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == (RV{
                          {{{sym_b, num(0)}}, {sym_a}},
                          {{{sym_b, num(5, 1)}}, {}},
                      }));
}

TEST_CASE("solving strict warning") {
    auto warnings = std::vector<std::string>{};
    auto logger = Clingo::Logger{[&](Clingo::Message const &msg) -> void {
        if (msg.code == Clingo::MessageCode::warn) {
            warnings.emplace_back(msg.text);
        }
    }};
    auto lib = Clingo::Library{Clingo::LibraryFlags::none};
    auto theory = Clingo::Theory{lib, clingolpx_create};
    auto ctl = Clingo::Control{lib, {"0"}, &logger};
    theory.register_theory(ctl);
    ctl.config()["lpx.strict"] = "on";
    // NOLINTNEXTLINE(modernize-use-trailing-return-type)
    auto [prg, warn] = GENERATE(Catch::Generators::table<std::string_view, bool>({
        {"&sum { x } >= 1.", true},
        {"&int { x }. &sum { x } > 1.", true},
        {"&sum { x } > 1.", false},
    }));
    theory.rewrite(lib, ctl, prg);
    ctl.ground();
    theory.prepare(ctl);
    for (auto &&m : ctl.start_solve({}, Clingo::SolveFlags::yield)) {
        static_cast<void>(m);
    }
    REQUIRE(warnings.size() == (warn ? 1 : 0));
}

TEST_CASE_METHOD(Fixture, "solving rat") {
    theory.rewrite(lib, ctl, "&sum { a } >= \"0.5\" * 3.\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == (RV{{{{sym_a, rat(3, 2)}}, {}}})); // NOLINT
}

TEST_CASE_METHOD(Fixture, "solving parse") {
    theory.rewrite(lib, ctl, "&diff { p( 1 + 2 ) - q( 3 * 4 - 7 ) } <= 3 - 9.\n");
    ctl.ground();
    auto result = solve(ctl);
    auto p = Clingo::parse_term(lib, "p(3)");
    auto q = Clingo::parse_term(lib, "q(5)");
    REQUIRE(result == (RV{{{{p, num(-6)}, {q, num(0)}}, {}}}));
}

TEST_CASE_METHOD(Fixture, "solving sat") {
    cfg["lpx.strict"] = "on";
    // NOLINTNEXTLINE(modernize-use-trailing-return-type)
    std::string guard = GENERATE(">= 0", "> 0", "= 5", "<= 10", "< 10");
    theory.rewrite(lib, ctl, "&sum{5} " + guard + ".\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == RV{{{}, {}}});
    REQUIRE(ctl.stats()["solving"]["solvers"]["choices"].value() == 0);
}

TEST_CASE_METHOD(Fixture, "solving unsat") {
    cfg["lpx.strict"] = "on";
    // NOLINTNEXTLINE(modernize-use-trailing-return-type)
    std::string guard = GENERATE(">= 10", "> 10", "= 0", "<= 0", "< 0");
    theory.rewrite(lib, ctl, "&sum{5} " + guard + ".\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result.empty());
    REQUIRE(ctl.stats()["solving"]["solvers"]["choices"].value() == 0);
}

TEST_CASE_METHOD(Fixture, "solving conditions") {
    theory.rewrite(lib, ctl, "{a; b}. &sum { 5*a: a; 3:b } = b. &sum { a } = 2.");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == RV{
                          {{{sym_a, num(2)}, {sym_b, num(0)}}, {}},
                          {{{sym_a, num(2)}, {sym_b, num(10)}}, {sym_a}},
                          {{{sym_a, num(2)}, {sym_b, num(13)}}, {sym_a, sym_b}},
                          {{{sym_a, num(2)}, {sym_b, num(3)}}, {sym_b}},
                      });
}

TEST_CASE_METHOD(Fixture, "solving multiset") {
    auto x = Clingo::Function(lib, "x");
    // every element and each of its ground instances counts
    // NOLINTNEXTLINE(modernize-use-trailing-return-type)
    auto const *prg = GENERATE("&sum { x; x } = 2.\n",              // duplicate elements
                               "p(1..2). &sum { x : p(X) } = 2.\n", // fact conditions
                               "{ p(1..2) }. :- not p(1). :- not p(2). &sum { x : p(X) } = 2.\n",
                               "p(1..2). &sum { x : p(1;2) } = 2.\n",          // pools
                               "p(1..2). &sum { x : p(1..2) } = 2.\n",         // intervals
                               "p(1,1). p(2,1). &sum { Y*x : p(_,Y) } = 2.\n", // anonymous variables
                               "p(1..2). a. &sum { x : p(X) } = 2 :- a.\n",
                               "#const n=1. p(1..2). &sum { x : p(n); x : p(2) } = 2.\n", // constants
                               "p(\"a1\";\"a2\"). &sum { x : p(f\"a{(1;2)}\") } = 2.\n"); // format strings
    theory.rewrite(lib, ctl, prg);
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result.size() == 1);
    REQUIRE(result.front().first == std::vector{std::pair{x, num(1)}});
}

TEST_CASE_METHOD(Fixture, "solving objective directives") {
    auto x = Clingo::Function(lib, "x");
    auto y = Clingo::Function(lib, "y");
    // identical directives both count: maximizing x + x - 1.5*y with y = x yields x = 2
    // while counting x once would yield x = 0
    theory.rewrite(lib, ctl,
                   "&sum { x } >= 0. &sum { x } <= 2. &sum { y; -x } = 0.\n"
                   "&maximize { x }. &maximize { x }. &maximize { y*\"-1.5\" }.\n");
    ctl.ground();
    REQUIRE(solve(ctl) == RV{{{{x, num(2)}, {y, num(2)}}, {}}});
}

TEST_CASE_METHOD(Fixture, "solving objective directives in program parts") {
    auto x = Clingo::Function(lib, "x");
    auto y = Clingo::Function(lib, "y");
    // as above, but the directive for x is instantiated twice via a program part
    theory.rewrite(lib, ctl,
                   "&sum { x } >= 0. &sum { x } <= 2. &sum { y; -x } = 0.\n"
                   "&maximize { y*\"-1.5\" }.\n"
                   "#program step(k).\n"
                   "&maximize { x }.\n");
    ctl.ground({{"base", {}}, {"step", {Clingo::Number(1)}}, {"step", {Clingo::Number(2)}}});
    REQUIRE(solve(ctl) == RV{{{{x, num(2)}, {y, num(2)}}, {}}});
}

TEST_CASE_METHOD(Fixture, "solving normalize") {
    cfg["lpx.strict"] = "on";
    theory.rewrite(lib, ctl,
                   "&sum { a } = b.\n"
                   //"&sum { 5 } >= 0.\n"
                   "&sum { b } > c.\n"
                   "&sum { c } >= d + 1.\n"
                   "&sum { e } > (f,f).\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == RV{{{{sym_a, num(0, 1)},
                           {sym_b, num(0, 1)},
                           {sym_c, num(0)},
                           {sym_d, num(-1)},
                           {sym_e, num(0, 1)},
                           {sym_f, num(0)}},
                          {}}});
}

TEST_CASE_METHOD(Fixture, "solving symbols") {
    theory.rewrite(lib, ctl,
                   "#program base.\n"
                   "&diff{ (\"foo\\\\\\nbar\\\"foo\",123) - 0 } <= 17.\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == (RV{{{{Tuple(lib, {String(lib, "foo\\\nbar\"foo"), Clingo::Number(123)}), num(0)}}, {}}}));
}

TEST_CASE_METHOD(Fixture, "solving task-assignment") {
    // NOLINTBEGIN(modernize-use-trailing-return-type)
    cfg["lpx.strict"] = GENERATE("on", "off");
    cfg["lpx.propagate_conflicts"] = GENERATE("on", "off");
    cfg["lpx.propagate_bounds"] = GENERATE("none", "changed", "full");
    cfg["lpx.select"] = GENERATE("none", "match", "conflict");
    cfg["lpx.store"] = GENERATE("no", "partial", "total");
    // NOLINTEND(modernize-use-trailing-return-type)
    theory.rewrite(lib, ctl, ENC);
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(result == sols());
}

TEST_CASE_METHOD(Fixture, "solving integer") {
    auto x = Clingo::Function(lib, "x");
    auto y = Clingo::Function(lib, "y");
    SECTION("branch") {
        theory.rewrite(lib, ctl, "&int { x }. &sum { 2*x } >= 1. &sum { 2*x } <= 3.\n");
        ctl.ground();
        REQUIRE(solve(ctl) == RV{{{{x, num(1)}}, {}}});
    }
    SECTION("strict") {
        // strict constraints over integer variables do not need option strict
        theory.rewrite(lib, ctl, "&int { x }. &sum { x } > 1/2. &sum { x } < 2.\n");
        ctl.ground();
        REQUIRE(solve(ctl) == RV{{{{x, num(1)}}, {}}});
    }
    SECTION("unsat") {
        theory.rewrite(lib, ctl, "&int { x; y }. &sum { 2*x; 2*y } = 1.\n");
        ctl.ground();
        REQUIRE(solve(ctl).empty());
    }
    SECTION("optimize") {
        // NOLINTNEXTLINE(modernize-use-trailing-return-type)
        cfg["solve.parallel_mode"] = thread_option(GENERATE("1", "3"));
        cfg["lpx.objective"] = "global,1";
        theory.rewrite(lib, ctl,
                       "&int { x; y }.\n"
                       "&sum { -x; y } <= 1.\n"
                       "&sum { 3*x; 2*y } <= 12.\n"
                       "&sum { 2*x; 3*y } <= 12.\n"
                       "&sum { x } >= 0.\n"
                       "&sum { y } >= 0.\n"
                       "&maximize { y }.\n");
        ctl.ground();
        auto result = solve(ctl);
        // all models are integral and the relaxation has the optimum y=14/5
        REQUIRE(!result.empty());
        for (auto const &[ass, syms] : result) {
            for (auto const &[var, val] : ass) {
                REQUIRE(val.string().find('/') == std::string_view::npos);
            }
        }
        REQUIRE(std::ranges::find(result, SP{{{x, num(2)}, {y, num(2)}}, {}}) != result.end());
    }
}

TEST_CASE_METHOD(Fixture, "solving rewrite constraints") {
    auto x = Clingo::Function(lib, "x");
    auto const *dom = "&int { x }. &sum { x } >= 0. &sum { x } <= 2.\n";
    SECTION("disabled") {
        theory.rewrite(lib, ctl, dom);
        // NOLINTNEXTLINE(modernize-use-trailing-return-type)
        theory.rewrite(lib, ctl, GENERATE("&sum { x } != 1.\n", "a :- &sum { x } >= 1.\n"));
        ctl.ground();
        REQUIRE_THROWS(solve(ctl));
    }
    SECTION("enabled") {
        cfg["lpx.rewrite_constraints"] = "on";
        theory.rewrite(lib, ctl, dom);
        SECTION("body") {
            theory.rewrite(lib, ctl, "a :- &sum { x } >= 1.\n");
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(0)}}, {}}, {{{x, num(1)}}, {sym_a}}});
        }
        SECTION("body equal") {
            theory.rewrite(lib, ctl, "a :- &sum { x } = 1.\n");
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(0)}}, {}}, {{{x, num(1)}}, {sym_a}}, {{{x, num(2)}}, {}}});
        }
        SECTION("head and body") {
            // the atoms in head and body are distinct
            theory.rewrite(lib, ctl, "&sum { x } >= 1 :- &sum { x } >= 1.\n");
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(0)}}, {}}, {{{x, num(1)}}, {}}});
        }
        SECTION("head") {
            theory.rewrite(lib, ctl, "&sum { x } != 1.\n");
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(0)}}, {}}, {{{x, num(2)}}, {}}});
        }
        SECTION("body not equal") {
            theory.rewrite(lib, ctl, "a :- &sum { x } != 1.\n");
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(0)}}, {sym_a}}, {{{x, num(1)}}, {}}, {{{x, num(2)}}, {sym_a}}});
        }
        SECTION("strict") {
            // negating constraints over rational variables needs option strict
            theory.rewrite(lib, ctl, "a :- &sum { y } >= 1.\n");
            ctl.ground();
            REQUIRE_THROWS(solve(ctl));
        }
    }
}

TEST_CASE_METHOD(Fixture, "solving domains") {
    auto x = Clingo::Function(lib, "x");
    SECTION("disabled") {
        theory.rewrite(lib, ctl, "&dom { 0; 2 } = x.\n");
        ctl.ground();
        REQUIRE_THROWS(solve(ctl));
    }
    SECTION("merged") {
        // overlapping intervals are merged and need no new literals
        theory.rewrite(lib, ctl, "&dom { 0..1; 1..2; 2 } = x. &sum { x } >= 2.\n");
        ctl.ground();
        REQUIRE(solve(ctl) == RV{{{{x, num(2)}}, {}}});
    }
    SECTION("empty") {
        theory.rewrite(lib, ctl, "&dom { 2..1 } = x.\n");
        ctl.ground();
        REQUIRE(solve(ctl).empty());
    }
    SECTION("enabled") {
        cfg["lpx.rewrite_constraints"] = "on";
        SECTION("values") {
            // NOLINTNEXTLINE(modernize-use-trailing-return-type)
            theory.rewrite(lib, ctl, GENERATE("&dom { 0; 2; 5 } = x.\n", "&dom { 5; 0..0; 2 } = x.\n"));
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(0)}}, {}}, {{{x, num(2)}}, {}}, {{{x, num(5)}}, {}}});
        }
        SECTION("rational") {
            theory.rewrite(lib, ctl, "&dom { 0; 1/2 } = x.\n");
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(0)}}, {}}, {{{x, rat(1, 2)}}, {}}});
        }
        SECTION("intervals") {
            theory.rewrite(lib, ctl, "&int { x }. &dom { 2..3; 7..9 } = x. &sum { x } >= 4. &sum { x } <= 6.\n");
            ctl.ground();
            REQUIRE(solve(ctl).empty());
        }
        SECTION("condition") {
            theory.rewrite(lib, ctl, "{ a }. &dom { 0; 2 } = x :- a. &sum { x } = 1.\n");
            ctl.ground();
            REQUIRE(solve(ctl) == RV{{{{x, num(1)}}, {}}});
        }
    }
}

TEST_CASE_METHOD(Fixture, "solving integer variables") {
    auto x = Clingo::Function(lib, "x");
    cfg["lpx.integer_variables"] = "on";
    SECTION("unsat") {
        theory.rewrite(lib, ctl, "&sum { 2*x } = 1.\n");
        ctl.ground();
        REQUIRE(solve(ctl).empty());
    }
    SECTION("strict") {
        // strict constraints over integer variables are rounded
        theory.rewrite(lib, ctl, "&sum { x } > 1. &sum { x } < 3.\n");
        ctl.ground();
        REQUIRE(solve(ctl) == RV{{{{x, num(2)}}, {}}});
    }
}

TEST_CASE_METHOD(Fixture, "solving enumerate integers") {
    auto x = Clingo::Function(lib, "x");
    auto y = Clingo::Function(lib, "y");
    cfg["lpx.enumerate_integers"] = "on";
    auto const *prg = "&sum { x+y } = 10. &dom { 4..6 } = x. &dom { 4..6 } = y.\n";
    auto sols =
        RV{{{{x, num(4)}, {y, num(6)}}, {}}, {{{x, num(5)}, {y, num(5)}}, {}}, {{{x, num(6)}, {y, num(4)}}, {}}};
    SECTION("int") {
        theory.rewrite(lib, ctl, prg);
        theory.rewrite(lib, ctl, "&int { x; y }.\n");
        ctl.ground();
        REQUIRE(solve(ctl) == sols);
    }
    SECTION("integer variables") {
        cfg["lpx.integer_variables"] = "on";
        theory.rewrite(lib, ctl, prg);
        ctl.ground();
        REQUIRE(solve(ctl) == sols);
    }
    SECTION("cuts") {
        // cuts must not lead to repeated models
        cfg["lpx.cut_period"] = GENERATE("1", "2");
        cfg["lpx.integer_variables"] = "on";
        SECTION("bound") {
            theory.rewrite(lib, ctl, "&dom { 0..1 } = x. { a }. &sum { x : a; 2*x } > 0.\n");
            ctl.ground();
            REQUIRE(solve(ctl).size() == 2);
        }
        SECTION("row") {
            theory.rewrite(lib, ctl,
                           "&dom { 0..2 } = x. &dom { 0..2 } = y. &dom { 0..2 } = z. { a }.\n"
                           "&sum { 3*x; 5*y; 7*z; -x : a } >= 8. &sum { 3*x; 5*y; 7*z; y : a } <= 13.\n");
            ctl.ground();
            auto n = size_t{0};
            for (int i = 0; i < 27; ++i) { // NOLINT
                auto const [x, y, z] = std::tuple{i % 3, i / 3 % 3, i / 9};
                auto s = 3 * x + 5 * y + 7 * z;
                n += (s >= 8 && s <= 13 ? 1 : 0) + (s - x >= 8 && s + y <= 13 ? 1 : 0);
            }
            REQUIRE(solve(ctl).size() == n);
        }
    }
    SECTION("rational") {
        // rational variables are not enumerated
        theory.rewrite(lib, ctl, prg);
        ctl.ground();
        REQUIRE(solve(ctl).size() == 1);
    }
    SECTION("gaps") {
        cfg["lpx.rewrite_constraints"] = "on";
        theory.rewrite(lib, ctl, "&int { x; y }. &dom { 1..3; 7..8 } = x. &dom { 0..2 } = y. &sum { x+y } <= 5.\n");
        ctl.ground();
        REQUIRE(solve(ctl).size() == 9);
    }
}

TEST_CASE_METHOD(Fixture, "solving integer multi-shot") {
    // NOLINTNEXTLINE(modernize-use-trailing-return-type)
    cfg["solve.parallel_mode"] = thread_option(GENERATE("1", "2"));
    cfg["lpx.objective"] = "global,1";
    auto x = Clingo::Function(lib, "x");
    auto y = Clingo::Function(lib, "y");
    auto integral = [](RV const &result) -> bool {
        return std::ranges::all_of(result, [](SP const &sol) -> bool {
            return std::ranges::all_of(sol.first, [](A const &ass) -> bool {
                return ass.second.string().find('/') == std::string_view::npos;
            });
        });
    };
    auto contains = [](RV const &result, SP const &sol) -> bool {
        return std::ranges::find(result, sol) != result.end();
    };
    // the relaxation has the optimum x=9/5 and y=14/5
    theory.rewrite(lib, ctl,
                   "&sum { -x; y } <= 1.\n"
                   "&sum { 3*x; 2*y } <= 12.\n"
                   "&sum { 2*x; 3*y } <= 12.\n"
                   "&sum { x } >= 0.\n"
                   "&sum { y } >= 0.\n"
                   "&maximize { y }.\n");
    ctl.ground();
    auto result = solve(ctl);
    REQUIRE(contains(result, SP{{{x, rat(9, 5)}, {y, rat(14, 5)}}, {}}));
    // declaring the variables integer in a later step requires branching
    theory.rewrite(lib, ctl,
                   "#program int.\n"
                   "&int { x; y }.\n");
    ctl.ground({{"int", {}}});
    result = solve(ctl);
    REQUIRE(integral(result));
    REQUIRE(contains(result, SP{{{x, num(2)}, {y, num(2)}}, {}}));
    // a further bound changes the optimum
    theory.rewrite(lib, ctl,
                   "#program more.\n"
                   "&sum { 2*x } <= 3.\n");
    ctl.ground({{"more", {}}});
    result = solve(ctl);
    REQUIRE(integral(result));
    REQUIRE(contains(result, SP{{{x, num(1)}, {y, num(2)}}, {}}));
}

TEST_CASE_METHOD(Fixture, "config") {
    using namespace std::string_view_literals;
    for (auto val : std::array{"yes"sv, "no"sv}) {
        cfg["lpx.strict"] = val;
        REQUIRE(cfg["lpx.strict"].value() == val);
    }
    for (auto val : std::array{"yes"sv, "no"sv}) {
        cfg["lpx.propagate_conflicts"] = val;
        REQUIRE(cfg["lpx.propagate_conflicts"].value() == val);
    }
    for (auto val : std::array{"none"sv, "changed"sv, "full"sv}) {
        cfg["lpx.propagate_bounds"] = val;
        REQUIRE(cfg["lpx.propagate_bounds"].value() == val);
    }
    for (auto val : std::array{"none"sv, "match"sv, "conflict"sv}) {
        cfg["lpx.select"] = val;
        REQUIRE(cfg["lpx.select"].value() == val);
    }
    for (auto val : std::array{"no"sv, "partial"sv, "total"sv}) {
        cfg["lpx.store"] = val;
        REQUIRE(cfg["lpx.store"].value() == val);
    }
    for (auto val : std::array{"local"sv, "global"sv, "global,e"sv, "global,1"sv}) {
        cfg["lpx.objective"] = val;
        REQUIRE(cfg["lpx.objective"].value() == val);
    }
    cfg["lpx.objective"] = "global,4/6";
    REQUIRE(cfg["lpx.objective"].value() == "global,2/3");
    for (auto val :
         std::array{"global,"sv, "global,-1"sv, "global,+1"sv, "global,1/0"sv, "global,0/0"sv, "global,1/-2"sv,
                    "global,-1/-2"sv, "global,1/"sv, "global,/2"sv, "global,1/2/3"sv, "global,a"sv}) {
        REQUIRE_THROWS(cfg["lpx.objective"] = val);
        REQUIRE(cfg["lpx.objective"].value() == "global,2/3");
    }
    for (auto const *key : {"lpx.order_branches", "lpx.gcd_test", "lpx.fix_reduced_costs"}) {
        for (auto val : std::array{"yes"sv, "no"sv}) {
            cfg[key] = val;
            REQUIRE(cfg[key].value() == val);
        }
    }
    for (auto val : std::array{"nearest"sv, "farthest"sv, "up"sv, "down"sv}) {
        cfg["lpx.branch_polarity"] = val;
        REQUIRE(cfg["lpx.branch_polarity"].value() == val);
    }
    for (auto const *key : {"lpx.cut_period", "lpx.cut_limit"}) {
        for (auto val : std::array{"0"sv, "4"sv}) {
            cfg[key] = val;
            REQUIRE(cfg[key].value() == val);
        }
    }
}

} // namespace ClingoLPX
