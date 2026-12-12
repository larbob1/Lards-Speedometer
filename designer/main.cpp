#include "lards_speedo/designer.hpp"
#include "lards_speedo/render.hpp"
#include <QApplication>
#include <QCloseEvent>
#include <QMessageBox>
#include <QStringList>
#include <QColorDialog>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include "lards_speedo/theme_filename.hpp"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSlider>
#include <QTemporaryDir>
#include <QTimer>
#include <QDebug>
#include <QPointer>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>
#include <functional>
#include <optional>
#ifdef Q_OS_WASM
#include <emscripten.h>
namespace {
std::array<unsigned char,8192> web_import_buffer{};
std::function<void(int,QByteArray)> web_import_callback;
#ifdef SPEEDO_WEB_TEST
std::function<void()> web_test_import_snapshot;
#endif
}
#ifdef SPEEDO_WEB_TEST
EM_JS(void, speedo_test_import_finished, (int result,int size), {
    window.__speedoTestImport = {sequence: (window.__speedoTestImport?.sequence || 0) + 1, result, size};
});
#endif
extern "C" {
EMSCRIPTEN_KEEPALIVE unsigned char* speedo_import_buffer(){return web_import_buffer.data();}
EMSCRIPTEN_KEEPALIVE void speedo_import_complete(int result,int size){
    auto done=std::move(web_import_callback);
    web_import_callback={};
    if(!done)return;
    if(result==1&&(size<0||size>int(web_import_buffer.size())))result=-1;
    done(result,result==1?QByteArray(reinterpret_cast<const char*>(web_import_buffer.data()),size):QByteArray{});
#ifdef SPEEDO_WEB_TEST
    if(web_test_import_snapshot)web_test_import_snapshot();
    speedo_test_import_finished(result,size);
#endif
}
}
EM_JS(void, speedo_pick_file, (), {
    const input = document.createElement('input');
    input.type = 'file';
    input.accept = '.speedo';
    input.style.display = 'none';
    input.id = 'speedo-import-picker';
    let finished = false;
    let reading = false;
    const done = (result, size = 0) => {
        if (finished) return;
        finished = true;
        try { Module['_speedo_import_complete'](result, size); }
        finally { input.remove(); }
    };
    // Some browsers emit both input and change for the same selection.
    // Process it once; a cancellation must not interrupt an active read.
    const selected = async () => {
        if (finished || reading) return;
        const file = input.files && input.files[0];
        if (!file) return;
        reading = true;
        if (file.size > 8192) { done(-1); return; }
        let bytes;
        try {
            bytes = new Uint8Array(await file.arrayBuffer());
            if (bytes.length <= 8192) HEAPU8.set(bytes, Module['_speedo_import_buffer']());
        } catch (_) { done(-2); return; }
        // Keep callback exceptions outside the file-read catch so failures
        // are not silently converted into an already-completed operation.
        if (bytes.length > 8192) { done(-1); return; }
        done(1, bytes.length);
    };
    input.addEventListener('input', selected);
    input.addEventListener('change', selected);
    input.addEventListener('cancel', () => {
        if (!finished && !reading) {
            if (input.files && input.files.length) selected();
            else done(0);
        }
    }, {once:true});
    document.body.appendChild(input);
    try { input.click(); } catch (_) { done(-2); }
});
// The browser must receive the download within the original user gesture.
EM_JS(int, speedo_download_file, (const char* data,int size,const char* name), {
    let url;
    let anchor;
    try {
        const bytes = HEAPU8.slice(data, data + size);
        const filename = UTF8ToString(name);
        url = URL.createObjectURL(new Blob([bytes], {type:"application/octet-stream"}));
        anchor = document.createElement("a");
        anchor.href = url;
        anchor.download = filename;
        anchor.style.display = "none";
        document.body.appendChild(anchor);
        anchor.click();
        return 1;
    } catch (_) {
        return 0;
    } finally {
        if (anchor) anchor.remove();
        if (url) setTimeout(() => URL.revokeObjectURL(url), 30000);
    }
});
EM_JS(void, speedo_browser_dirty, (int dirty), {
    window.__speedoUnsaved = !!dirty;
    if (!window.__speedoUnloadInstalled) {
        window.__speedoUnloadInstalled = true;
        window.addEventListener('beforeunload', e => {
            if (window.__speedoUnsaved) { e.preventDefault(); e.returnValue = ""; }
        });
    }
});
EM_JS(void, speedo_browser_ready, (), {
    document.documentElement.dataset.speedoReady = 'true';
});
#ifdef SPEEDO_WEB_TEST
namespace {
std::function<void(int,int)> web_test_command;
}
extern "C" EMSCRIPTEN_KEEPALIVE void speedo_test_command(int action,int value){
    if(web_test_command)web_test_command(action,value);
}
EM_JS(void, speedo_test_install, (), {
    // Ordinary widget-signal commands do not require a browser user gesture.
    // Keep file selection and download on dedicated trusted click targets.
    window.__speedoTestAck = 0;
    window.__speedoTestImport = {sequence: 0, result: 0, size: 0};
    window.__speedoTestInvoke = (action, value) => {
        if (action === 0 || action === 1) throw new Error("Use a real file gesture");
        Module['_speedo_test_command'](action, value);
        ++window.__speedoTestAck;
    };
    for (const action of [0, 1]) {
        const button = document.createElement("button");
        button.id = action === 0 ? "speedo-test-import" : "speedo-test-export";
        button.textContent = action === 0 ? "CI import" : "CI export";
        button.style.cssText = "position:fixed;bottom:0;z-index:2147483647;right:" + (action === 0 ? "100px" : "0");
        button.addEventListener("click", event => {
            event.stopPropagation();
            Module['_speedo_test_command'](action, 0);
            ++window.__speedoTestAck;
        });
        document.body.appendChild(button);
    }
});
EM_JS(void, speedo_test_snapshot, (const char* theme,const char* status,int layers,int mph,int unit,int dirty), {
    window.__speedoTestSnapshot = {theme:UTF8ToString(theme),status:UTF8ToString(status),layers,mph,unit,dirty};
});
#endif
#endif

