#include "lards_speedo/session.hpp"
#include <iostream>

using namespace lards_speedo;
using namespace std::chrono_literals;
int main() {
    Session session;
    Settings settings;
    const Session::Time start{};
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    check(session.should_sample(start),"initial sample due");
    check(session.frame(start,settings).count==0,"no initial telemetry");
    session.accept({20,true,true},start);
    check(!session.should_sample(start+49ms),"no early sample");
    check(session.should_sample(start+50ms),"20 Hz sample due");
    check(session.frame(start+249ms,settings).count==2,"fresh sample visible");
    check(session.frame(start+250ms,settings).count==0,"stale hidden");
    session.accept({20,true,true},start+300ms);
    check(session.frame(start+300ms,settings).count==2,"recover from stale sample");
    settings.theme=Theme::classic_analog;
    check(session.frame(start+300ms,settings).count>2,"theme change redraw");
    settings.enabled=false;
    check(session.frame(start+301ms,settings).count==0,"disabled immediately");
    settings.enabled=true;
    session.accept({0,false,true},start+350ms);
    check(session.frame(start+350ms,settings).count==0,"exit hides");
    session.accept({20,true,true},start+400ms);
    check(session.frame(start+399ms,settings).count==0,"clock reversal hidden");
    check(session.should_sample(start+399ms),"clock reversal resample");
    session.invalidate();
    check(session.frame(start+400ms,settings).count==0,"host invalidated");
    check(session.should_sample(start+400ms),"resample after invalidation");
    return failures?1:0;
}
