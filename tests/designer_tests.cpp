#include "lards_speedo/designer.hpp"
#include <iostream>
#include <chrono>
#include "lards_speedo/theme_catalog.hpp"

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
    Designer templates;
    const auto blank=templates.export_text();
    constexpr std::array<Theme,4> presets={Theme::digital_sport,Theme::classic_analog,Theme::minimal,Theme::vice_neon};
    constexpr std::array<std::size_t,4> counts={4,15,2,5};
    for(std::size_t i=0;i<presets.size();++i){
        check(templates.use_template(presets[i])&&templates.theme().count==counts[i],"template valid");
        const auto data=templates.export_text();
        CustomTheme parsed;
        check(!data.empty()&&parse_custom_theme(data,parsed)&&export_custom_theme(parsed)==data,"template export roundtrip");
        for(auto unit:{Unit::mph,Unit::kmh}){
            for(double mps:{0.0,20.0,90.0}){
                const auto view=templates.preview(mps,unit);
                check(view.count>0&&view.count<=counts[i],"template preview bounded");
            }
        }
        check(templates.undo()&&templates.export_text()==blank,"template selection undoable");
        check(templates.redo()&&templates.export_text()==data,"template redo");
        check(templates.undo(),"restore blank for next template");
    }
    check(!templates.use_template(static_cast<Theme>(255))&&templates.export_text()==blank,"invalid template preserves design");
    // Verify all four exported templates are discoverable by the mod's
    // actual on-disk catalog, without any designer dependency in the reader.
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("speedo-designer-export-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;if(!fs::create_directory(root,ec)||ec)return 1;
    struct Cleanup{fs::path root;~Cleanup(){std::error_code e;fs::remove_all(root,e);}} cleanup{root};
    constexpr std::array<const char*,4> filenames={"Digital-Sport.speedo","Classic-Analog.speedo","Minimal.speedo","Vice-Neon.speedo"};
    for(std::size_t i=0;i<presets.size();++i){
        check(templates.use_template(presets[i]),"prepare file export");
        std::ofstream file(root/filenames[i],std::ios::binary);
        file<<templates.export_text();file.close();
        check(bool(file),"write exported template");
    }
    ThemeCatalog catalog;
    check(catalog.refresh(root)==CatalogStatus::ok&&catalog.entries().size()==4,"mod discovers all exports");
    for(std::size_t i=0;i<presets.size();++i){
        const auto* entry=catalog.find(filenames[i]);
        check(entry!=nullptr,"export discoverable by exact name");
        if(entry){
            check(templates.use_template(presets[i]),"restore source template");
            check(export_custom_theme(entry->theme)==templates.export_text(),"catalog preserves exported design");
        }
    }
    return failures?1:0;
}
