#include "simulation.h"
#include <QtWidgets>

int Simulation::id() const {return first+algorithm->currentIndex();}
int Simulation::sizeOfTrace() const {return int(trace.steps.size());}
void Simulation::pause(){timer.stop();play->setText("Play");}
void Simulation::hideEvent(QHideEvent *e){pause();QWidget::hideEvent(e);}
void Simulation::sample(const Sample &s){
    auto f=[&](QString key){return s.fields.value(key,"Unavailable");};
    if(first==1) reading="CPU "+f("CPU")+"    ·    Online "+f("Online CPUs")+"    ·    Load "+f("Load · 1 / 5 / 15 min");
    if(first==6) reading="RAM  "+f("Physical memory");
    if(first==14) reading="Root filesystem  "+f("Root filesystem");
    if(first==20) reading="Processes  "+f("Processes")+"    ·    CPU "+f("CPU")+"    ·    RAM "+f("Utilization");
    live->setText("Live    "+reading);
}
void Simulation::showStep(int pos){
    step=qBound(0,pos,sizeOfTrace());
    if(step==sizeOfTrace()) pause();
    next->setEnabled(step<sizeOfTrace());
    back->setEnabled(step>1);
    end->setEnabled(step<sizeOfTrace());
    play->setEnabled(step<sizeOfTrace());
    save->setEnabled(sizeOfTrace()>0);
    progress->setRange(0,qMax(1,sizeOfTrace()));
    progress->setValue(step);
    status->setText(step?QString("%1 / %2").arg(step).arg(sizeOfTrace()):"Ready");
    QStringList rows;
    for(int i=0;i<step;i++) rows<<QString::fromStdString(trace.steps[i]);
    output->setPlainText(rows.join("\n"));
    output->moveCursor(QTextCursor::End);
    diagram->lesson=id();
    diagram->step=step;
    diagram->setVisible(!trace.frames.empty());
    diagram->update();
    summary->setVisible(!summary->text().isEmpty() && step==sizeOfTrace());
}
void Simulation::compare(){
    int low=0,high=0;
    if(id()<=5){low=1;high=5;}
    else if(id()<=8){low=6;high=8;}
    else if(id()>=11 && id()<=13){low=11;high=13;}
    else if(id()>=14 && id()<=19){low=14;high=19;}
    if(!low) return;
    QStringList values;
    for(int i=low;i<=high;++i){
        auto result=lab::run(i,input->text().toStdString());
        auto words=QString::fromStdString(result.steps.back()).simplified().split(' ');
        auto name=QString::fromStdString(lab::lessons()[i-1].title);
        if(i==2) name="SJF";
        if(i==3) name="RR";
        if(i==5) name="MLQ";
        values<<name+" "+words.value(low==6?1:2);
    }
    QString unit=low==1?"Mean wait (ticks)":low==6?"Page faults":low==11?"Free KiB":"Head travel (tracks)";
    summary->setText(unit+"    "+values.join("   ·   "));
}
void Simulation::selectModel(){
    pause();
    if(!workloadKey.isEmpty()) workloads[workloadKey]=input->text();
    auto &m=lab::lessons()[id()-1];
    workloadKey=(id()<=8 || (id()>=11 && id()<=19))?QString::fromStdString(m.group):QString::number(id());
    input->setText(workloads.value(workloadKey,QString::fromStdString(m.example)));
    guide->setText(QString::fromStdString(m.guide));
    run->setText(id()<=24?"Simulate":"Run live");
    trace={};summary->clear();showStep(0);
    if(id()<=24) compute();
    else output->setPlainText("This runs a real, isolated operation under your account. Select Run live to begin.");
}
void Simulation::setBusy(bool on){
    for(QWidget *w:QList<QWidget*>{algorithm,run,input,reset,toggle}) w->setEnabled(!on);
}
void Simulation::compute(){
    pause();trace={};summary->clear();showStep(0);
    stamp=QDateTime::currentDateTime().toString(Qt::ISODate);
    if(id()<=24){
        try {
            trace=lab::run(id(),input->text().toStdString());
            compare();
            showStep(trace.frames.empty()?1:trace.frames.front().at);
        } catch(const std::exception &e){
            trace={};showStep(0);
            output->setPlainText(QString::fromLocal8Bit(e.what()));
        }
    } else {
        setBusy(true);
        status->setText("Running");
        worker.start(QCoreApplication::applicationFilePath(),QStringList{"--model",QString::number(id()),input->text()});
    }
}
Simulation::Simulation(int from,int to,QString caption):first(from){
    setObjectName("simulation");
    auto layout=new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(6);
    auto header=new QHBoxLayout;
    layout->addLayout(header);
    header->addWidget(live=new QLabel("Reading live data…"),1);
    live->setWordWrap(true);
    live->setObjectName("value");
    live->setTextFormat(Qt::PlainText);
    header->addWidget(toggle=new QPushButton(caption));
    toggle->setObjectName("expandModel");
    toggle->setCheckable(true);
    layout->addWidget(body=new QWidget);
    auto panel=new QVBoxLayout(body);
    panel->setContentsMargins(0,0,0,4);
    auto top=new QHBoxLayout;
    panel->addLayout(top);
    top->addWidget(algorithm=new QComboBox,1);
    algorithm->setObjectName("algorithm");
    algorithm->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    for(int i=first;i<=to;++i){
        auto &m=lab::lessons()[i-1];
        QString prefix=i>24?"Live demo":QString::fromStdString(m.group);
        algorithm->addItem(prefix+"   /   "+QString::fromStdString(m.title),i);
    }
    top->addWidget(save=new QPushButton("Report"));
    save->setObjectName("modelReport");
    save->setToolTip("Preview the full run in Reports");
    panel->addWidget(guide=new QLabel);
    guide->setWordWrap(true);
    auto bar=new QHBoxLayout;
    panel->addLayout(bar);
    bar->addWidget(input=new QLineEdit,1);
    input->setMaxLength(1024);
    input->setObjectName("modelInput");
    bar->addWidget(reset=new QPushButton("Reset"));
    bar->addWidget(run=new QPushButton);
    run->setObjectName("modelRun");
    panel->addWidget(diagram=new Diagram(trace));
    panel->addWidget(output=new QPlainTextEdit);
    output->setObjectName("modelOutput");
    output->setReadOnly(true);
    output->setFixedHeight(136);
    output->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    panel->addWidget(summary=new QLabel);
    summary->setObjectName("comparison");
    summary->setWordWrap(true);
    panel->addWidget(progress=new QProgressBar);
    progress->setTextVisible(false);
    progress->setFixedHeight(4);
    auto controls=new QHBoxLayout;
    panel->addLayout(controls);
    controls->addWidget(status=new QLabel);
    controls->addStretch();
    for(auto b:{back=new QPushButton("Back"),next=new QPushButton("Next"),play=new QPushButton("Play"),end=new QPushButton("Show all")}) controls->addWidget(b);
    end->setObjectName("modelEnd");
    connect(toggle,&QPushButton::toggled,this,[this,caption](bool open){
        pause();body->setVisible(open);
        toggle->setText(open?"Hide model":caption);
        if(open && workloadKey.isEmpty()) selectModel();
    });
    connect(algorithm,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{selectModel();});
    connect(input,&QLineEdit::textEdited,this,[this]{pause();trace={};summary->clear();showStep(0);});
    connect(input,&QLineEdit::returnPressed,run,&QPushButton::click);
    connect(reset,&QPushButton::clicked,this,[this]{
        input->setText(QString::fromStdString(lab::lessons()[id()-1].example));
        selectModel();
    });
    connect(run,&QPushButton::clicked,this,&Simulation::compute);
    connect(next,&QPushButton::clicked,this,[this]{pause();showStep(step+1);});
    connect(back,&QPushButton::clicked,this,[this]{pause();showStep(step-1);});
    connect(end,&QPushButton::clicked,this,[this]{pause();showStep(sizeOfTrace());});
    connect(play,&QPushButton::clicked,this,[this]{
        if(timer.isActive()) pause();else {timer.start(750);play->setText("Pause");}
    });
    connect(&timer,&QTimer::timeout,this,[this]{showStep(step+1);});
    connect(save,&QPushButton::clicked,this,[this]{
        Monitor::Report r{id()<=24?"Simulation":"Live demonstration",stamp,{}};
        r.rows.append(QStringList{"Method",algorithm->currentText()});
        r.rows.append(QStringList{"Input",input->text()});
        for(auto &s:trace.steps) r.rows.append(QStringList{QString::fromStdString(s)});
        if(!summary->text().isEmpty()) r.rows.append(QStringList{summary->text()});
        if(sendReport) sendReport(r);
    });
    worker.setProcessChannelMode(QProcess::MergedChannels);
    connect(&worker,&QProcess::errorOccurred,this,[this](QProcess::ProcessError e){
        if(e==QProcess::FailedToStart){setBusy(false);showStep(0);output->setPlainText(worker.errorString());}
    });
    connect(&worker,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this](int code,QProcess::ExitStatus how){
        setBusy(false);
        auto data=QString::fromLocal8Bit(worker.readAllStandardOutput()).trimmed();
        if(code || how!=QProcess::NormalExit){
            showStep(0);output->setPlainText(data.isEmpty()?worker.errorString():data);
            return;
        }
        for(auto line:data.split('\n')) trace.steps.push_back(line.toStdString());
        showStep(sizeOfTrace());
    });
    body->hide();
}
