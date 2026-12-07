#pragma once

#include <vector>

#include <chrono>
#include <iostream>
#include <thread>

#include "runtime/context.hpp"
#include "runtime/operations/operations.hpp"

namespace runtime {

class Instance;

class Function {
public:
    static constexpr uint32_t NULL_IDX = UINT32_MAX;

    Function(operations::Operation entry, size_t num_params,
             std::vector<Value>&& locals, size_t signature,
             std::string formatted_type = "");

    Function(std::unique_ptr<operations::OperationBase>&& body,
             size_t num_params, std::vector<Value>&& locals, size_t signature,
             std::string formatted_type = "")
        : Function(body.get(), num_params, std::move(locals), signature,
                   formatted_type) {
        body_ = std::move(body);
    }

    static Function create(const FunctionType& type,
                           const std::vector<FunctionType>& types,
                           const std::vector<FunctionType>& function_types,
                           const grammar::Function& func,
                           std::pmr::polymorphic_allocator<std::byte>& arena);

    // () -> ()
    static Function createExternal(std::function<void(Instance&)>);
    // (i32) -> ()
    static Function createExternal(std::function<void(Instance&, int32_t)>);
    // (i32, i32) -> ()
    static Function
        createExternal(std::function<void(Instance&, int32_t, int32_t)>);
    // (i32, i32, i32) -> ()
    static Function createExternal(
        std::function<void(Instance&, int32_t, int32_t, int32_t)>);
    // () -> (i32)
    static Function createExternal(std::function<int32_t(Instance&)>);
    // () -> (i64)
    static Function createExternal(std::function<int64_t(Instance&)>);
    // (i32) -> (i32)
    static Function createExternal(std::function<int32_t(Instance&, int32_t)>);
    // (i32) -> (i32, i32)
    static Function
        createExternal(std::function<int32_t(Instance&, int32_t, int32_t)>);
    // (i32) -> (i32, i32)
    static Function createExternal(
        std::function<int32_t(Instance&, int32_t, int32_t, int32_t)>);
    // (i32) -> (i32, i32, i32, i32)
    static Function createExternal(
        std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>);

    operations::Continuation getEntry() const { return entry_; }

    operations::Continuation enterFrame(Context& context) {
        TRACE_VERBOSE(" --- enter frame ---");
        for (ssize_t i = static_cast<ssize_t>(num_params_) - 1; i >= 0; --i) {
            locals_[static_cast<size_t>(i)] = context.pop();
        }
        context.pushLocals(locals_);

        return entry_;
    }

    inline void leaveFrame(Context& context) {
        TRACE_VERBOSE(" --- leave frame ---");
        context.popLocals();
    }

    Value* enterFrame2(Value* stack_pointer) {
        /* Parameters are already on the caller's operand stack. Allocate the
         * function's remaining locals so stack-relative local offsets work. */
        for (size_t i = num_params_; i < locals_.size(); ++i)
            *stack_pointer++ = locals_[i];
        return stack_pointer;
    }

    Value* leaveFrame2(Value* stack_pointer) {
        Value result = stack_pointer[-1];
        stack_pointer -= locals_.size();
        stack_pointer[-1] = result;
        return stack_pointer;
    }

    inline size_t getSignature() const { return signature_; }

    const std::string& getFormattedType() const { return formatted_type_; }

    bool isCompatible(const FunctionType& other) const;

private:
    class Wrapper : public operations::OperationBase {
    public:
        Wrapper(std::function<void(Instance& instance)>&& func);

        operations::Continuation action(Instance& instance) override;

    private:
        std::function<void(Instance& instance)> func_;
    };

    operations::Operation entry_;
    std::unique_ptr<operations::OperationBase> body_;

    size_t num_params_;
    std::vector<Value> locals_;
    size_t signature_;
    std::string formatted_type_;
};

} // namespace runtime
