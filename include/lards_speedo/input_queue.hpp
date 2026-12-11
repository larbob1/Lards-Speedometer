#pragma once
#include "controls.hpp"
#include <atomic>

namespace lards_speedo {
// Single presentation-thread producer, single script-thread consumer.
// Overflow and focus loss are reset barriers; discard stale queued input.
// A reset does not need a free slot in the bounded event queue.
class InputQueue {
public:
    static constexpr unsigned capacity=64;
    bool push(ControlKey key) noexcept {
        if(key==ControlKey::focus_lost){
            reset_.store(true,std::memory_order_release);return true;
        }
        const auto w=write_.load(std::memory_order_relaxed);
        const auto next=(w+1)%capacity;
        if(next==read_.load(std::memory_order_acquire)){
            reset_.store(true,std::memory_order_release);return false;
        }
        keys_[w]=key;write_.store(next,std::memory_order_release);return true;
    }
    template<class Handle>
    void drain(Handle&& handle){
        const bool reset=reset_.exchange(false,std::memory_order_acq_rel);
        const auto end=write_.load(std::memory_order_acquire);
        auto r=read_.load(std::memory_order_relaxed);
        if(reset){
            read_.store(end,std::memory_order_release);
            handle(ControlKey::focus_lost);return;
        }
        while(r!=end){
            if(reset_.load(std::memory_order_acquire))return;
            const auto key=keys_[r];r=(r+1)%capacity;
            read_.store(r,std::memory_order_release);
            handle(key);
        }
    }
private:
    std::array<ControlKey,capacity> keys_{};
    std::atomic<unsigned> read_{0},write_{0};
    std::atomic<bool> reset_{false};
};
}
