#include <iostream>
#include <string_view>
#include <utility>

#include "host/arch.hpp"
#include "runtime/context_manager.hpp"
#include "runtime/device_manager.hpp"
#include "runtime/interrupts.hpp"
#include "runtime/kernel.hpp"

namespace runtime {

namespace {

class ContextSwitch : public operations::OperationBase {
public:
    operations::Continuation action(Instance& instance) override {
        assert(false && "Use of deprecated Function!");
        return nullptr;
    }

    operations::Continuation2 action2(Instance& instance,
                                      Value* stack_pointer) const override {
        const uint32_t next_id = static_cast<uint32_t>(stack_pointer[-1].i32);
        Context& old_context = instance.getActiveContext();

        ContextManager& mgr = ContextManager::instance();
        Errno result = mgr.switchContext(instance, next_id);
        if (result != Errno::success) {
            stack_pointer[0] = static_cast<int32_t>(result);
            return {nullptr, stack_pointer + 1};
        }

        stack_pointer[0] = static_cast<int32_t>(Errno::success);
        old_context.setStackPointer(stack_pointer + 1);

        Context& new_context = instance.getActiveContext();
        return {nullptr, new_context.getStackPointer()};
    }
};

uint32_t findFunctionImportIndex(const grammar::Module& module,
                                 std::string_view module_name,
                                 std::string_view function_name) {
    uint32_t index = 0;
    for (const grammar::FunctionImport& import :
         module.getImportSection().getFunctionImports()) {
        if (import.getModule().value() == module_name &&
            import.getName().value() == function_name)
            return index;
        ++index;
    }

    return UINT32_MAX;
}

} // namespace

Expected<std::shared_ptr<Kernel>>
Kernel::create(const std::string& kernel_path) {
    std::ifstream file(kernel_path, std::ios::binary | std::ios::ate);
    if (!file)
        return Unexpected(ERROR("failed to open kernel file"));

    const std::ifstream::pos_type size = file.tellg();
    if (size < 0)
        return Unexpected(ERROR("failed to determine kernel file size"));

    file.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));

    file.read(reinterpret_cast<char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    if (!file)
        return Unexpected(ERROR("failed to read kernel file"));

    ByteCursor in(std::span<const std::uint8_t>(bytes.data(), bytes.size()));

    // parse module
    Expected<grammar::Module> module_exp = grammar::Module::parse(in);
    if (!module_exp)
        return Unexpected(PROPAGATE(module_exp));

    // create imports to be supplied
    Expected<Imports> imports_exp = Kernel::createImports();
    if (!imports_exp)
        return Unexpected(PROPAGATE(imports_exp));

    // create global state (functions, memories, debug info, ...)
    Expected<GlobalState> global_state_exp =
        GlobalState::create(*module_exp, std::move(*imports_exp));
    if (!global_state_exp)
        return Unexpected(PROPAGATE(global_state_exp));

    // create exports (entry points)
    Expected<std::shared_ptr<Exports>> exports_exp =
        Instance::createExports(*module_exp);
    if (!exports_exp)
        return Unexpected(PROPAGATE(exports_exp));

    class Builder : public Kernel {
    public:
        Builder(GlobalState&& global_state, std::shared_ptr<Exports>& exports,
                const grammar::Module& module)
            : Kernel(std::move(global_state), exports, module) {}
    };
    std::shared_ptr<Kernel> kernel = std::make_shared<Builder>(
        std::move(*global_state_exp), *exports_exp, *module_exp);

    kernel->process_run_idx_ =
        findFunctionImportIndex(*module_exp, "process", "run");
    kernel->process_resume_idx_ =
        findFunctionImportIndex(*module_exp, "process", "resume");

    // check if all handlers are there (interrupt, syscall, page fault)
    Expected<void> result = kernel->validateExports();
    if (!result)
        return Unexpected(PROPAGATE(result));

    // initialize support hw
    result = kernel->setupInterruptController();
    if (!result)
        return Unexpected(PROPAGATE(result));

    result = kernel->setupMMU();
    if (!result)
        return Unexpected(PROPAGATE(result));

    result = kernel->setupDeviceManager();
    if (!result)
        return Unexpected(PROPAGATE(result));

    result = kernel->setupProcessManager();
    if (!result)
        return Unexpected(PROPAGATE(result));

    return kernel;
}

