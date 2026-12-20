#pragma once

#include <memory>
#include <shared_mutex>
#include <vector>

#include "runtime/instance.hpp"
#include "runtime/process.hpp"
#include "util/errno.hpp"

namespace runtime {

class ProcessManager {
public:
    explicit ProcessManager(Kernel& kernel)
        : kernel_(kernel), runner_(*this), resumer_(*this) {}

    Errno createProcess(Instance& instance,
                        std::span<const uint8_t>& program_bytes, uint32_t& pid);
    Errno runProcess(uint32_t pid, Instance& instance, uint32_t execve_stack);
    Errno cloneProcess(uint32_t pid, uint32_t& clone_pid);
    Errno getProcess(uint32_t pid, std::shared_ptr<Process>& proc_out);
    Errno destroyProcess(uint32_t pid);

    Errno readMemory(uint32_t pid, uint32_t kbuf, uint32_t pbuf,
                     uint32_t count);
    Errno readMemoryCString(uint32_t pid, uint32_t kbuf, uint32_t pbuf,
                            uint32_t maxlen);

    Errno writeMemory(uint32_t pid, uint32_t kbuf, uint32_t pbuf,
                      uint32_t count);

    const std::shared_ptr<runtime::ProcessManager>& getContext(size_t id);

private:
    friend class Kernel;

    operations::Operation runnerOperation() { return &runner_; }
    operations::Operation resumerOperation() { return &resumer_; }

    /* Imported process.run operation.  It switches to the target process at
     * the call's continuation boundary, so the run loop can save the kernel
     * stack and start the process entry with the process's own stack. */
    class Runner_ : public operations::OperationBase {
    public:
        explicit Runner_(ProcessManager& manager) : manager_(manager) {}

        operations::Continuation action(Instance& instance) override;
        operations::Continuation2 action2(Instance& instance,
                                          Value* stack_pointer) const override;

    private:
        ProcessManager& manager_;
    };

    /* Imported process.resume operation.  It delivers the resume value to a
     * process suspended in a syscall and switches back to that process at the
     * call's continuation boundary. */
    class Resumer_ : public operations::OperationBase {
    public:
        explicit Resumer_(ProcessManager& manager) : manager_(manager) {}

        operations::Continuation action(Instance& instance) override;
        operations::Continuation2 action2(Instance& instance,
                                          Value* stack_pointer) const override;

    private:
        ProcessManager& manager_;
    };

    Kernel& kernel_;
    Runner_ runner_;
    Resumer_ resumer_;

    std::vector<std::shared_ptr<Process>> processes_;
    std::stack<uint32_t> free_list_;

    std::shared_mutex mutex_;

    uint32_t allocateProcessId();
    void freeProcessId(uint32_t pid);
};

} // namespace runtime
