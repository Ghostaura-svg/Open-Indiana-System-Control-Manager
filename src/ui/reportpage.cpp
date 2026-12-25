#include "window.h"
#include <QtWidgets>
#include <QtConcurrent/QtConcurrentRun>
void Window::reportsPage(){
    auto layout=page("Reports",QStyle::SP_DialogSaveButton);
    auto bar=new QHBoxLayout;
    layout->addLayout(bar);
    auto category=new QComboBox;
    category->addItems(Monitor::categories());
    auto generate=new QPushButton("Generate");
    auto format=new QComboBox;
    format->addItems({"PDF","CSV","TXT"});
    auto save=new QPushButton("Save as…");
    save->setEnabled(false);
    bar->addWidget(category,1);
    bar->addWidget(generate);
    bar->addWidget(format);
    bar->addWidget(save);
    auto info=new QLabel("Generate a snapshot to preview it. Review potentially sensitive details before sharing.");
    info->setWordWrap(true);
    info->setTextFormat(Qt::PlainText);
    layout->addWidget(info);
    auto preview=new QPlainTextEdit;
    preview->setMinimumHeight(365);
    preview->setReadOnly(true);
    layout->addWidget(preview);
    int reportIndex=nav->count()-1;
    previewModel=[=](const Monitor::Report &snapshot){
        if(!category->isEnabled()){
            QMessageBox::information(this,"Reports","Wait for the current report to finish, then try again.");
            return;
        }
        report=snapshot;
        category->setCurrentIndex(-1);
        preview->setPlainText(report.plain());
        info->setText(report.title+" · full run ready to save. Select a category to generate a system report.");
        save->setEnabled(true);
        generate->setEnabled(false);
        nav->setCurrentRow(reportIndex);
    };
    connect(category,&QComboBox::currentTextChanged,this,[=]{
        preview->clear();
        generate->setEnabled(category->currentIndex()>=0);
        save->setEnabled(false);
        info->setText("Generate a new snapshot");
    });
    connect(generate,&QPushButton::clicked,this,[=]{
        if(sampled.isEmpty()){info->setText("Waiting for the first sample");return;}
        generate->setEnabled(false);
        save->setEnabled(false);
        category->setEnabled(false);
        info->setText("Collecting…");
        auto index=category->currentIndex();
        generator.setFuture(QtConcurrent::run([index,s=latest,c=checks,l=limits,a=events,t=sampled]() mutable {
            if(index>=4 && index<=6 && c.time.isEmpty()) c=Monitor::inspect();
            return Monitor::generate(index,s,c,l,a,t);
        }));
    });
    connect(&generator,&QFutureWatcher<Monitor::Report>::finished,this,[=]{
        report=generator.result();
        preview->setPlainText(report.plain());
        info->setText("Snapshot ready · review before sharing");
        generate->setEnabled(true);
        category->setEnabled(true);
        save->setEnabled(true);
    });
    connect(save,&QPushButton::clicked,this,[=]{
        auto ext=format->currentText().toLower();
        auto path=QFileDialog::getSaveFileName(this,"Save report","OICC-"+report.title+"."+ext);
        if(path.isEmpty()) return;
        auto error=report.save(path,ext);
        info->setText(error.isEmpty()?"Saved · "+path:error);
    });
}