bool Kernel::functionExists(uint32_t idx, size_t signature) {
    if (!getGlobalState().hasFunctionIndirect(idx))
        return false;

    Function& func = getGlobalState().getFunctionIndirect(idx);
    if (func.getSignature() != signature)
        return false;

    return true;
}

Expected<Imports> Kernel::createImports() {
    Imports imports;

    // Interrupts
    std::function<int32_t(Instance & instance)> interrupts_enable_func =
        [](Instance& instance) -> int32_t {
        // fmt::println("kernel: enable interrupts");
        return instance.as<Kernel>().controller_->enableInterrupts();
    };
    std::function<int32_t(Instance&)> interrupts_disable_func =
        [](Instance& instance) -> int32_t {
        // fmt::println("kernel: disable interrupts");
        return instance.as<Kernel>().controller_->disableInterrupts();
    };
    std::function<int32_t(Instance&)> interrupts_enabled_func =
        [](Instance& instance) -> int32_t {
        return instance.as<Kernel>().controller_->getInterruptsEnabled();
    };
    std::function<void(Instance&)> interrupt_idle_func =
        [](Instance& instance) -> void {
        instance.as<Kernel>().controller_->idle();
    };

    Function interrupts_enable =
        Function::createExternal(interrupts_enable_func);
    Function interrupts_disable =
        Function::createExternal(interrupts_disable_func);
    Function interrupts_enabled =
        Function::createExternal(interrupts_enabled_func);
    Function interrupt_idle = Function::createExternal(interrupt_idle_func);

    imports.emplace("interrupt.enable", std::move(interrupts_enable));
    imports.emplace("interrupt.disable", std::move(interrupts_disable));
    imports.emplace("interrupt.is_enabled", std::move(interrupts_enabled));
    imports.emplace("interrupt.idle", std::move(interrupt_idle));

    // Terminal
    std::function<void(Instance&, int32_t, int32_t)> terminal_write_func =
        [](Instance& instance, uint32_t buffer_offset, uint32_t len) -> void {
        Memory& memory = instance.getGlobalState().getMemory();
        std::vector<uint8_t> buffer(len);

        if (memory.load(buffer_offset, buffer)) {
            std::string_view msg(reinterpret_cast<char*>(buffer.data()), len);
            std::cout << msg << std::flush;
        }
    };

    Function terminal_write = Function::createExternal(terminal_write_func);

    // Console
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t)>
        console_out_func = [](Instance& instance, uint32_t buffer_offset,
                              uint32_t len,
                              uint32_t nwritten_offset) -> int32_t {
        Memory& memory = instance.getGlobalState().getMemory();
        std::vector<uint8_t> buffer(len);

        if (!memory.load(buffer_offset, buffer)) {
            return static_cast<int32_t>(Errno::BAD_ADDRESS);
        }

        std::string_view msg(reinterpret_cast<char*>(buffer.data()), len);
        std::cout << msg << std::flush;
        return static_cast<int32_t>(Errno::success);
    };

    Function console_out = Function::createExternal(console_out_func);

    imports.emplace("console.out", std::move(console_out));

    // Debug
    std::function<void(Instance&, int32_t, int32_t, int32_t)> debug_log_func =
        [](Instance& instance, uint32_t buffer_offset, uint32_t len,
           int32_t) -> void {
        Memory& memory = instance.getGlobalState().getMemory();
        std::vector<uint8_t> buffer(len);

        if (memory.load(buffer_offset, buffer)) {
            std::string_view msg(reinterpret_cast<char*>(buffer.data()), len);
            std::cerr << msg << std::flush;
        }
    };

    Function debug_log = Function::createExternal(debug_log_func);

    imports.emplace("debug.log", std::move(debug_log));

    // Context
    std::function<int32_t(Instance&)> context_get_func =
        [](Instance& instance) -> uint32_t {
        return instance.getActiveContext().getId();
    };
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t)>
        context_create_func = [](Instance& instance, uint32_t entry_func_idx,
                                 int32_t param1,
                                 uint32_t cid_out_offset) -> int32_t {
        Memory& memory = instance.getGlobalState().getMemory();
        if (!memory.contains(cid_out_offset, sizeof(int32_t))) {
            return static_cast<int32_t>(Errno::BAD_ADDRESS);
        }

        uint32_t cid;

        ContextManager& mgr = ContextManager::instance();
        auto result = mgr.createTrampoline(instance.as<Kernel>(),
                                           entry_func_idx, param1, cid);

        if (result != Errno::success)
            return static_cast<int32_t>(result);

        memory.store(cid_out_offset, cid);
        return static_cast<int32_t>(Errno::success);
    };
    std::function<int32_t(Instance&, int32_t)> context_destroy_func =
        [](Instance& instance, uint32_t cid) -> int32_t {
        /* ContextManager& mgr = ContextManager::instance();
        return std::to_underlying(mgr.destroyContext(cid)); */
        return static_cast<int32_t>(Errno::success);
    };
    Function context_get = Function::createExternal(context_get_func);
    Function context_create = Function::createExternal(context_create_func);
    Function context_destroy = Function::createExternal(context_destroy_func);
    Function context_switch(std::make_unique<ContextSwitch>(),
                            Function::Signature<int32_t(int32_t)>{});

    imports.emplace("context.get", std::move(context_get));
    imports.emplace("context.create", std::move(context_create));
    imports.emplace("context.destroy", std::move(context_destroy));
    imports.emplace("context.switch", std::move(context_switch));

    // Process
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t)>
        process_load_func = [](Instance& instance, uint32_t program_offset,
                               uint32_t program_size,
                               uint32_t pid_offset) -> int32_t {
        Memory& memory = instance.getGlobalState().getMemory();
        std::vector<uint8_t> program_buffer(program_size);

        if (!memory.load(program_offset, program_buffer)) {
            return static_cast<int32_t>(Errno::BAD_ADDRESS);
        }

        std::span<const uint8_t> program_bytes(program_buffer);

        uint32_t* pid_ptr;
        if (!memory.ptr(pid_offset, &pid_ptr)) {
            return static_cast<int32_t>(Errno::BAD_ADDRESS);
        }

        ProcessManager& proc_manager = *instance.as<Kernel>().proccess_manager_;
        return static_cast<int32_t>(
            proc_manager.createProcess(instance, program_bytes, *pid_ptr));
    };
    std::function<int32_t(Instance&, int32_t)> process_destroy_func =
        [](Instance& instance, uint32_t pid) -> int32_t {
        ProcessManager& proc_mgr = *instance.as<Kernel>().proccess_manager_;
        return std::to_underlying(proc_mgr.destroyProcess(pid));
    };
    std::function<int32_t(Instance&, int32_t)> process_terminate_func =
        [](Instance& instance, uint32_t pid) -> int32_t {
        ProcessManager& proc_mgr = *instance.as<Kernel>().proccess_manager_;
        std::shared_ptr<Process> proc;

        Errno result = proc_mgr.getProcess(pid, proc);
        if (result != Errno::success)
            return std::to_underlying(result);

        proc->getActiveContext().setRunState(Context::RunState::rdy);
        return std::to_underlying(Errno::success);
    };
    std::function<int32_t(Instance&, int32_t, int32_t)> process_clone_func =
        [](Instance& instance, uint32_t pid,
           uint32_t child_pid_offset) -> int32_t {
        uint32_t* child_pid_ptr;

        Memory& memory = instance.getGlobalState().getMemory();
        if (!memory.ptr(child_pid_offset, &child_pid_ptr)) {
            return static_cast<int32_t>(Errno::BAD_ADDRESS);
        }

        ProcessManager& proc_mgr = *instance.as<Kernel>().proccess_manager_;
        return static_cast<int32_t>(proc_mgr.cloneProcess(pid, *child_pid_ptr));
    };
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>
        process_read_memory_func = [](Instance& instance, uint32_t pid,
                                      uint32_t kbuf, uint32_t pbuf,
                                      uint32_t count) -> int32_t {
        ProcessManager& proc_mgr = *instance.as<Kernel>().proccess_manager_;
        Errno result = proc_mgr.readMemory(pid, kbuf, pbuf, count);
        return static_cast<int32_t>(result);
    };
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>
        process_read_memory_cstring_func = [](Instance& instance, uint32_t pid,
                                              uint32_t kbuf, uint32_t pbuf,
                                              uint32_t maxlen) -> int32_t {
        ProcessManager& proc_mgr = *instance.as<Kernel>().proccess_manager_;
        Errno result = proc_mgr.readMemoryCString(pid, kbuf, pbuf, maxlen);
        return static_cast<int32_t>(result);
    };
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>
        process_write_memory_func = [](Instance& instance, uint32_t pid,
                                       uint32_t kbuf, uint32_t pbuf,
                                       uint32_t count) -> int32_t {
        ProcessManager& proc_mgr = *instance.as<Kernel>().proccess_manager_;
        Errno result = proc_mgr.writeMemory(pid, kbuf, pbuf, count);
        return static_cast<int32_t>(result);
    };

    Function process_load = Function::createExternal(process_load_func);
    Function process_destroy = Function::createExternal(process_destroy_func);
    /* Replaced by the ProcessManager-owned Runner_ operation before the
     * kernel starts executing.  A null placeholder keeps module creation
     * independent of ProcessManager's construction order. */
    constexpr auto process_run_signature =
        Function::Signature<int32_t(int32_t, int32_t)>();
    Function process_run(static_cast<operations::Operation>(nullptr), 0, 2,
                         process_run_signature);
    Function process_terminate =
        Function::createExternal(process_terminate_func);
    Function process_clone = Function::createExternal(process_clone_func);
    Function process_resume(static_cast<operations::Operation>(nullptr), 0, 2,
                            process_run_signature);
    Function process_read_memory =
        Function::createExternal(process_read_memory_func);
    Function process_read_memory_cstring =
        Function::createExternal(process_read_memory_cstring_func);
    Function process_write_memory =
        Function::createExternal(process_write_memory_func);
    Function process_signal(
        std::make_unique<Signal>(),
        Function::Signature<int32_t(int32_t pid, int32_t handler_idx,
                                    int32_t signum)>());

    imports.emplace("process.load", std::move(process_load));
    imports.emplace("process.destroy", std::move(process_destroy));
    imports.emplace("process.run", std::move(process_run));
    imports.emplace("process.terminate", std::move(process_terminate));
    imports.emplace("process.clone", std::move(process_clone));
    imports.emplace("process.resume", std::move(process_resume));
    imports.emplace("process.read_memory", std::move(process_read_memory));
    imports.emplace("process.read_memory_cstring",
                    std::move(process_read_memory_cstring));
    imports.emplace("process.write_memory", std::move(process_write_memory));
    imports.emplace("process.signal", std::move(process_signal));

    // MMU
    std::function<int32_t(Instance&)> mmu_active_table_func =
        [](Instance& instance) -> int32_t {
        return static_cast<int32_t>(instance.as<Kernel>().mmu_->activeTable());
    };
    std::function<int32_t(Instance&, int32_t)> mmu_create_table_func =
        [](Instance& instance, uint32_t ptable_idx_offset) -> int32_t {
        uint32_t* ptable_idx_ptr;

        Memory& memory = instance.getGlobalState().getMemory();
        if (!memory.ptr(ptable_idx_offset, &ptable_idx_ptr)) {
            return static_cast<uint32_t>(Errno::BAD_ADDRESS);
        }

        return static_cast<int32_t>(
            instance.as<Kernel>().mmu_->createTable(*ptable_idx_ptr));
    };
    std::function<int32_t(Instance&, int32_t)> mmu_destroy_table_func =
        [](Instance& instance, uint32_t ptable_idx) -> int32_t {
        return static_cast<int32_t>(
            instance.as<Kernel>().mmu_->destroyTable(ptable_idx));
    };
    std::function<int32_t(Instance&, int32_t)> mmu_switch_table_func =
        [](Instance& instance, uint32_t table_idx) -> int32_t {
        return static_cast<int32_t>(
            instance.as<Kernel>().mmu_->loadTable(table_idx));
    };
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>
        mmu_map_page_func = [](Instance& instance, uint32_t ptable_idx,
                               uint32_t virt_addr, uint32_t offset,
                               int32_t prot) -> int32_t {
        return static_cast<int32_t>(instance.as<Kernel>().mmu_->mapPage(
            ptable_idx, virt_addr, offset, prot));
    };
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>
        mmu_unmap_page_func = [](Instance& instance, uint32_t ptable_idx,
                                 uint32_t virt_addr, uint32_t offset_offset,
                                 uint32_t prot_offset) -> int32_t {
        uint32_t* offset_ptr;
        int32_t* prot_ptr;

        Memory& memory = instance.getGlobalState().getMemory();
        if (!memory.ptr(offset_offset, &offset_ptr) ||
            !memory.ptr(prot_offset, &prot_ptr))
            return static_cast<int32_t>(Errno::BAD_ADDRESS);

        return static_cast<int32_t>(instance.as<Kernel>().mmu_->unmapPage(
            ptable_idx, virt_addr, offset_ptr, prot_ptr));
    };
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>
        mmu_get_page_func = [](Instance& instance, uint32_t ptable_idx,
                               uint32_t virt_addr, uint32_t offset_offset,
                               uint32_t prot_offset) -> int32_t {
        uint32_t* offset_ptr;
        int32_t* prot_ptr;

        Memory& memory = instance.getGlobalState().getMemory();
        if (!memory.ptr(offset_offset, &offset_ptr) ||
            !memory.ptr(prot_offset, &prot_ptr))
            return static_cast<int32_t>(Errno::BAD_ADDRESS);

        return static_cast<int32_t>(instance.as<Kernel>().mmu_->getPage(
            ptable_idx, virt_addr, offset_ptr, prot_ptr));
    };

    Function mmu_active_table = Function::createExternal(mmu_active_table_func);
    Function mmu_create_table = Function::createExternal(mmu_create_table_func);
    Function mmu_destroy_table =
        Function::createExternal(mmu_destroy_table_func);
    Function mmu_switch_table = Function::createExternal(mmu_switch_table_func);
    Function mmu_map_page = Function::createExternal(mmu_map_page_func);
    Function mmu_unmap_page = Function::createExternal(mmu_unmap_page_func);
    Function mmu_get_page = Function::createExternal(mmu_get_page_func);

    imports.emplace("mmu.active_table", std::move(mmu_active_table));
    imports.emplace("mmu.create_table", std::move(mmu_create_table));
    imports.emplace("mmu.destroy_table", std::move(mmu_destroy_table));
    imports.emplace("mmu.switch_table", std::move(mmu_switch_table));
    imports.emplace("mmu.map_page", std::move(mmu_map_page));
    imports.emplace("mmu.unmap_page", std::move(mmu_unmap_page));
    imports.emplace("mmu.get_page", std::move(mmu_get_page));

    // Device
    std::function<int32_t(Instance&, int32_t, int32_t, int32_t, int32_t)>
        device_io_func = [](Instance& instance, uint32_t port, int32_t cmd,
                            uint32_t buffer_offset,
                            uint32_t buffer_size) -> int32_t {
        Memory& memory = instance.getGlobalState().getMemory();
        if (!memory.contains(buffer_offset, buffer_size))
            return static_cast<int32_t>(Errno::BAD_ADDRESS);

        uint8_t* buffer_ptr;
        memory.ptr(buffer_offset, &buffer_ptr);

        std::span<uint8_t> buffer = std::span<uint8_t>(buffer_ptr, buffer_size);
        return static_cast<int32_t>(
            DeviceManager::instance().io(instance, port, cmd, buffer));
    };

    Function device_io = Function::createExternal(device_io_func);

    imports.emplace("device.io", std::move(device_io));

    return imports;
}