using namespace lards_speedo;
namespace {
constexpr const char* names[]={"Speed","Units","Text","Rectangle","Speed bar","Line","Arc","Speed arc","Needle"};
QColor color_of(std::uint32_t c){return QColor((c>>24)&255,(c>>16)&255,(c>>8)&255,c&255);}
std::uint32_t packed(const QColor& c){
    return (std::uint32_t(c.red())<<24)|(std::uint32_t(c.green())<<16)|
        (std::uint32_t(c.blue())<<8)|std::uint32_t(c.alpha());
}
Layer starter(LayerKind k){
    Layer l{k,100,60,24,0,0,0,0xffffffffu,{}};
    switch(k){
    case LayerKind::text: std::copy_n("LABEL",5,l.text.begin());break;
    case LayerKind::rectangle: case LayerKind::bar: l.x=20;l.y=100;l.a=160;l.b=8;break;
    case LayerKind::line:l.a=140;l.b=90;l.c=2;break;
    case LayerKind::arc:case LayerKind::sweep:case LayerKind::needle:l.a=40;l.b=135;l.c=270;l.d=3;break;
    default:break;
    }
    return l;
}
class PainterSink {
public:
    explicit PainterSink(QPainter& p):p_(p){}
    void line(float x,float y,float x2,float y2,float w,std::uint32_t c){
        QPen pen(color_of(c));pen.setWidthF(w);p_.setPen(pen);
        p_.drawLine(QPointF(x,y),QPointF(x2,y2));
    }
    void rectangle(float x,float y,float w,float h,std::uint32_t c){
        p_.fillRect(QRectF(x,y,w,h),color_of(c));
    }
    void arc(float x,float y,float r,float start,float end,float w,std::uint32_t c){
        if(end<=start)return;
        constexpr double rad=3.14159265358979323846/180.0;
        const int n=std::clamp(static_cast<int>(std::ceil((end-start)/6.0f)),2,64);
        QPolygonF points;
        for(int i=0;i<=n;++i){
            const double a=(start+(end-start)*i/n)*rad;
            points.append(QPointF(x+r*std::cos(a),y+r*std::sin(a)));
        }
        QPen pen(color_of(c));pen.setWidthF(w);p_.setPen(pen);p_.drawPolyline(points);
    }
    void text(float x,float y,float size,std::uint32_t c,const char* value){
        QFont f=p_.font();f.setPixelSize(std::max(1,static_cast<int>(std::round(size))));
        p_.setFont(f);p_.setPen(color_of(c));const QString str=QString::fromLatin1(value);
        const QFontMetricsF m(f);
        p_.drawText(QPointF(x-m.horizontalAdvance(str)/2,y+(m.ascent()-m.descent())/2),str);
    }
private: QPainter& p_;
};

class Canvas final:public QWidget {
public:
    explicit Canvas(Designer& d):d_(d){setMinimumSize(320,220);}
    int selected=-1;
    int mph=87;
    Unit unit=Unit::mph;
    std::function<void(bool)> edit_done;
    std::function<bool()> begin_drag;
    void cancel_drag(){draft_.reset();update();}
protected:
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor("#20252e"));
        const auto v=view();
        const QRectF bounds(v.x,v.y,200*v.scale,120*v.scale);
        p.fillRect(bounds,QColor("#10141b"));
        p.setClipRect(bounds);
        auto theme=d_.theme();
        if(draft_&&selected>=0&&std::size_t(selected)<theme.count)theme.layers[std::size_t(selected)]=*draft_;
        Settings s;s.unit=unit;
        const auto display=make_display({mph*0.44704,true,true},s);
        const auto layout=make_custom_layout(display,theme);
        PainterSink sink(p);lards_speedo::render(layout,v,sink);
        if(selected>=0&&std::size_t(selected)<theme.count){
            const auto& l=theme.layers[std::size_t(selected)];
            QPen pen(QColor("#39d9ff"));pen.setWidth(1);p.setPen(pen);p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(v.x+l.x*v.scale,v.y+l.y*v.scale),5,5);
        }
        p.setClipping(false);p.setPen(QColor("#657180"));p.drawRect(bounds);
    }
    void mousePressEvent(QMouseEvent* event) override{
        if(event->button()!=Qt::LeftButton||selected<0||std::size_t(selected)>=d_.theme().count)return;
        if(begin_drag&&!begin_drag())return;
        const auto& l=d_.theme().layers[std::size_t(selected)];
        const auto v=view();const auto pt=event->position();
        const double dx=pt.x()-(v.x+l.x*v.scale),dy=pt.y()-(v.y+l.y*v.scale);
        if(dx*dx+dy*dy>144)return;
        origin_=pt;original_=l;draft_=l;drag_scale_=v.scale;
    }
    void mouseMoveEvent(QMouseEvent* event) override{
        if(!draft_)return;
        const auto delta=event->position()-origin_;
        Layer next=original_;
        const int dx=static_cast<int>(std::round(delta.x()/drag_scale_));
        const int dy=static_cast<int>(std::round(delta.y()/drag_scale_));
        next.x+=dx;next.y+=dy;
        if(next.kind==LayerKind::line){next.a+=dx;next.b+=dy;}
        if(theme_detail::layer_valid(next)){draft_=next;update();}
    }
    void mouseReleaseEvent(QMouseEvent* event) override{
        if(event->button()!=Qt::LeftButton||!draft_)return;
        const Layer next=*draft_;draft_.reset();
        const bool moved=next.x!=original_.x||next.y!=original_.y;
        bool ok=true;
        if(moved)ok=selected>=0&&d_.edit(std::size_t(selected),next);
        if(edit_done)edit_done(ok);
        update();
    }
