#pragma once

#include "runtime/operations/operations.hpp"

namespace runtime::operations {

class LocalGet : public TaggedOperation<LocalGet> {
public:
    using InType = Values<0>;
    using OutType = Values<1>;

    static OutType impl(LocalGet& local_get, Instance& instance);

    LocalGet(const grammar::LocalGet& local_get, size_t num_locals,
             size_t stack_height)
        : TaggedOperation<LocalGet>(local_get.getAddress()),
          local_idx_(local_get.getIndex()),
          local_offset_(static_cast<int32_t>(local_get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))) {}

    Continuation action(Instance& instance) override { return nullptr; };
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    uint32_t local_idx_;
    int32_t local_offset_;
};

template <uint32_t Idx>
class LocalGetConst : public GenericOperation<LocalGetConst<Idx>> {
public:
    using InType = Values<0>;
    using OutType = Values<1>;

    static OutType impl(LocalGetConst&, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    LocalGetConst(const grammar::LocalGet& op)
        : GenericOperation<LocalGetConst<Idx>>(op.getAddress()) {}
};

class LocalSet : public GenericOperation<LocalSet> {
public:
    using InType = Values<1>;
    using OutType = Values<0>;

    static OutType impl(LocalSet& local_set, Instance& instance, Value in);

    LocalSet(const grammar::LocalSet& local_set, size_t num_locals,
             size_t stack_height)
        : GenericOperation<LocalSet>(local_set.getAddress()),
          local_idx_(local_set.getIndex()),
          local_offset_(static_cast<int32_t>(local_set.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))) {}

    Continuation action(Instance& instance) override { assert(false); }
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return -1;
    }

private:
    uint32_t local_idx_;
    int32_t local_offset_;
};

class LocalTee : public GenericOperation<LocalTee> {
public:
    using InType = std::tuple<Value>;
    using OutType = Value;

    static OutType impl(LocalTee& local_tee, Instance& instance, Value in);

    LocalTee(const grammar::LocalTee& local_tee, size_t num_locals,
             size_t stack_height)
        : GenericOperation<LocalTee>(local_tee.getAddress()),
          local_idx_(local_tee.getIndex()),
          local_offset_(static_cast<int32_t>(local_tee.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))) {};

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }

private:
    uint32_t local_idx_;
    int32_t local_offset_;
};

class GlobalGet : public TaggedOperation<GlobalGet> {
public:
    GlobalGet(const grammar::GlobalGet& global_get);

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    uint32_t global_idx_;
};

class GlobalSet : public OperationBase {
public:
    GlobalSet(const grammar::GlobalSet& global_set);

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return -1;
    }

private:
    uint32_t global_idx_;
};

} // namespace runtime::operations
