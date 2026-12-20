#pragma once

#include <cstdint>
#include <utility>

namespace runtime {

struct Value {
    union {
        int32_t i32;
        int64_t i64;
        float f32;
        double f64;
    };

    Value() = default;
    Value(int32_t i32) noexcept : i32(i32) {}
    Value(int64_t i64) noexcept : i64(i64) {}
    Value(float f32) noexcept : f32(f32) {}
    Value(double f64) noexcept : f64(f64) {}

    Value operator+(int32_t val) { return i32 + val; }
    Value operator-(int32_t val) { return i32 - val; }

    Value& operator+=(int32_t val) {
        i32 += val;
        return *this;
    }
    Value& operator-=(int32_t val) {
        i32 -= val;
        return *this;
    }
};

static_assert(std::is_trivially_copyable_v<Value>);

template <std::size_t num> struct ValueTuple {
    template <std::size_t> using AlwaysValue = Value;

    template <std::size_t... I>
    static auto make(std::index_sequence<I...>)
        -> std::tuple<AlwaysValue<I>...>;

    using type = decltype(make(std::make_index_sequence<num>{}));
};

template <> struct ValueTuple<1> {
    using type = Value;
};

template <> struct ValueTuple<0> {
    using type = void;
};

template <std::size_t num> using Values = typename ValueTuple<num>::type;

} // namespace runtime
