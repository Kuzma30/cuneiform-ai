#ifndef FREEATEXIT_H
#define FREEATEXIT_H

#include <stdlib.h>
#include <tuple>

// Frees, when the scope ends, whatever malloc'ed blocks the given pointer
// variables hold at that moment. Helpers that regrow such a block through
// T** (realloc_m and the like) therefore keep the guard right. To hand a
// block on, set its variable to NULL.
// (The parameter names avoid one-letter ones: old headers define T, P, R, S.)
template<class... Pointee>
class FreeAtExit
{
public:
    explicit FreeAtExit(Pointee *&... ptrs) : ptrs_(ptrs...) {}
    ~FreeAtExit() { std::apply([](auto &... ptr) { (free(ptr), ...); }, ptrs_); }
    FreeAtExit(const FreeAtExit &) = delete;
    FreeAtExit &operator=(const FreeAtExit &) = delete;

private:
    std::tuple<Pointee *&...> ptrs_;
};

#endif
