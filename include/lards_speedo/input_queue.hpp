#pragma once
#include "controls.hpp"
#include <atomic>

namespace lards_speedo {
// Single presentation-thread producer, single script-thread consumer.
// Overflow is explicit; the consumer discards the batch and exits modal mode.
class InputQueue {
public:
    static constexpr unsigned capacity=64;
    bool push(ControlKey key) noexcept {
        const auto w=write_.load(std::memory_order_relaxed);
        const auto next=(w+1)%capacity;
        if(next==read_.load(std::memory_order_acquire)){
            overflow_.store(true,std::memory_order_release);return false;
        }
        keys_[w]=key;write_.store(next,std::memory_order_release);return true;
    }
    template<class Handle>
    void drain(Handle&& handle){
        const auto end=write_.load(std::memory_order_acquire);
        auto r=read_.load(std::memory_order_relaxed);
        if(overflow_.exchange(false,std::memory_order_acq_rel)){
            read_.store(end,std::memory_order_release);
            handle(ControlKey::focus_lost);return;
        }
        while(r!=end){
            const auto key=keys_[r];r=(r+1)%capacity;
            read_.store(r,std::memory_order_release);
            handle(key);
        }
    }
private:
    std::array<ControlKey,capacity> keys_{};
    std::atomic<unsigned> read_{0},write_{0};
    std::atomic<bool> overflow_{false};
};
}