Expected<void> Kernel::validateExports() {
    auto it = exports_->find("sys_call_handler");
    if (it == exports_->end())
        return Unexpected(ERROR("no system call handler found"));

    const Export& syscall_handler = it->second;

    constexpr auto syscall_handler_signature = Function::Signature<int32_t(
        int32_t pid, int32_t nr, int32_t arg0, int32_t arg1, int32_t arg2,
        int32_t arg3, int32_t arg4, int32_t arg5)>();

    if (syscall_handler.signature != syscall_handler_signature)
        return Unexpected(
            ERROR(fmt::format("syscall handler has a wrong signature; "
                              "expected signature '{}' but found '{}'",
                              syscall_handler_signature.value,
                              syscall_handler.func_type.toString())));

    it = exports_->find("page_fault_handler");
    if (it == exports_->end())
        return Unexpected(ERROR("no page fault handler found"));

    const Export& page_fault_handler = it->second;

    constexpr auto page_fault_handler_signature = Function::Signature<void(
        int32_t pid, int32_t fault_addr, int32_t is_write)>();

    if (page_fault_handler.signature != page_fault_handler_signature)
        return Unexpected(
            ERROR(fmt::format("page fault handler has a wrong signature; "
                              "expected signature '{}' but found '{}'",
                              page_fault_handler_signature.value,
                              page_fault_handler.func_type.toString())));

    return {};
}

