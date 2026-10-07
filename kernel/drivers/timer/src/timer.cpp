#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/drivers/timer.hpp>
namespace minios::drivers::timer {
namespace {
std::uint64_t ticks;
std::uint32_t frequency;
bool running;
TickSink tick_sink;
void on_irq() {
    ++ticks;
    if (tick_sink != nullptr) {
        tick_sink(ticks);
    }
}
} // namespace
bool initialize(std::uint32_t requested_frequency, TickSink sink) {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    if (running || !arch::x86_64::start_pit(requested_frequency, on_irq)) {
        arch::x86_64::restore_interrupts(flags);
        return false;
    }
    ticks = 0;
    frequency = requested_frequency;
    tick_sink = sink;
    running = true;
    arch::x86_64::restore_interrupts(flags);
    return true;
}
Snapshot snapshot() {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    const Snapshot result{ticks, frequency, running};
    arch::x86_64::restore_interrupts(flags);
    return result;
}
void stop() {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    arch::x86_64::stop_pit();
    running = false;
    tick_sink = nullptr;
    arch::x86_64::restore_interrupts(flags);
}
} // namespace minios::drivers::timer
