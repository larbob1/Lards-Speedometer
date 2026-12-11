#include "lards_speedo/designer.hpp"
#include <iostream>

using namespace lards_speedo;
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* msg){if(!ok){++failures;std::cerr<<msg<<'\n';}};
    Designer d;
    const auto original=d.export_text();
    check(!original.empty()&&d.theme().count==2,"valid initial design");
    check(!d.can_undo()&&!d.can_redo(),"empty history");
    check(!d.remove(0)&&d.export_text()==original&&!d.can_undo(),"last speed cannot be removed");
    Layer rect{LayerKind::rectangle,10,100,180,10,0,0,0x00ffffffu,{}};
    check(d.add(rect)&&d.theme().count==3,"add layer");
    check(d.reorder(2,0)&&d.theme().layers[0].kind==LayerKind::rectangle,"move layer");
    check(d.undo()&&d.theme().layers[2].kind==LayerKind::rectangle,"undo reorder");
    check(d.redo()&&d.theme().layers[0].kind==LayerKind::rectangle,"redo reorder");
    auto bad=rect;bad.x=199;
    const auto before=d.export_text();
    check(!d.edit(0,bad)&&d.export_text()==before,"invalid geometry transactional");
    rect.color=0xff00ffffu;
    check(d.edit(0,rect)&&d.theme().layers[0].color==rect.color,"edit color");
    check(d.undo()&&d.can_redo(),"undo color");
    check(d.set_range(150)&&!d.can_redo(),"new edit discards redo");
    check(!d.set_range(0)&&d.theme().max_mph==150,"range validation");
    auto preview=d.preview(26.8224,Unit::mph);
    check(preview.count==3&&std::string_view(preview.commands[1].label.data())=="60","live preview mph");
    preview=d.preview(25,Unit::kmh);
    check(std::string_view(preview.commands[1].label.data())=="90","live preview kmh");
    check(d.preview(-1,Unit::mph).count==0,"invalid simulated speed hidden");
    check(d.import_text(original)&&d.export_text()==original,"import replaces document");
    check(d.undo()&&d.theme().count==3,"undo import");
    const auto current=d.export_text();
    check(!d.import_text("version 2")&&d.export_text()==current,"invalid import preserves document");
    check(!d.edit(32,rect)&&!d.reorder(32,0)&&!d.remove(32),"index bounds");
    Designer history;
    for(unsigned i=0;i<40;++i)check(history.set_range(100+i),"history edit");
    unsigned count=0;while(history.undo())++count;
    check(count==Designer::history_limit,"bounded undo history");
    count=0;while(history.redo())++count;
    check(count==Designer::history_limit&&history.theme().max_mph==139,"bounded redo history");
    Designer full;
    for(unsigned i=2;i<32;++i)check(full.add(rect),"fill layer capacity");
    check(!full.add(rect)&&full.theme().count==32,"layer budget");
    return failures?1:0;
}
