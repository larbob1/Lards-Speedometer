#include "lards_speedo/input_queue.hpp"
#include <iostream>
#include <thread>
using namespace lards_speedo;
int main(){
    InputQueue q;
    std::vector<ControlKey> events;
    auto drain=[&]{q.drain([&](ControlKey k){events.push_back(k);});};
    if(!q.push(ControlKey::f4)||!q.push(ControlKey::left)||!q.push(ControlKey::f4))return 1;
    drain();if(events!=std::vector<ControlKey>{ControlKey::f4,ControlKey::left,ControlKey::f4})return 2;
    events.clear();drain();if(!events.empty())return 3;
    for(unsigned i=0;i<InputQueue::capacity-1;++i)if(!q.push(ControlKey::up))return 4;
    if(q.push(ControlKey::down))return 5;
    drain();if(events!=std::vector<ControlKey>{ControlKey::focus_lost})return 6;
    events.clear();if(!q.push(ControlKey::f11))return 7;
    drain();if(events!=std::vector<ControlKey>{ControlKey::f11})return 8;
    // Focus loss must discard pending toggles, not reopen a stale modal.
    events.clear();
    q.push(ControlKey::f4);q.push(ControlKey::right);q.push(ControlKey::focus_lost);
    drain();if(events!=std::vector<ControlKey>{ControlKey::focus_lost})return 9;
    events.clear();drain();if(!events.empty())return 10;
    // Reset is available even with the ordinary ring full.
    for(unsigned i=0;i<InputQueue::capacity-1;++i)if(!q.push(ControlKey::f11))return 11;
    if(!q.push(ControlKey::focus_lost))return 12;
    drain();if(events!=std::vector<ControlKey>{ControlKey::focus_lost})return 13;
    events.clear();q.push(ControlKey::f4);
    drain();if(events!=std::vector<ControlKey>{ControlKey::f4})return 14;
    // Events from two callbacks may race. Either the full accepted batch is
    // delivered or contention is explicitly reported as a reset.
    for(int trial=0;trial<100;++trial){
        InputQueue concurrent;
        std::atomic<bool> go{false};
        std::atomic<unsigned> accepted{0},refused{0};
        auto producer=[&](ControlKey key){
            while(!go.load(std::memory_order_acquire))std::this_thread::yield();
            for(int i=0;i<16;++i){
                if(concurrent.push(key))++accepted;else ++refused;
            }
        };
        std::thread a(producer,ControlKey::up),b(producer,ControlKey::down);
        go.store(true,std::memory_order_release);a.join();b.join();
        events.clear();
        concurrent.drain([&](ControlKey k){events.push_back(k);});
        if(accepted+refused!=32)return 15;
        if(refused){
            if(events!=std::vector<ControlKey>{ControlKey::focus_lost})return 16;
        }else if(events.size()!=32||
            std::count(events.begin(),events.end(),ControlKey::up)!=16||
            std::count(events.begin(),events.end(),ControlKey::down)!=16)return 17;
        if(concurrent.reset_pending()||!concurrent.push(ControlKey::f4))return 18;
        events.clear();concurrent.drain([&](ControlKey k){events.push_back(k);});
        if(events!=std::vector<ControlKey>{ControlKey::f4})return 19;
    }
    // Reentrant push from a handler must not deadlock or change this batch.
    InputQueue next;
    next.push(ControlKey::f4);
    events.clear();
    next.drain([&](ControlKey k){events.push_back(k);next.push(ControlKey::f11);});
    if(events!=std::vector<ControlKey>{ControlKey::f4})return 20;
    events.clear();next.drain([&](ControlKey k){events.push_back(k);});
    if(events!=std::vector<ControlKey>{ControlKey::f11})return 21;
    InputQueue recovery;
    recovery.push(ControlKey::focus_lost);
    if(!recovery.recovering())return 22;
    bool rejected=false;
    recovery.drain([&](ControlKey k){
        rejected=k==ControlKey::focus_lost&&recovery.recovering()&&!recovery.push(ControlKey::f4);
    });
    if(!rejected||recovery.recovering()||!recovery.push(ControlKey::f4))return 23;
    InputQueue epochs;
    epochs.push(ControlKey::focus_lost);
    const auto first=epochs.reset_epoch();
    unsigned resets=0;
    epochs.drain([&](ControlKey k){
        if(k==ControlKey::focus_lost)++resets;
        epochs.push(ControlKey::focus_lost);
    });
    if(resets!=1||!epochs.recovering()||epochs.reset_epoch()==first||epochs.push(ControlKey::f11))return 24;
    epochs.drain([&](ControlKey k){if(k==ControlKey::focus_lost)++resets;});
    if(resets!=2||epochs.recovering())return 25;
    epochs.push(ControlKey::focus_lost);
    try{epochs.drain([](ControlKey){throw 1;});return 26;}
    catch(int){}
    if(!epochs.recovering()||epochs.push(ControlKey::f4))return 27;
    epochs.drain([&](ControlKey k){if(k==ControlKey::focus_lost)++resets;});
    if(resets!=3||epochs.recovering())return 28;
    epochs.push(ControlKey::up);epochs.push(ControlKey::down);
    events.clear();
    epochs.drain([&](ControlKey k){events.push_back(k);epochs.push(ControlKey::focus_lost);});
    if(events!=std::vector<ControlKey>{ControlKey::up}||!epochs.recovering())return 29;
    events.clear();epochs.drain([&](ControlKey k){events.push_back(k);});
    if(events!=std::vector<ControlKey>{ControlKey::focus_lost}||epochs.recovering())return 30;
    InputQueue failed;
    failed.push(ControlKey::f4);failed.push(ControlKey::right);
    try{
        failed.drain([&](ControlKey){failed.push(ControlKey::f11);throw 1;});
        return 31;
    }catch(int){}
    if(!failed.recovering()||failed.push(ControlKey::enter))return 32;
    events.clear();failed.drain([&](ControlKey k){events.push_back(k);});
    if(events!=std::vector<ControlKey>{ControlKey::focus_lost}||failed.recovering())return 33;
    if(!failed.push(ControlKey::f4))return 34;
    events.clear();failed.drain([&](ControlKey k){events.push_back(k);});
    if(events!=std::vector<ControlKey>{ControlKey::f4})return 35;
    return 0;
}
