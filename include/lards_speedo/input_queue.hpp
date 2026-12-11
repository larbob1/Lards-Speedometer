#pragma once
#include "controls.hpp"
#include <atomic>
#include <mutex>

namespace lards_speedo {
// Multiple callback producers, one control-thread consumer. Producers never
// wait for the lock; contention or overflow requests a fail-closed reset.
// No handler (including configuration I/O) runs under the queue lock.
class InputQueue {
public:
    static constexpr unsigned capacity=64;
    bool push(ControlKey key) noexcept {
        if(key==ControlKey::focus_lost){
            reset_.store(true,std::memory_order_release);return true;
        }
        if(recovering())return false;
        try{
            std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
            if(!lock.owns_lock()||count_>=capacity-1){
                reset_.store(true,std::memory_order_release);return false;
            }
            if(recovering())return false;
            keys_[count_++]=key;
            return true;
        }catch(...){
            reset_.store(true,std::memory_order_release);return false;
        }
    }
    bool reset_pending() const noexcept {
        return reset_.load(std::memory_order_acquire);
    }
    // Stay inhibited throughout reset handling, not just until dequeue.
    bool recovering() const noexcept {
        return reset_pending()||handling_reset_.load(std::memory_order_acquire);
    }
    template<class Handle>
    void drain(Handle&& handle){
        std::array<ControlKey,capacity> batch{};
        unsigned count=0;
        bool reset=false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            handling_reset_.store(true,std::memory_order_release);
            reset=reset_.exchange(false,std::memory_order_acq_rel);
            if(!reset)handling_reset_.store(false,std::memory_order_release);
            if(!reset){
                count=count_;
                std::copy_n(keys_.begin(),count,batch.begin());
            }
            count_=0;
        }
        if(reset){
            try{handle(ControlKey::focus_lost);}
            catch(...){reset_.store(true,std::memory_order_release);handling_reset_.store(false,std::memory_order_release);throw;}
            handling_reset_.store(false,std::memory_order_release);return;
        }
        for(unsigned i=0;i<count;++i){
            if(reset_pending())return;
            handle(batch[i]);
        }
    }
private:
    std::mutex mutex_;
    std::array<ControlKey,capacity> keys_{};
    unsigned count_=0;
    std::atomic<bool> reset_{false},handling_reset_{false};
};
}
