#include "lards_speedo/input_queue.hpp"
#include <iostream>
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
    return 0;
}
