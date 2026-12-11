#pragma once

#include <vector>

#include <chrono>
#include <iostream>
#include <thread>

#include "runtime/operations/operations.hpp"

namespace runtime {

class Instance;

class Function {
private:
    template <typename R, typename... Args>
    static constexpr uint64_t signature() {
        constexpr uint64_t bits = 3;

        static_assert(sizeof...(Args) + 1 <=
                          std::numeric_limits<uint64_t>::digits / bits,
                      "Function signature exceeds capacity");

        uint64_t sig = typeId<R>();
        ((sig = (sig << bits) | typeId<Args>()), ...);

        return sig;
    }

public:
    template <typename T> struct Signature;

    template <typename R, typename... Args> struct Signature<R(Args...)> {
        static constexpr size_t num_params = sizeof...(Args);

        static constexpr size_t value = Function::signature<R, Args...>();

        constexpr operator size_t() const noexcept { return value; }
    };

    static constexpr uint32_t NULL_IDX = UINT32_MAX;

    Function(operations::Operation entry, size_t num_locals,
             size_t total_locals, size_t signature)
        : entry_(entry), num_locals_(num_locals), total_locals_(total_locals),
          signature_(signature) {}

    template <typename T>
    Function(std::unique_ptr<operations::OperationBase>&& body,
             Signature<T> signature)
        : body_(std::move(body)), num_locals_(0),
          total_locals_(Signature<T>::num_params),
          signature_(Signature<T>::value) {
        entry_ = body_.get();
    }

    static Function
    create(const grammar::FunctionType& type,
           const std::vector<grammar::FunctionType>& types,
           const std::vector<grammar::FunctionType>& function_types,
           const grammar::Function& func,
           std::pmr::polymorphic_allocator<std::byte>& arena);

    template <typename R, typename... Args>
    static Function
    createExternal(std::function<R(Instance&, Args...)> external_func) {

        auto body = std::make_unique<Wrapper_>(
            [external_func = std::move(external_func)](
                Instance& instance, Value* stack_pointer) -> Value* {
                return invokeExternal(external_func, instance, stack_pointer,
                                      std::index_sequence_for<Args...>{});
            });

        return Function(std::move(body), Signature<R(Args...)>{});
    }

    static constexpr bool isVoid(uint64_t signature) {
        while (signature >= 8) {
            signature >>= 3;
        }

        return signature == typeId<void>();
    }

    static uint64_t signatureFromType(const grammar::FunctionType& type);

    operations::Continuation getEntry() const { return entry_; }

    operations::Continuation enterFrame(Context& context) {
        assert(false && "Use of deprecated Function!");
    }

    inline void leaveFrame(Context& context) {
        assert(false && "Use of deprecated Function!");
    }

    operations::Continuation2 enterFrame2(Value* stack_pointer) {
        /* Parameters are already on the caller's operand stack. Allocate the
         * function's remaining locals so stack-relative local offsets work. */
        std::memset(stack_pointer, 0, sizeof(Value) * num_locals_);
        return {entry_, stack_pointer + num_locals_};
    }

    Value* leaveFrameVoid(Value* stack_pointer) {
        return stack_pointer - total_locals_;
    }

    Value* leaveFrameNonVoid(Value* stack_pointer) {
        Value result = stack_pointer[-1];
        stack_pointer -= total_locals_;
        stack_pointer[-1] = result;
        return stack_pointer;
    }

    inline uint64_t getSignature() const { return signature_; }

    std::string getFormattedType() const { return "Implement me!"; }

    bool isCompatible(const grammar::FunctionType& other) const {
        return signature_ == signatureFromType(other);
    }

private:
    class Wrapper_ : public operations::TaggedOperation<Wrapper_> {
    public:
        Wrapper_(std::function<Value*(Instance& instance,
                                      Value* stack_pointer)>&& func)
            : func_(std::move(func)) {}

        operations::Continuation action(Instance& instance) override;
        operations::Continuation2 action2(Instance& instance,
                                          Value* stack_pointer) const override;

    private:
        std::function<Value*(Instance& instance, Value* stack_pointer)> func_;
    };

    template <typename R, typename... Args, size_t... I>
    static Value*
    invokeExternal(const std::function<R(Instance&, Args...)>& func,
                   Instance& instance, Value* stack_pointer,
                   std::index_sequence<I...>) {

        if constexpr (std::is_void_v<R>) {
            func(instance, getLocal<Args>(stack_pointer, sizeof...(I), I)...);
        } else {
            stack_pointer[0] = func(
                instance, getLocal<Args>(stack_pointer, sizeof...(I), I)...);
            stack_pointer += 1;
        }

        return stack_pointer;
    }

    template <typename T>
    static T getLocal(Value* stack_pointer, std::size_t num_args,
                      std::ptrdiff_t index) {
        Value& local = stack_pointer[index - num_args];

        if constexpr (std::is_same_v<T, int32_t>)
            return local.i32;
        else if constexpr (std::is_same_v<T, int64_t>)
            return local.i64;
        else if constexpr (std::is_same_v<T, float>)
            return local.f32;
        else if constexpr (std::is_same_v<T, double>)
            return local.f64;
        else
            static_assert(false, "Unsupported type");
    }

    template <typename T> static constexpr uint64_t typeId() {
        if constexpr (std::is_same_v<T, void>)
            return 1;
        else if constexpr (std::is_same_v<T, int32_t>)
            return 2;
        else if constexpr (std::is_same_v<T, int64_t>)
            return 3;
        else if constexpr (std::is_same_v<T, float>)
            return 4;
        else if constexpr (std::is_same_v<T, double>)
            return 5;
        else
            static_assert(!std::is_same_v<T, T>, "Unsupported type");
    }

    static uint64_t typeId(const grammar::ValueType& value_type);

private:
    operations::Operation entry_;
    std::unique_ptr<operations::OperationBase> body_;

    size_t num_locals_;
    size_t total_locals_;
    uint64_t signature_;
};

} // namespace runtime
