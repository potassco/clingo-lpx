#pragma once

#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

// Expensive checks, which do not depend on NDEBUG.
#ifdef CLINGOLPX_CROSSCHECK
#define assert_extra(X)                                                                                                \
    ((X) ? static_cast<void>(0) : ::ClingoLPX::Detail::crosscheck_failed(#X, __FILE__, __LINE__)) // NOLINT
#else
#define assert_extra(X) // NOLINT
#endif

namespace ClingoLPX {

namespace Detail {

//! Report a failed cross-check and abort.
[[noreturn]] inline void crosscheck_failed(char const *expr, char const *file, int line) {
    std::cerr << file << ":" << line << ": Assertion `" << expr << "' failed." << std::endl;
    std::abort();
}

template <int X> using int_type = std::integral_constant<int, X>;
template <class T, class S> inline void sc_check(S s, int_type<0> t) { // same sign
    static_cast<void>(t);
    if (!std::is_same_v<T, S> && (s < std::numeric_limits<T>::min() || s > std::numeric_limits<T>::max())) {
        throw std::overflow_error("safe cast failed");
    }
}
template <class T, class S> inline void sc_check(S s, int_type<-1> t) { // Signed -> Unsigned
    static_cast<void>(t);
    if (s < 0 || static_cast<S>(static_cast<T>(s)) != s) {
        throw std::overflow_error("safe cast failed");
    }
}
template <class T, class S> inline void sc_check(S s, int_type<1> t) { // Unsigned -> Signed
    static_cast<void>(t);
    if (s > static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max())) {
        throw std::overflow_error("safe cast failed");
    }
}

} // namespace Detail

//! A safe numeric cast raising an exception if the target type cannot hold the value.
template <class T, class S> inline auto safe_cast(S s) -> T {
    constexpr int sv =
        static_cast<int>(std::numeric_limits<T>::is_signed) - static_cast<int>(std::numeric_limits<S>::is_signed);
    Detail::sc_check<T>(s, Detail::int_type<sv>());
    return static_cast<T>(s);
}

} // namespace ClingoLPX
