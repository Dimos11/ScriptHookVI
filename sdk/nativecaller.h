// Typed native calls for natives.h, on top of main.h. After ViceHook's sdk/inc/nativecaller.h
// (https://github.com/0x000NULL/vicehook, MIT, (c) 2026 Ethan Aldrich).
#pragma once
#include <type_traits>
#include "main.h"

typedef uint64_t Any;      // one raw cell (a pointer, or a value whose type is not known)
typedef uint32_t Hash;     // joaat-style 32-bit hash
typedef Entity Ped;
typedef Entity Vehicle;
typedef Entity Object;

namespace vh {

// An argument takes one cell (8 bytes); an Entity or a Vector3 takes two.
template <typename T> inline void push(const T& v)
{
    static_assert(sizeof(T) <= 16, "an argument is one or two cells");
    if constexpr (sizeof(T) <= 8) { uint64_t c = 0; memcpy(&c, &v, sizeof(T)); nativePush64(c); }
    else { uint64_t c[2] = { 0, 0 }; memcpy(c, &v, sizeof(T)); nativePush64(c[0]); nativePush64(c[1]); }
}

template <typename R, typename... A> inline R invoke(uint64_t id, A... args)
{
    nativeInit(id);
    (push(args), ...);
    uint64_t* ret = nativeCall();
    if constexpr (!std::is_void_v<R>) {
        R out{};
        if constexpr (std::is_same_v<R, bool>) out = (ret[0] & 0xFF) != 0; else memcpy(&out, ret, sizeof(R));
        return out;
    }
}

}  // namespace vh
