#pragma once

#include "runtime/operations/operations.hpp"
#include "runtime/operations/operations_control.hpp"

namespace runtime::operations {

class LocalAddConstCall : public TaggedOperation<LocalAddConstCall> {
public:
    static constexpr uint32_t OPCODE = 0x20'41'6A'10;

    LocalAddConstCall(const grammar::LocalGet& get,
                      const grammar::I32Const& immediate,
                      const grammar::Call& call, size_t num_locals,
                      size_t stack_height, std::ptrdiff_t stack_effect,
                      bool is_void)
        : TaggedOperation<LocalAddConstCall>(get.getAddress()),
          local_idx_(get.getIndex()),
          local_offset_(static_cast<int32_t>(get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()), func_idx_(call.getFuncIdx()),
          stack_effect_(stack_effect),
          epilogue_(
              Call::Epilogue_<false>(call.getFuncIdx(), call.getAddress())) {
        if (is_void) {
            epilogue_ =
                Call::Epilogue_<true>(call.getFuncIdx(), call.getAddress());
            next_ = &std::get<Call::Epilogue_<true>>(epilogue_);
        } else {
            next_ = &std::get<Call::Epilogue_<false>>(epilogue_);
        }
    }

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override;

private:
    uint32_t local_idx_;
    int32_t local_offset_;
    int32_t immediate_;
    uint32_t func_idx_;
    std::ptrdiff_t stack_effect_;
    std::variant<Call::Epilogue_<true>, Call::Epilogue_<false>> epilogue_;
};

class I32LocalAddConst : public GenericOperation<I32LocalAddConst> {
public:
    using InType = Values<0>;
    using OutType = Values<0>;

    static constexpr uint32_t OPCODE = 0x20'41'6A'21;

