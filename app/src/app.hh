// {{{ MIT License

// Copyright Roland Kaminski

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to
// deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
// sell copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
// IN THE SOFTWARE.

// }}}

#pragma once

#include <clingo-lpx.h>

#include <clingo/app.hh>
#include <clingo/theory.hh>

#ifdef CLINGOLPX_PROFILE
#include <gperftools/profiler.h>
#endif

#include <string_view>
#include <utility>

namespace ClingoLPX {

#ifdef CLINGOLPX_PROFILE

namespace {

class Profiler {
  public:
    Profiler(char const *path) { ProfilerStart(path); }
    ~Profiler() { ProfilerStop(); }
};

} // namespace

#endif

//! Application class to run clingo-lpx.
class App : public Clingo::App {
  public:
    explicit App(Clingo::Library lib) : lib_{std::move(lib)} {}
    App(App &&other) = delete;
    //! Set program name to clingo-lpx.
    auto do_program_name() noexcept -> std::string_view override { return "clingo-lpx"; }
    //! Set the version.
    auto do_version() noexcept -> std::string_view override { return CLINGOLPX_VERSION; }
    //! Get the commit hash of the current build.
    auto do_commit_hash() noexcept -> std::string_view override {
        try {
            return theory_.commit_hash();
        } catch (...) {
            return {};
        }
    }

    //! Run main solving function.
    void do_main(Clingo::Control const &ctl, Clingo::StringSpan files) override { // NOLINT
        theory_.register_theory(ctl);
        theory_.rewrite(lib_, ctl, files);
#ifdef CLINGOLPX_PROFILE
        Profiler prof{"clingo-lpx-solve.prof"};
#endif
        ctl.main(theory_);
    }

    //! Register options of the theory and optimization related options.
    void do_register_options(Clingo::Options options) override { theory_.register_options(options); }
    //! Validate options of the theory.
    void do_validate_options() override { theory_.validate_options(); }

  private:
    Clingo::Library lib_;
    Clingo::Theory theory_{lib_, clingolpx_create};
};

} // namespace ClingoLPX