Expected<void> Kernel::setupInterruptController() {
    auto it = exports_->find("interrupt_handler");
    if (it == exports_->end())
        return Unexpected(ERROR("no interrupt handler found"));

    const Export& interrupt_handler = it->second;

    constexpr auto interrupt_handler_signature =
        Function::Signature<void(int32_t pid, int32_t port)>();

    if (interrupt_handler.signature != interrupt_handler_signature)
        return Unexpected(
            ERROR(fmt::format("interrupt handler has a wrong signature; "
                              "expected signature '{}' but found '{}'",
                              interrupt_handler_signature.value,
                              interrupt_handler.func_type.toString())));

    controller_ =
        std::make_unique<InterruptController>(interrupt_handler.func_idx);
    return {};
}

Expected<void> Kernel::setupMMU() {
    auto it = exports_->find("page_fault_handler");
    if (it == exports_->end())
        return Unexpected(ERROR("no page fault handler found"));

    const Export& page_fault_handler = it->second;

    constexpr auto interrupt_handler_signature = Function::Signature<void(
        int32_t pid, int32_t fault_addr, int32_t is_write)>();

    if (page_fault_handler.signature != interrupt_handler_signature)
        return Unexpected(
            ERROR(fmt::format("page fault handler has a wrong signature; "
                              "expected signature '{}' but found '{}'",
                              interrupt_handler_signature.value,
                              page_fault_handler.func_type.toString())));

    mmu_ = std::make_unique<MemoryManagementUnit>(getGlobalState().getMemory(),
                                                  page_fault_handler.func_idx);
    return {};
}

