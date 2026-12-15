#pragma once
#include <chrono>

namespace lards_speedo {
// Single callback-thread owner. Three retries per activation, each delayed
// 250 ms. A lifetime budget avoids indefinite intermittent error/log storms.
class CallbackRecovery {
public:
    using Clock=std::chrono::steady_clock;
    using Time=Clock::time_point;
    static constexpr unsigned max_retries=3;
    static constexpr auto delay=std::chrono::milliseconds(250);
    bool can_attempt(Time now) const noexcept {
        return !disabled_&&(!waiting_||now>=due_);
    }
    bool failed(Time now) noexcept {
        if(disabled_||retries_>=max_retries){disabled_=true;return false;}
        ++retries_;
        waiting_=true;
        due_=now+delay;
        return true;
    }
private:
    Time due_{};
    unsigned retries_=0;
    bool waiting_=false,disabled_=false;
};
}
