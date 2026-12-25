#include "window.h"
#include <QtWidgets>
#include <QtConcurrent/QtConcurrentRun>
void Window::healthPages(){
    auto securityLayout=page("Security",QStyle::SP_MessageBoxInformation);
    auto rescan=new QPushButton("Check services, listeners and authentication messages");
    securityLayout->addWidget(rescan);
    securityLayout->addWidget(security=new QPlainTextEdit);
    security->setReadOnly(true);
    security->setMinimumHeight(410);
    connect(rescan,&QPushButton::clicked,this,&Window::checkSystem);
    connect(&inspectTimer,&QTimer::timeout,this,&Window::checkSystem);
    connect(&review,&QFutureWatcher<Monitor::Snapshot>::started,this,[=]{rescan->setEnabled(false);});
    connect(&review,&QFutureWatcher<Monitor::Snapshot>::finished,this,[=]{
        checks=review.result();
        rescan->setEnabled(true);
        evaluate();
    });
    auto alerts=page("Alerts",QStyle::SP_MessageBoxWarning);
    alerts->addWidget(active=new QLabel);
    active->setObjectName("value");
    active->setWordWrap(true);
    active->setTextFormat(Qt::PlainText);
    auto form=new QFormLayout;
    alerts->addLayout(form);
    auto threshold=[&](QString key,int &limit){
        auto box=new QSpinBox;
        box->setRange(1,100);
        box->setSuffix(" %");
        box->setValue(QSettings().value("limits/"+key,limit).toInt());
        limit=box->value();
        form->addRow(key,box);
        connect(box,qOverload<int>(&QSpinBox::valueChanged),this,[this,key,&limit](int n){
            limit=n;
            QSettings().setValue("limits/"+key,n);
            evaluate();
        });
    };
    threshold("CPU usage",limits.cpu);
    threshold("Physical memory used",limits.ram);
    threshold("Root filesystem used",limits.disk);
    threshold("Individual process CPU",limits.process);
    alerts->addWidget(new QLabel("Session history   /   latest 200 changes"));
    alerts->addWidget(transitions=new QPlainTextEdit);
    transitions->setMinimumHeight(180);
    transitions->setReadOnly(true);
}
void Window::checkSystem(){
    if(!review.isRunning()) review.setFuture(QtConcurrent::run(Monitor::inspect));
}
void Window::evaluate(){
    if(sampled.isEmpty()) return;
    events.update(latest,checks,limits);
    QStringList lines;
    for(auto it=events.active.begin();it!=events.active.end();++it) lines<<it.key()+" · "+it.value();
    QStringList missing;
    if(latest.cpu<0) missing<<"CPU";
    if(latest.memory<0) missing<<"RAM";
    if(latest.disk<0) missing<<"root usage";
    if(latest.tasks.isEmpty()) missing<<"processes";
    if(checks.time.isEmpty() || !checks.services.error.isEmpty()) missing<<"SMF";
    auto summary=lines.isEmpty()?QString("No active alerts from available readings"):lines.join("\n");
    if(!missing.isEmpty()) summary+="\nPending or unavailable · "+missing.join(", ");
    active->setText(summary);
    banner->setVisible(!lines.isEmpty() && !notice->isHidden());
    if(!lines.isEmpty()) banner->setText(QString("%1 active · ").arg(lines.size())+lines.first().left(110)+"    /    See Alerts");
    auto updateText=[](QPlainTextEdit *edit,const QString &text){
        if(edit->toPlainText()==text) return;
        int position=edit->verticalScrollBar()->value();
        edit->setPlainText(text);
        edit->verticalScrollBar()->setValue(position);
    };
    updateText(transitions,events.history.join("\n"));
    updateText(security,checks.time.isEmpty()?"Waiting for system checks…":Monitor::findings(latest,checks,limits));
}
