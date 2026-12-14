#pragma once

#include "hw/mem/mmu.hpp"
#include "runtime/instance.hpp"
#include "runtime/process_manager.hpp"

namespace runtime {

using hw::mem::MemoryManagementUnit;

class Kernel : public TaggedInstance<Kernel> {
public:
    static Expected<std::shared_ptr<Kernel>>
    create(const std::string& kernel_path);

    MemoryManagementUnit& getMMU() { return *mmu_; }
    ProcessManager& getProcessManager() { return *proccess_manager_; }

    void switchToInstance(Instance& instance) { active_instance_ = &instance; }
    // void switchBack() { active_instance_ = this; }

    operations::Continuation callPageFaultHandler();

    bool functionExists(uint32_t idx, size_t signature);

    void signal(Process& proc) {
        active_instance_ = &proc;
        getActiveContext().suspend(*this);
    }

    void suspend(Instance& instance) {
        active_instance_ = this;
        getActiveContext().suspend(instance);
    }

    Instance& resume() {
        active_instance_ = &getActiveContext().resume();
        return *active_instance_;
    }

    std::shared_ptr<InterruptController> controller_;

protected:
    Kernel(GlobalState&& global_state, std::shared_ptr<Exports>& exports,
           const grammar::Module& module)
        : TaggedInstance<Kernel>(std::move(global_state), exports, module) {}

private:
    Instance* active_instance_;
    // std::stack<std::reference_wrapper<Instance>> suspended_instances_;

    std::unique_ptr<MemoryManagementUnit> mmu_;
    std::unique_ptr<ProcessManager> proccess_manager_;
    uint32_t process_run_idx_ = UINT32_MAX;
    uint32_t process_resume_idx_ = UINT32_MAX;

    static Expected<Imports> createImports();

    Expected<void> validateExports();

    Expected<void> setupInterruptController();
    Expected<void> setupMMU();
    Expected<void> setupDeviceManager();
    Expected<void> setupProcessManager();

    void run(operations::OperationBase& operation) override;
};

} // namespace runtime
