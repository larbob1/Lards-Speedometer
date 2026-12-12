#define main designer_application_main
#include "../designer/main.cpp"
#undef main
#include <QTest>
#include <QTimer>
#include <QImage>
#include <iostream>

namespace {
QPushButton* button(Window& window,const QString& text){
    for(auto* value:window.findChildren<QPushButton*>())if(value->text()==text)return value;
    std::abort();
}
void answer(QMessageBox::StandardButton value){
    QTimer::singleShot(0,[value]{
        auto* dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if(!dialog)std::abort();
        dialog->button(value)->click();
    });
}
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    app.setAttribute(Qt::AA_DontUseNativeDialogs);
    int failures=0;
    const auto check=[&](bool ok,const char* label){
        if(!ok){std::cerr<<label<<'\n';++failures;}
    };
    Window window;window.show();app.processEvents();
    auto* layers=window.findChild<QListWidget*>();
    auto fields=window.findChildren<QSpinBox*>();
    auto* x=fields.at(0);
    QTemporaryDir folder;
    check(folder.isValid(),"temporary folder");
    const auto path=folder.filePath("Probe.speedo");
    const auto choose_export=[&](const QString& name){
        QTimer::singleShot(0,[name]{
            auto* dialog=qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            if(!dialog)std::abort();
            // The application validates the filename itself. Avoid an OS-dependent
            // overwrite confirmation in this synthetic dialog-driving helper.
            dialog->setOption(QFileDialog::DontConfirmOverwrite,true);
            dialog->selectFile(name);
            if(auto* edit=dialog->findChild<QLineEdit*>("fileNameEdit"))edit->setText(name);
            QMetaObject::invokeMethod(dialog,"accept");
        });
        button(window,"Export")->click();
    };
    x->setValue(73);fields.last()->setValue(240);
    layers->setCurrentRow(1);layers->setCurrentRow(0);
    check(x->value()==73&&fields.last()->value()==240,"selection applies pending properties and range");
    x->setValue(74);
    choose_export(path);
    QFile file(path);check(file.open(QIODevice::ReadOnly),"export exists");
    const auto data=file.readAll();file.close();
    check(data.contains("speed 74 55")&&data.contains("max_mph 240"),"pending edits exported");
    layers->setCurrentRow(1);layers->setCurrentRow(0);
    check(x->value()==74,"pending position retained on selection");
    check(window.close(),"successful export marks document saved");
    window.show();
    x->setValue(81);
    answer(QMessageBox::Cancel);
    check(!window.close()&&window.isVisible()&&x->value()==81,"cancel close retains pending edit");
    answer(QMessageBox::Cancel);button(window,"New")->click();
    check(x->value()==81,"cancel New retains pending edit");
    answer(QMessageBox::Discard);button(window,"New")->click();
    check(x->value()==100,"discard New resets design");
    button(window,"Undo")->click();
    check(x->value()==74,"New can be undone");
    // Invalid geometry blocks export and selection without losing typed fields.
    auto* kinds=window.findChildren<QComboBox*>().at(1);
    // Locate by layer-kind item count rather than widget construction order.
    for(auto* combo:window.findChildren<QComboBox*>())if(combo->count()==9)kinds=combo;
    kinds->setCurrentIndex(int(LayerKind::rectangle));button(window,"Add layer")->click();
    x->setValue(199);
    button(window,"Export")->click();
    check(layers->currentRow()==2&&x->value()==199,"invalid export preserves inspector");
    layers->setCurrentRow(0);
    check(layers->currentRow()==2&&x->value()==199,"invalid selection preserves inspector");
    bool explained=false;
    for(auto* label:window.findChildren<QLabel*>())explained|=label->text().contains("fit inside");
    check(explained,"geometry error explains bounds");
    x->setValue(20);button(window,"Apply properties")->click();
    // A canceled save from the unsaved-work prompt keeps the window open.
    QTimer modal;
    QObject::connect(&modal,&QTimer::timeout,[&]{
        if(auto* box=qobject_cast<QMessageBox*>(app.activeModalWidget()))box->button(QMessageBox::Save)->click();
        else if(auto* dialog=qobject_cast<QFileDialog*>(app.activeModalWidget()))dialog->reject();
    });
    modal.start(5);
    check(!window.close()&&window.isVisible(),"canceled save blocks close");
    modal.stop();
    // Case collision must leave the existing file intact on case-sensitive systems.
    QFile lower(folder.filePath("CaseCheck.speedo"));
    check(lower.open(QIODevice::WriteOnly),"create case conflict fixture");
    lower.write("sentinel");lower.close();
    choose_export(folder.filePath("CASECHECK.speedo"));
    bool conflict=false;
    for(auto* label:window.findChildren<QLabel*>())conflict|=label->text().contains("case conflict");
    check(conflict,"case collision explained");
    check(lower.open(QIODevice::ReadOnly),"case conflict original exists");
    check(lower.readAll()=="sentinel","case conflict leaves original intact");lower.close();
    x->setValue(22);
    const auto close_path=folder.filePath("Close.speedo");
    QObject::disconnect(&modal,nullptr,nullptr,nullptr);
    QObject::connect(&modal,&QTimer::timeout,[&]{
        if(auto* box=qobject_cast<QMessageBox*>(app.activeModalWidget()))box->button(QMessageBox::Save)->click();
        else if(auto* dialog=qobject_cast<QFileDialog*>(app.activeModalWidget())){
            dialog->findChild<QLineEdit*>("fileNameEdit")->setText(close_path);
            QMetaObject::invokeMethod(dialog,"accept");
        }
    });
    modal.start(5);
    const bool closed=window.close();
    check(closed,"save from close prompt closes window");
    check(QFileInfo::exists(close_path),"close prompt writes selected export");
    modal.stop();
    Designer model;Canvas canvas(model);
    for(auto size:{QSize(2024,1224),QSize(2044,1244)}){
        canvas.resize(size);QImage image(size,QImage::Format_RGB32);canvas.render(&image);
        bool bright=false;
        for(int y=0;y<image.height()&&!bright;++y)
            for(int xx=0;xx<image.width()&&!bright;++xx)bright=qRed(image.pixel(xx,y))>200;
        check(bright,"large canvas retains gauge");
    }
    CustomTheme parsed;std::size_t error_line=0;
    check(!parse_custom_theme("version 1\nspeed invalid\n",parsed,&error_line)&&error_line==2,
        "parser reports offending line");
    check(!parse_custom_theme("version 2\n",parsed,&error_line)&&error_line==1,
        "parser reports unsupported version line");
    return failures?1:0;
}
