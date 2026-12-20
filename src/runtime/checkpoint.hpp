#pragma once

#include "runtime/instance.hpp"
#include "runtime/operations/operations.hpp"

#include "util/errno.hpp"

namespace runtime {

namespace checkpoint {

Errno save(Instance& instance, Value* stack_pointer, uint32_t checkpoint_offset,
           uint32_t checkpoint_len);

Errno restore(Instance& instance, uint32_t checkpoint_offset,
              uint32_t checkpoint_len);

class Save : public operations::OperationBase {
public:
    operations::Continuation action(Instance& instance) override;
    operations::Continuation2 action2(Instance& instance,
                                      Value* stack_pointer) const override;
};

class Restore : public operations::OperationBase {
public:
    operations::Continuation action(Instance& instance) override;
    operations::Continuation2 action2(Instance& instance,
                                      Value* stack_pointer) const override;
};

} // namespace checkpoint

} // namespace runtime