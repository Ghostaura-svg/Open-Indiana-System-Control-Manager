#include "window.h"
#include <QtWidgets>
void Window::tracePage(){
    auto pageLayout=page("DTrace",QStyle::SP_MediaPlay);
    auto info=new QLabel("Fixed aggregate profiles · two-second windows · automatic stop after 31 seconds. Requires DTrace privileges. No automatic elevation.");
    info->setWordWrap(true);
    pageLayout->addWidget(info);
    auto bar=new QHBoxLayout;
    pageLayout->addLayout(bar);
    auto profile=new QComboBox;
    profile->addItems(Monitor::profiles());
    auto start=new QPushButton("Start");
    auto stop=new QPushButton("Stop");
    auto state=new QLabel("Ready");
    state->setTextFormat(Qt::PlainText);
    bar->addWidget(profile,1);
    bar->addWidget(start);
    bar->addWidget(stop);
    pageLayout->addWidget(state);
    auto output=new QPlainTextEdit;
    output->setMinimumHeight(330);
    output->setMaximumBlockCount(1200);
    output->setReadOnly(true);
    output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    pageLayout->addWidget(output);
    auto enable=[=](bool ready){
        start->setEnabled(ready);
        profile->setEnabled(ready);
        stop->setEnabled(!ready);
    };
    enable(true);
#ifndef __sun
    start->setEnabled(false);
    state->setText("Unavailable · DTrace requires the OpenIndiana guest");
    return;
#endif
    if(!QFileInfo("/usr/sbin/dtrace").isExecutable()){
        start->setEnabled(false);
        state->setText("Missing executable · /usr/sbin/dtrace");
        return;
    }
    auto watchdog=new QTimer(this);
    watchdog->setSingleShot(true);
    tracing.setProcessChannelMode(QProcess::MergedChannels);
    auto read=[=]{
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(QString::fromLocal8Bit(tracing.readAllStandardOutput()));
    };
    connect(&tracing,&QProcess::readyReadStandardOutput,this,read);
    connect(start,&QPushButton::clicked,this,[=]{
        enable(false);
        output->clear();
        state->setText("Tracing · "+profile->currentText());
        tracing.setProperty("reason",QString());
        watchdog->start(38000);
        tracing.start("/usr/sbin/dtrace",QStringList{"-q","-n",Monitor::script(profile->currentIndex())});
    });
    connect(stop,&QPushButton::clicked,this,[=]{
        tracing.setProperty("reason","Stopped by user");
        tracing.terminate();
        watchdog->start(1500);
    });
    connect(watchdog,&QTimer::timeout,this,[this]{
        if(tracing.property("reason").toString().isEmpty()) tracing.setProperty("reason","Trace timed out");
        tracing.kill();
    });
    connect(&tracing,&QProcess::errorOccurred,this,[=](QProcess::ProcessError e){
        if(e!=QProcess::FailedToStart) return;
        watchdog->stop();
        enable(true);
        state->setText(tracing.errorString());
    });
    connect(&tracing,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[=](int code,QProcess::ExitStatus how){
        watchdog->stop();
        read();
        enable(true);
        auto reason=tracing.property("reason").toString();
        state->setText(!reason.isEmpty()?reason:code || how!=QProcess::NormalExit?
                       "Trace failed · check probe availability and permissions below":"Trace finished");
    });
}
