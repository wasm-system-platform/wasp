#pragma once

#include <atomic>

#include "host/arch.hpp"
#include "runtime/context.hpp"
#include "runtime/handler.hpp"
#include "runtime/operations/operations.hpp"

namespace runtime {

constexpr uint32_t INVALID_PORT = static_cast<uint32_t>(-1);

class InterruptController {
public:
    InterruptController(uint32_t interrupt_handler_idx)
        : interrupt_handler_(
              std::make_unique<Interrupt>(*this, interrupt_handler_idx)) {}

    bool getInterruptsEnabled() { return interrupts_enabled_; }
    bool enableInterrupts() {
        bool old = interrupts_enabled_;
        interrupts_enabled_ = true;
        return old;
    }
    bool disableInterrupts() {
        bool old = interrupts_enabled_;
        interrupts_enabled_ = false;
        return old;
    }

    operations::Continuation2 next(Context& ctxt, Value* stack_pointer) {
        uint32_t port = interrupts_->pop();
        if (port == INVALID_PORT)
            return {nullptr, stack_pointer};

        stack_pointer[0] = static_cast<int32_t>(port);
        return {interrupt_handler_.get(), stack_pointer + 1};
    }

    void idle() { interrupts_->wait(); }

    void interrupt(uint32_t port) { interrupts_->push(port); }

private:
    class Buffer {
    public:
        void push(uint32_t port) {
            const uint32_t head = head_.load();
            const uint32_t next = (head + 1) % data_.size();

            while (next == tail_.load()) {
                tail_.wait(next);
            }

            data_[head] = port;
            head_.store(next);
            head_.notify_all();
        }

        uint32_t pop() {
            uint32_t tail = tail_.load();

            if (tail == head_.load())
                return INVALID_PORT;

            uint32_t port = data_[tail];
            uint32_t next = static_cast<uint32_t>((tail + 1) % data_.size());
            tail_.store(next);
            tail_.notify_one();
            return port;
        }

        void wait() {
            host::Arch& arch = host::Arch::instance();

            while (true) {
                const auto head = head_.load();
                const auto tail = tail_.load();

                if (tail != head) {
                    return;
                }

                arch.wait(head_, head);
            }
        }

    private:
        std::atomic<uint32_t> head_{0};
        std::atomic<uint32_t> tail_{0};
        std::array<uint32_t, UINT8_MAX> data_;
    };

    std::unique_ptr<Buffer> interrupts_ = std::make_unique<Buffer>();

    bool interrupts_enabled_ = false;
    std::unique_ptr<Interrupt> interrupt_handler_;
};

} // namespace runtime
