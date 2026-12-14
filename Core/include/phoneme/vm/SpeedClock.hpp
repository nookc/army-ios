#pragma once

// Tang toc game (x1 .. x50): dong ho ao ma MIDlet nhin thay.
// - System.currentTimeMillis / nanoTime chay nhanh gap N lan.
// - Thread.sleep, Object.wait(timeout), java.util.Timer cho ngan di N lan.
// Dong ho ao luon tang dan (khong nhay lui khi doi toc do).
// Dung chung cho moi game dang chay trong tien trinh.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>

namespace phoneme::vm::speed {

struct SpeedState {
    std::mutex mutex;
    double factor = 1.0;
    std::int64_t anchor_real_ns = 0;
    std::int64_t anchor_virtual_ns = 0;
    std::atomic<bool> active {false};
};

inline SpeedState& speed_state() noexcept {
    static SpeedState state;
    return state;
}

inline std::int64_t steady_now_ns() noexcept {
    return static_cast<std::int64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
}

/// Do lech (ns) giua dong ho ao va dong ho that tai thoi diem `real_now_ns`.
inline std::int64_t virtual_offset_ns(std::int64_t real_now_ns) noexcept {
    SpeedState& state = speed_state();
    if (!state.active.load(std::memory_order_acquire)) return 0;
    std::scoped_lock lock(state.mutex);
    const double elapsed =
        static_cast<double>(real_now_ns - state.anchor_real_ns) * state.factor;
    return state.anchor_virtual_ns + static_cast<std::int64_t>(elapsed) -
           real_now_ns;
}

inline double factor() noexcept {
    SpeedState& state = speed_state();
    if (!state.active.load(std::memory_order_acquire)) return 1.0;
    std::scoped_lock lock(state.mutex);
    return state.factor;
}

/// System.currentTimeMillis cua game.
inline std::int64_t current_time_millis() noexcept {
    const std::int64_t real_now = steady_now_ns();
    const auto wall = static_cast<std::int64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    return wall + virtual_offset_ns(real_now) / 1'000'000;
}

/// System.nanoTime cua game.
inline std::int64_t nano_time() noexcept {
    const std::int64_t real_now = steady_now_ns();
    return real_now + virtual_offset_ns(real_now);
}

/// Doi thoi gian cho (ms, theo dong ho game) ra thoi gian that.
inline std::int64_t to_real_millis(std::int64_t virtual_millis) noexcept {
    if (virtual_millis <= 0) return virtual_millis;
    const double current = factor();
    if (current <= 1.0) return virtual_millis;
    const auto scaled =
        static_cast<std::int64_t>(static_cast<double>(virtual_millis) / current);
    return scaled < 1 ? 1 : scaled;
}

inline void set_factor(double requested) noexcept {
    double next = requested;
    if (!(next >= 1.0)) next = 1.0;
    if (next > 50.0) next = 50.0;
    SpeedState& state = speed_state();
    std::scoped_lock lock(state.mutex);
    const std::int64_t real_now = steady_now_ns();
    std::int64_t virtual_now = real_now;
    if (state.active.load(std::memory_order_relaxed)) {
        virtual_now = state.anchor_virtual_ns +
                      static_cast<std::int64_t>(
                          static_cast<double>(real_now - state.anchor_real_ns) *
                          state.factor);
    }
    state.anchor_real_ns = real_now;
    state.anchor_virtual_ns = virtual_now;
    state.factor = next;
    // Giu dong ho ao (ke ca khi ve x1) de thoi gian game khong nhay lui.
    state.active.store(true, std::memory_order_release);
}

} // namespace phoneme::vm::speed