    explicit I32LocalAddConst(const grammar::LocalGet& get,
                              const grammar::I32Const& immediate,
                              size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalAddConst>(get.getAddress()),
          idx_(get.getIndex()),
          local_offset_(static_cast<int32_t>(get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalAddConst& self, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }

private:
    uint32_t idx_;
    int32_t local_offset_;
    int32_t immediate_;
};

class I32LocalAddConstSet : public GenericOperation<I32LocalAddConstSet> {
public:
    using InType = Values<0>;
    using OutType = Values<0>;

    static constexpr uint32_t OPCODE = 0x20'41'6A'21;

    explicit I32LocalAddConstSet(const grammar::LocalGet& get,
                                 const grammar::I32Const& immediate,
                                 const grammar::LocalSet& set,
                                 size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalAddConstSet>(get.getAddress()),
          source_idx_(get.getIndex()), target_idx_(set.getIndex()),
          source_offset_(static_cast<int32_t>(get.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          target_offset_(static_cast<int32_t>(set.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalAddConstSet& self, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }

private:
    uint32_t source_idx_;
    uint32_t target_idx_;
    int32_t source_offset_;
    int32_t target_offset_;
    int32_t immediate_;
};

class I32LocalAddConstTee : public GenericOperation<I32LocalAddConstTee> {
public:
    using InType = Values<0>;
    using OutType = Values<1>;

    static constexpr uint32_t OPCODE = 0x20'41'6A'22;

    explicit I32LocalAddConstTee(const grammar::LocalGet& get,
                                 const grammar::I32Const& immediate,
                                 size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalAddConstTee>(get.getAddress()),
          idx_(get.getIndex()),
          local_offset_(static_cast<int32_t>(get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalAddConstTee& self, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    uint32_t idx_;
    int32_t local_offset_;
    int32_t immediate_;
};

class I32LocalAddConstTeeTo : public GenericOperation<I32LocalAddConstTeeTo> {
public:
    using InType = Values<0>;
    using OutType = Values<1>;

    static constexpr uint32_t OPCODE = 0x20'41'6A'22;

    explicit I32LocalAddConstTeeTo(const grammar::LocalGet& get,
                                   const grammar::I32Const& immediate,
                                   const grammar::LocalTee& tee,
                                   size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalAddConstTeeTo>(get.getAddress()),
          source_idx_(get.getIndex()), target_idx_(tee.getIndex()),
          source_offset_(static_cast<int32_t>(get.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          target_offset_(static_cast<int32_t>(tee.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalAddConstTeeTo& self, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    uint32_t source_idx_;
    uint32_t target_idx_;
    int32_t source_offset_;
    int32_t target_offset_;
    int32_t immediate_;
};

class LocalSubConstCall : public TaggedOperation<LocalSubConstCall> {
public:
    static constexpr uint32_t OPCODE = 0x20'41'6B'10;

    LocalSubConstCall(const grammar::LocalGet& get,
                      const grammar::I32Const& immediate,
                      const grammar::Call& call, size_t num_locals,
                      size_t stack_height, std::ptrdiff_t stack_effect,
                      bool is_void)
        : TaggedOperation<LocalSubConstCall>(get.getAddress()),
          local_idx_(get.getIndex()),
          local_offset_(static_cast<int32_t>(get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()), func_idx_(call.getFuncIdx()),
          stack_effect_(stack_effect),
          epilogue_(
              Call::Epilogue_<false>(call.getFuncIdx(), call.getAddress())) {
        if (is_void) {
            epilogue_ =
                Call::Epilogue_<true>(call.getFuncIdx(), call.getAddress());
            next_ = &std::get<Call::Epilogue_<true>>(epilogue_);
        } else {
            next_ = &std::get<Call::Epilogue_<false>>(epilogue_);
        }
    }

    Continuation action(Instance& instance) override;
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override;

private:
    uint32_t local_idx_;
    int32_t local_offset_;
    int32_t immediate_;
    uint32_t func_idx_;
    std::ptrdiff_t stack_effect_;
    std::variant<Call::Epilogue_<true>, Call::Epilogue_<false>> epilogue_;
};

class I32LocalSubConst : public GenericOperation<I32LocalSubConst> {
public:
    using InType = Values<0>;
    using OutType = Values<0>;

    static constexpr uint32_t OPCODE = 0x20'41'6B'21;

    explicit I32LocalSubConst(const grammar::LocalGet& get,
                              const grammar::I32Const& immediate,
                              size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalSubConst>(get.getAddress()),
          idx_(get.getIndex()),
          local_offset_(static_cast<int32_t>(get.getIndex()) -
                        (static_cast<int32_t>(num_locals) +
                         static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalSubConst& self, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }

private:
    uint32_t idx_;
    int32_t local_offset_;
    int32_t immediate_;
};

class I32LocalSubConstSet : public GenericOperation<I32LocalSubConstSet> {
public:
    using InType = Values<0>;
    using OutType = Values<0>;

    static constexpr uint32_t OPCODE = 0x20'41'6B'21;

    explicit I32LocalSubConstSet(const grammar::LocalGet& get,
                                 const grammar::I32Const& immediate,
                                 const grammar::LocalSet& set,
                                 size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalSubConstSet>(get.getAddress()),
          source_idx_(get.getIndex()), target_idx_(set.getIndex()),
          source_offset_(static_cast<int32_t>(get.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          target_offset_(static_cast<int32_t>(set.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalSubConstSet& self, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 0;
    }

private:
    uint32_t source_idx_;
    uint32_t target_idx_;
    int32_t source_offset_;
    int32_t target_offset_;
    int32_t immediate_;
};

class I32LocalSubConstTee : public GenericOperation<I32LocalSubConstTee> {
public:
    using InType = Values<0>;
    using OutType = Values<1>;

    static constexpr uint32_t OPCODE = 0x20'41'6B'22;

    explicit I32LocalSubConstTee(const grammar::LocalGet& get,
                                 const grammar::I32Const& immediate,
                                 size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalSubConstTee>(get.getAddress()),
          idx_(get.getIndex()), offset_(static_cast<int32_t>(get.getIndex()) -
                                        (static_cast<int32_t>(num_locals) +
                                         static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalSubConstTee& self, Instance& instance);

    Continuation action(Instance& instance) override { assert(false); }
    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    uint32_t idx_;
    int32_t offset_;
    int32_t immediate_;
};

class I32LocalSubConstTeeTo : public GenericOperation<I32LocalSubConstTeeTo> {
public:
    using InType = Values<0>;
    using OutType = Values<1>;

    static constexpr uint32_t OPCODE = 0x20'41'6B'22;

    explicit I32LocalSubConstTeeTo(const grammar::LocalGet& get,
                                   const grammar::I32Const& immediate,
                                   const grammar::LocalTee& tee,
                                   size_t num_locals, size_t stack_height)
        : GenericOperation<I32LocalSubConstTeeTo>(get.getAddress()),
          source_idx_(get.getIndex()), target_idx_(tee.getIndex()),
          source_offset_(static_cast<int32_t>(get.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          target_offset_(static_cast<int32_t>(tee.getIndex()) -
                         (static_cast<int32_t>(num_locals) +
                          static_cast<int32_t>(stack_height))),
          immediate_(immediate.getVal()) {}

    static OutType impl(I32LocalSubConstTeeTo& self, Instance& instance);

    Continuation2 action2(Instance& instance,
                          Value* stack_pointer) const override;

    std::ptrdiff_t getStackEffect(
        const std::vector<grammar::FunctionType>& func_types) const override {
        return 1;
    }

private:
    uint32_t source_idx_;
    uint32_t target_idx_;
    int32_t source_offset_;
    int32_t target_offset_;
    int32_t immediate_;
};

class I32SubConstTeeBranchIf : public TaggedOperation<I32SubConstTeeBranchIf> {
public:
    static constexpr uint32_t OPCODE = 0x41'6B'22'0D;

private:
    int32_t subtrahend_;
    int32_t local_offset_;
    Operation target_;
};

} // namespace runtime::operations
