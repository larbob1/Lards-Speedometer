#pragma once
#include "controls.hpp"
#include <atomic>
#include <algorithm>
#include <array>
#include <cstdint>
#include <mutex>

namespace lards_speedo {
// Multiple callback producers, one control-thread consumer. Producers never
// wait for the lock; contention or overflow requests a fail-closed reset.
// No handler (including configuration I/O) runs under the queue lock.
class InputQueue {
public:
    static constexpr unsigned capacity=64;
    bool push(ControlKey key) noexcept {
        if(key==ControlKey::focus_lost){request_reset();return true;}
        if(recovering())return false;
        try{
            std::unique_lock<std::mutex> lock(mutex_,std::try_to_lock);
            if(!lock.owns_lock()||count_>=capacity-1){request_reset();return false;}
            if(recovering())return false;
            keys_[count_++]=key;
            return true;
        }catch(...){request_reset();return false;}
    }
    std::uint64_t reset_epoch() const noexcept {
        return requested_.load(std::memory_order_acquire);
    }
    // Read completion first: a request cannot disappear between dequeue
    // and handler completion. A later request remains pending even when
    // the consumer acknowledges its earlier snapshot.
    bool recovering() const noexcept {
        const auto done=completed_.load(std::memory_order_acquire);
        return reset_epoch()!=done;
    }
    bool reset_pending() const noexcept {return recovering();}
    template<class Handle>
    void drain(Handle&& handle){
        std::array<ControlKey,capacity> batch{};
        unsigned count=0;
        std::uint64_t epoch=0;
        bool reset=false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            epoch=reset_epoch();
            reset=epoch!=completed_.load(std::memory_order_relaxed);
            if(!reset){
                count=count_;
                std::copy_n(keys_.begin(),count,batch.begin());
            }
            count_=0;
        }
        if(reset){
            // An exception leaves recovery pending; never acknowledge a
            // reset that did not finish. Only the consumer writes completed_.
            handle(ControlKey::focus_lost);
            completed_.store(epoch,std::memory_order_release);
            return;
        }
        for(unsigned i=0;i<count;++i){
            if(recovering())return;
            try{
                handle(batch[i]);
            }catch(...){
                // A partial batch may have changed modal state. Discard all
                // remaining and concurrently queued keys through a reset.
                request_reset();
                throw;
            }
        }
    }
private:
    void request_reset() noexcept {requested_.fetch_add(1,std::memory_order_acq_rel);}
    std::mutex mutex_;
    std::array<ControlKey,capacity> keys_{};
    unsigned count_=0;
    std::atomic<std::uint64_t> requested_{0},completed_{0};
};
}