Expected<void> Kernel::setupDeviceManager() {
    // plugin generic hardware
    DeviceManager& dev_mgr = DeviceManager::instance();

    dev_mgr.registerController(controller_);

    return {};
}

Expected<void> Kernel::setupProcessManager() {
    proccess_manager_ = std::make_unique<ProcessManager>(*this);

    constexpr auto process_operation_signature =
        Function::Signature<int32_t(int32_t, int32_t)>();
    std::vector<Function>& functions = getGlobalState().getFunctions();

    if (process_run_idx_ != UINT32_MAX) {
        assert(process_run_idx_ < functions.size());
        functions[process_run_idx_] =
            Function(proccess_manager_->runnerOperation(), 0, 2,
                     process_operation_signature);
    }

    if (process_resume_idx_ != UINT32_MAX) {
        assert(process_resume_idx_ < functions.size());
        functions[process_resume_idx_] =
            Function(proccess_manager_->resumerOperation(), 0, 2,
                     process_operation_signature);
    }

    return {};
}

void Kernel::run(operations::OperationBase& entry) {
    host::Arch& arch = host::Arch::instance();

    active_instance_ = this;

    Context::RunState state = getActiveContext().getRunState();
    assert(state == Context::RunState::rdy);
    getActiveContext().setRunState(Context::RunState::running);
    getActiveContext().getEpilogues().push(nullptr);

    operations::Continuation2 continuation =
        entry.action2(*active_instance_,
                      active_instance_->getActiveContext().getStackPointer());
    while (continuation.next) {
        continuation = continuation.next->action2(*active_instance_,
                                                  continuation.stack_pointer);

        // check irq
        if (!continuation.next && controller_->getInterruptsEnabled())
            continuation =
                controller_->next(active_instance_->getActiveContext(),
                                  continuation.stack_pointer);

        /* Handle host events. */
        arch.tick();

        // check for epilogues
        if (!continuation.next)
            continuation.next =
                active_instance_->getActiveContext().getEpilogues().pop();
    }

    fmt::println("shutting down...");

    // reset program
    active_instance_->getActiveContext().setRunState(Context::RunState::rdy);
}

} // namespace runtime