private:
    Viewport view() const {
        const float scale=std::clamp(std::min((width()-24)/200.0f,(height()-24)/120.0f),0.1f,10.0f);
        return {(width()-200*scale)/2,(height()-120*scale)/2,scale,1};
    }
    Designer& d_;std::optional<Layer> draft_;Layer original_{};QPointF origin_;float drag_scale_=1;
};
class Window final:public QWidget {
public:
    Window():canvas_(new Canvas(designer_)){
        setWindowTitle("Lard's Speedo Designer");
        resize(1060,580);
        auto* root=new QVBoxLayout(this);
        auto* toolbar=new QHBoxLayout;root->addLayout(toolbar);
        auto* open=button("Import",toolbar);auto* save=button("Export",toolbar);
        undo_=button("Undo",toolbar);redo_=button("Redo",toolbar);
        auto* reset=button("New",toolbar);
        auto* presets=new QComboBox;
        presets->addItems({"Digital Sport","Classic Analog","Minimal","Vice Neon"});
        toolbar->addWidget(presets);
        auto* use_preset=button("Use template",toolbar);
        toolbar->addStretch();
        auto* body=new QHBoxLayout;root->addLayout(body,1);
        auto* left=new QVBoxLayout;body->addLayout(left,1);
        left->addWidget(new QLabel("Layers (back to front)"));
        layers_=new QListWidget;left->addWidget(layers_,1);
        kinds_=new QComboBox;for(auto name:names)kinds_->addItem(name);left->addWidget(kinds_);
        auto* add=new QPushButton("Add layer");left->addWidget(add);
        auto* order=new QHBoxLayout;left->addLayout(order);
        auto* up=button("Up",order);auto* down=button("Down",order);auto* remove=button("Delete",order);
        auto* middle=new QVBoxLayout;body->addLayout(middle,3);middle->addWidget(canvas_,1);
        middle->addWidget(new QLabel("Drag the selected layer's cyan anchor to move it."));
        auto* preview=new QHBoxLayout;middle->addLayout(preview);
        preview->addWidget(new QLabel("Simulated MPH"));
        auto* slider=new QSlider(Qt::Horizontal);slider->setRange(0,1000);slider->setValue(87);preview->addWidget(slider,1);
        auto* reading=new QLabel("87");preview->addWidget(reading);
        auto* units=new QComboBox;units->addItems({"MPH","km/h"});preview->addWidget(units);
        auto* right=new QVBoxLayout;body->addLayout(right,2);
        right->addWidget(new QLabel("Selected layer properties"));
        auto* form=new QFormLayout;right->addLayout(form);
        const char* field_names[]={"X","Y","A","B","C","D"};
        for(int i=0;i<6;++i){fields_[i]=new QSpinBox;fields_[i]->setRange(-1000,1000);
            field_labels_[i]=new QLabel(field_names[i]);form->addRow(field_labels_[i],fields_[i]);}
        text_=new QLineEdit;text_->setMaxLength(15);form->addRow("Text",text_);
        color_=new QLineEdit;color_->setMaxLength(8);form->addRow("RGBA hex",color_);
        auto* picker=new QPushButton("Choose color");right->addWidget(picker);
        auto* apply=new QPushButton("Apply properties");right->addWidget(apply);
        range_=new QSpinBox;range_->setRange(10,1000);form->addRow("Gauge range MPH",range_);
        auto* set_range=new QPushButton("Apply gauge range");right->addWidget(set_range);
        right->addStretch();
#ifdef Q_OS_WASM
        auto* download_row=new QHBoxLayout;root->addLayout(download_row);
        download_row->addWidget(new QLabel("Download filename"));
        download_name_=new QLineEdit("My-Speedometer.speedo");
        download_name_->setMaxLength(71);download_row->addWidget(download_name_,1);
#endif
        status_=new QLabel;status_->setWordWrap(true);root->addWidget(status_);
        connect(layers_,&QListWidget::currentRowChanged,this,[this](int i){
            const int previous=canvas_->selected;
            if(!apply_pending()){
                const QSignalBlocker block(layers_);layers_->setCurrentRow(previous);return;
            }
            canvas_->cancel_drag();canvas_->selected=i;inspect();canvas_->update();});
        connect(add,&QPushButton::clicked,this,[this]{
            if(!apply_pending())return;
            const bool ok=designer_.add(starter(static_cast<LayerKind>(kinds_->currentIndex())));
            finish(ok,ok?int(designer_.theme().count)-1:layers_->currentRow());
        });
        connect(remove,&QPushButton::clicked,this,[this]{
            if(!apply_pending())return;
            const int i=layers_->currentRow();
            finish(i>=0&&designer_.remove(std::size_t(i)),i);
        });
        connect(up,&QPushButton::clicked,this,[this]{move(-1);});
        connect(down,&QPushButton::clicked,this,[this]{move(1);});
        connect(undo_,&QPushButton::clicked,this,[this]{finish(designer_.undo(),layers_->currentRow());});
        connect(redo_,&QPushButton::clicked,this,[this]{finish(designer_.redo(),layers_->currentRow());});
        connect(reset,&QPushButton::clicked,this,[this]{
            replace_when_confirmed([this]{
                Designer fresh;
                finish(designer_.replace_theme(fresh.theme()),0);
            });
        });
        connect(slider,&QSlider::valueChanged,this,[this,reading](int n){canvas_->mph=n;reading->setText(QString::number(n));canvas_->update();});
        connect(units,&QComboBox::currentIndexChanged,this,[this](int n){canvas_->unit=n?Unit::kmh:Unit::mph;canvas_->update();});
        connect(picker,&QPushButton::clicked,this,[this]{bool ok=false;auto c=color_->text().toUInt(&ok,16);
#ifdef Q_OS_WASM
            auto* dialog=new QColorDialog(ok?color_of(c):QColor(Qt::white),this);
            dialog->setWindowTitle("Layer color");
            dialog->setOption(QColorDialog::ShowAlphaChannel);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            connect(dialog,&QColorDialog::colorSelected,this,[this](const QColor& selected){
                if(selected.isValid())color_->setText(QString("%1").arg(packed(selected),8,16,QChar('0')));
            });
            dialog->QDialog::open();
#else
            const auto selected=QColorDialog::getColor(ok?color_of(c):QColor(Qt::white),this,"Layer color",QColorDialog::ShowAlphaChannel);
            if(selected.isValid())color_->setText(QString("%1").arg(packed(selected),8,16,QChar('0')));
#endif
        });
        connect(apply,&QPushButton::clicked,this,[this]{apply_properties();});
        connect(set_range,&QPushButton::clicked,this,[this]{if(apply_pending())finish(true,layers_->currentRow());});
        connect(use_preset,&QPushButton::clicked,this,[this,presets]{
            constexpr std::array<Theme,4> choices={Theme::digital_sport,Theme::classic_analog,Theme::minimal,Theme::vice_neon};
            const auto i=presets->currentIndex();
            if(i>=0&&std::size_t(i)<choices.size()){
                const auto choice=choices[std::size_t(i)];
                replace_when_confirmed([this,choice]{finish(designer_.use_template(choice),0);});
            }
        });
        connect(open,&QPushButton::clicked,this,[this]{import_file();});
        connect(save,&QPushButton::clicked,this,[this]{export_file();});
        canvas_->begin_drag=[this]{return apply_pending();};
        canvas_->edit_done=[this](bool ok){finish(ok,layers_->currentRow());};
        refresh(0);
        saved_text_=designer_.export_text();
#ifdef Q_OS_WASM
        auto* dirty_timer=new QTimer(this);
        connect(dirty_timer,&QTimer::timeout,this,[this]{speedo_browser_dirty(dirty()?1:0);});
        dirty_timer->start(100);
#ifdef SPEEDO_WEB_TEST
        const auto publish_test_state=[this]{
            const auto theme=designer_.export_text();
            const auto status=status_->text().toUtf8();
            speedo_test_snapshot(theme.c_str(),status.constData(),int(designer_.theme().count),canvas_->mph,int(canvas_->unit),dirty()?1:0);
        };
        web_test_import_snapshot=publish_test_state;
        web_test_command=[this,open,save,publish_test_state](int action,int value){
            const auto press=[this](const QString& label){
                for(auto* button:findChildren<QPushButton*>())
                    if(button->text()==label&&button->isEnabled()){button->click();return;}
            };
            switch(action){
            case 0: open->click();break;
            case 1: save->click();break;
            case 2: kinds_->setCurrentIndex(value);press("Add layer");break;
            case 3: press("Undo");break;
            case 4: press("Redo");break;
            case 5: press("Up");break;
            case 6: press("Down");break;
            case 7: for(auto* combo:findChildren<QComboBox*>())if(combo->count()==4){combo->setCurrentIndex(value);press("Use template");break;}break;
            case 8: for(auto* slider:findChildren<QSlider*>())slider->setValue(value);break;
            case 9: for(auto* combo:findChildren<QComboBox*>())if(combo->count()==2&&combo->itemText(0)=="MPH")combo->setCurrentIndex(value);break;
            case 10: if(auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))box->button(value?QMessageBox::Discard:QMessageBox::Cancel)->click();break;
            case 11: fields_[0]->setValue(value);press("Apply properties");break;
            case 12: download_name_->setText(value?"Bad Name.speedo":"My-Speedometer.speedo");break;
            case 13: press("New");break;
            // A rejected filename needs no trusted browser gesture.
            // Exercise the exact export path, not a separate validator.
            case 14: download_name_->setText("Bad Name.speedo");export_file();break;
            }
            publish_test_state();
        };
        speedo_test_install();
        auto* test_timer=new QTimer(this);
        connect(test_timer,&QTimer::timeout,this,publish_test_state);
        test_timer->start(50);
#endif
#endif
    }
    // Exercise the same widget signals and file operations as the editor.
    // Only the interactive file-picker dialogs are bypassed in CI.
    bool smoke_test(){
        const auto press=[this](const QString& name){
            for(auto* b:findChildren<QPushButton*>()){
                if(b->text()==name&&b->isEnabled()){b->click();return true;}
            }
            return false;
        };
        const auto verify=[](bool ok,const char* label){
            if(!ok)qWarning("Designer smoke failed: %s",label);
            return ok;
        };
        const auto discard_next=[this]{
            if(designer_.export_text()!=saved_text_||field_values()!=inspected_values_)
                QTimer::singleShot(0,[]{
                    if(auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                        box->button(QMessageBox::Discard)->click();
                });
        };
        if(!verify(layers_->count()==2,"initial layers"))return false;
        kinds_->setCurrentIndex(static_cast<int>(LayerKind::rectangle));
        if(!verify(press("Add layer")&&layers_->count()==3&&layers_->currentRow()==2,"add rectangle"))return false;
        if(!verify(press("Up")&&layers_->currentRow()==1&&designer_.theme().layers[1].kind==LayerKind::rectangle,"reorder"))return false;
        color_->setText("39d9ffff");fields_[0]->setValue(15);
        if(!verify(press("Apply properties")&&designer_.theme().layers[1].color==0x39d9ffffu&&designer_.theme().layers[1].x==15,"apply properties"))return false;
        const auto valid=designer_.export_text();
        fields_[0]->setValue(199);
        if(!verify(press("Apply properties")&&designer_.export_text()==valid,"reject invalid geometry"))return false;
        if(!verify(press("Undo")&&designer_.theme().layers[1].x==20,"undo edit"))return false;
        if(!verify(press("Redo")&&designer_.export_text()==valid,"redo edit"))return false;
        range_->setValue(250);
        if(!verify(press("Apply gauge range")&&designer_.theme().max_mph==250,"gauge range"))return false;
        QTemporaryDir folder;
        if(!verify(folder.isValid(),"temporary export folder"))return false;
        const auto filename=folder.filePath("Smoke-Test.speedo");
        const auto saved=designer_.export_text();
        if(!verify(export_path(filename),"export file"))return false;
        if(!verify(!export_path(folder.filePath("Invalid Name.speedo"))&&!QFileInfo::exists(folder.filePath("Invalid Name.speedo")),"reject incompatible filename"))return false;
        if(!verify(press("New")&&layers_->count()==2,"new design"))return false;
        discard_next();
        if(!verify(import_path(filename)&&designer_.export_text()==saved&&layers_->count()==3,"reimport exported design"))return false;
        QFile invalid(folder.filePath("Bad.speedo"));
        if(!verify(invalid.open(QIODevice::WriteOnly),"create invalid fixture"))return false;
        invalid.write("version 2\n");invalid.close();
        if(!verify(!import_path(invalid.fileName())&&designer_.export_text()==saved,"reject invalid import"))return false;
        for(auto* combo:findChildren<QComboBox*>()){
            if(combo->count()==4&&combo->itemText(0)=="Digital Sport"){
                constexpr std::array<int,4> counts={4,15,2,5};
                for(int i=0;i<4;++i){
                    discard_next();
                    combo->setCurrentIndex(i);
                    if(!verify(press("Use template")&&layers_->count()==counts[std::size_t(i)],"choose template"))return false;
                }
            }
            if(combo->count()==2&&combo->itemText(0)=="MPH")combo->setCurrentIndex(1);
        }
        for(auto* slider:findChildren<QSlider*>())slider->setValue(120);
        if(!verify(canvas_->mph==120&&canvas_->unit==Unit::kmh,"preview controls"))return false;
        QApplication::processEvents();
        QPixmap preview(size());render(&preview);
        return verify(!preview.isNull(),"render edited preview");
    }
protected:
    void closeEvent(QCloseEvent* event) override{
#ifdef Q_OS_WASM
        if(!dirty())event->accept();
        else{event->ignore();status_->setText("Export your changes before closing. Browser tab closure is not intercepted.");}
#else
        if(confirm_replace())event->accept();else event->ignore();
#endif
    }
private:
    QStringList field_values() const{
        QStringList values;
        for(auto* field:fields_)values.append(field->text());
        values.append(text_->text());values.append(color_->text());values.append(range_->text());
        return values;
    }
    bool dirty() const{
        return designer_.export_text()!=saved_text_||field_values()!=inspected_values_;
    }
    void replace_when_confirmed(std::function<void()> continuation){
#ifdef Q_OS_WASM
        if(!dirty()){continuation();return;}
        auto* box=new QMessageBox(QMessageBox::Warning,"Unsaved design",
            "Discard current changes? Choose Cancel to keep editing or export first.",
            QMessageBox::Discard|QMessageBox::Cancel,this);
        box->setDefaultButton(QMessageBox::Cancel);
        box->setAttribute(Qt::WA_DeleteOnClose);
        connect(box,&QMessageBox::finished,this,[box,continuation=std::move(continuation)](int){
            if(box->standardButton(box->clickedButton())==QMessageBox::Discard)continuation();
        });
        box->QDialog::open();
#else
        if(confirm_replace())continuation();
#endif
    }
    bool confirm_replace(){
        if(!dirty())return true;
#ifdef Q_OS_WASM
        return false; // Browser callers must use the asynchronous continuation.
#else
        const auto choice=QMessageBox::warning(this,"Unsaved design",
            "Export your changes before continuing?",
            QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel,QMessageBox::Cancel);
        if(choice==QMessageBox::Save)return export_file();
        return choice==QMessageBox::Discard;
#endif
    }
    bool apply_pending(){
        if(field_values()==inspected_values_)return true;
        return apply_properties();
    }
    static QPushButton* button(const char* text,QHBoxLayout* row){auto* b=new QPushButton(text);row->addWidget(b);return b;}
    void refresh(int selected){
        canvas_->cancel_drag();
        const QSignalBlocker block(layers_);layers_->clear();
        for(std::size_t i=0;i<designer_.theme().count;++i)
            layers_->addItem(QString::number(i+1)+"  "+names[static_cast<unsigned>(designer_.theme().layers[i].kind)]);
        selected=std::clamp(selected,0,int(designer_.theme().count)-1);
        layers_->setCurrentRow(selected);canvas_->selected=selected;
        range_->setValue(int(designer_.theme().max_mph));inspect();
        undo_->setEnabled(designer_.can_undo());redo_->setEnabled(designer_.can_redo());canvas_->update();
    }
    void finish(bool ok,int row){refresh(row);status_->setText(ok?"Design updated":"Edit rejected; previous design retained");}
    void move(int delta){
        if(!apply_pending())return;
        const int from=layers_->currentRow(),to=from+delta;
        const bool ok=from>=0&&to>=0&&designer_.reorder(std::size_t(from),std::size_t(to));
        finish(ok,ok?to:from);
    }
    void inspect(){
        const int i=canvas_->selected;if(i<0||std::size_t(i)>=designer_.theme().count)return;
        const auto& l=designer_.theme().layers[std::size_t(i)];
        const int values[]={l.x,l.y,l.a,l.b,l.c,l.d};
        const char* labels[]={"X","Y","Font size","B","C","D"};int used=3;
        if(l.kind==LayerKind::rectangle||l.kind==LayerKind::bar){labels[2]="Width";labels[3]="Height";used=4;}
        else if(l.kind==LayerKind::line){labels[2]="End X";labels[3]="End Y";labels[4]="Thickness";used=5;}
        else if(l.kind==LayerKind::arc||l.kind==LayerKind::sweep||l.kind==LayerKind::needle){
            labels[2]="Radius";labels[3]="Start angle";labels[4]="Sweep angle";labels[5]="Thickness";used=6;}
        for(int j=0;j<6;++j){fields_[j]->setValue(values[j]);fields_[j]->setEnabled(j<used);field_labels_[j]->setText(labels[j]);}
        text_->setText(QString::fromLatin1(l.text.data()));text_->setEnabled(l.kind==LayerKind::text);
        color_->setText(QString("%1").arg(l.color,8,16,QChar('0')));
        inspected_values_=field_values();
    }
    bool apply_properties(){
        const int i=canvas_->selected;if(i<0)return false;
        // Interpret typed spin-box values before reading value().
        for(auto* field:fields_)field->interpretText();
        range_->interpretText();
        auto candidate=designer_.theme();
        Layer& l=candidate.layers[std::size_t(i)];
        bool ok=false;const auto rgba=color_->text().toUInt(&ok,16);
        if(!ok||color_->text().size()!=8){status_->setText("Use eight hexadecimal RGBA digits");return false;}
        l.color=rgba;
        int* fields[]={&l.x,&l.y,&l.a,&l.b,&l.c,&l.d};
        for(int j=0;j<6;++j)*fields[j]=fields_[j]->value();
        if(l.kind==LayerKind::text){
            const auto str=text_->text().toLatin1();
            l.text.fill(0);std::copy_n(str.constData(),std::min<int>(15,str.size()),l.text.begin());
            if(QString::fromLatin1(str)!=text_->text()||!theme_detail::label_valid(l)||
                text_->text().trimmed()!=text_->text()){
                status_->setText("Text requires 1-15 printable ASCII characters without outer whitespace");return false;
            }
        }
        const auto error=theme_detail::layer_error(l);
        if(!error.empty()){status_->setText(QString::fromUtf8(error.data(),int(error.size())));return false;}
        candidate.max_mph=unsigned(range_->value());
        if(!designer_.replace_theme(candidate))return false;
        inspected_values_=field_values();
        undo_->setEnabled(designer_.can_undo());redo_->setEnabled(designer_.can_redo());
        canvas_->update();status_->setText("Design updated");return true;
    }
    void import_file(){
#ifdef Q_OS_WASM
        const QPointer<Window> guard(this);
        if(web_import_callback){status_->setText("Finish or cancel the current file picker first");return;}
        web_import_callback=[guard](int result,QByteArray bytes){
            if(!guard||result==0)return;
            if(result==-1||bytes.size()>8192){guard->status_->setText("Theme exceeds 8 KiB");return;}
            if(result!=1){guard->status_->setText("Unable to read selected theme");return;}
            CustomTheme candidate;std::size_t line=0;
            if(!parse_custom_theme(std::string_view(bytes.constData(),std::size_t(bytes.size())),candidate,&line)){
                guard->status_->setText(QString("Invalid theme at line %1").arg(qulonglong(line)));return;
            }
            guard->replace_when_confirmed([guard,candidate]{
                if(!guard)return;
                const bool ok=guard->designer_.replace_theme(candidate);
                guard->finish(ok,0);
                if(ok)guard->saved_text_=guard->designer_.export_text();
            });
        };
        speedo_pick_file();
#else
        const auto path=QFileDialog::getOpenFileName(this,"Import speedometer",{},"Speedometer (*.speedo)");
        if(!path.isEmpty())import_path(path);
#endif
    }
    bool import_path(const QString& path){
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly)){status_->setText("Cannot open theme");return false;}
        const auto bytes=file.read(8193);
        if(file.error()!=QFileDevice::NoError||bytes.size()>8192||!file.atEnd()){status_->setText("Unreadable or oversized theme");return false;}
        CustomTheme candidate;std::size_t line=0;
        if(!parse_custom_theme(std::string_view(bytes.constData(),std::size_t(bytes.size())),candidate,&line)){
            status_->setText(QString("Invalid theme at line %1. Require version 1, known records and valid geometry.").arg(qulonglong(line)));
            return false;
        }
        if(!confirm_replace())return false;
        const bool ok=designer_.replace_theme(candidate);
        finish(ok,0);
        if(ok)saved_text_=designer_.export_text();
        return ok;
    }
    bool export_file(){
        if(!apply_pending())return false;
#ifdef Q_OS_WASM
        const auto name=download_name_->text().toUtf8();
        if(!valid_theme_filename(std::string_view(name.constData(),std::size_t(name.size())))){
            status_->setText("Use 1-64 letters, digits, hyphens or underscores followed by .speedo; avoid reserved names");return false;
        }
        const auto bytes=designer_.export_text();
        if(bytes.empty()){status_->setText("Export failed");return false;}
        if(!speedo_download_file(bytes.data(),int(bytes.size()),name.constData())){
            status_->setText("Browser download could not be started");return false;
        }
        // The browser does not expose download completion; do not claim a saved file.
        status_->setText("Download requested. Verify the file in your browser downloads before discarding edits.");
        return true;
#else
        QFileDialog dialog(this,"Export speedometer");
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setFileMode(QFileDialog::AnyFile);
        dialog.setNameFilter("Speedometer (*.speedo)");
        dialog.setDefaultSuffix("speedo");
        dialog.selectFile("My-Speedometer.speedo");
        if(dialog.exec()!=QDialog::Accepted)return false;
        const auto paths=dialog.selectedFiles();
        return paths.size()==1&&!paths.front().isEmpty()&&export_path(paths.front());
#endif
    }
    bool export_path(const QString& path){
        if(!apply_pending())return false;
        // Never report a successful export for a filename the mod ignores.
        // Reject rather than silently rename: the dialog's overwrite prompt
        // applies to the original path.
        if(!path.endsWith(".speedo",Qt::CaseSensitive)){
            status_->setText("Use the lowercase .speedo extension");return false;
        }
        const auto filename=QFileInfo(path).fileName().toUtf8();
        if(!valid_theme_filename(std::string_view(filename.constData(),std::size_t(filename.size())))){
            status_->setText("Use 1-64 letters, digits, hyphens or underscores before .speedo; avoid reserved names");return false;
        }
        const QFileInfo destination(path);
        for(const auto& existing:destination.dir().entryList(QDir::Files|QDir::Hidden|QDir::System)){
            if(existing!=destination.fileName()&&existing.compare(destination.fileName(),Qt::CaseInsensitive)==0){
                status_->setText("Rename the theme to avoid a filename case conflict with "+existing);return false;
            }
        }
        const auto bytes=designer_.export_text();
        QSaveFile file(path);file.setDirectWriteFallback(false);
        if(bytes.empty()||!file.open(QIODevice::WriteOnly)||
            file.write(bytes.data(),qint64(bytes.size()))!=qint64(bytes.size())||!file.commit()){
            status_->setText("Export failed");return false;
        }
        saved_text_=bytes;
        status_->setText("Theme exported");return true;
    }
#ifdef Q_OS_WASM
    QLineEdit* download_name_{};
#endif
    std::string saved_text_;QStringList inspected_values_;
    Designer designer_;Canvas* canvas_;
    QListWidget* layers_{};QComboBox* kinds_{};QPushButton *undo_{},*redo_{};
    QSpinBox* fields_[6]{};QLabel* field_labels_[6]{};QSpinBox* range_{};
    QLineEdit *text_{},*color_{};QLabel* status_{};
};
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    Window window;
    window.show();
#ifdef Q_OS_WASM
    QTimer::singleShot(0,[]{speedo_browser_ready();});
#endif
#ifndef Q_OS_WASM
    if(app.arguments().contains("--smoke-test")){
        app.processEvents();
        return window.smoke_test()?0:1;
    }
#endif
    return app.exec();
}
