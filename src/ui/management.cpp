#include "management.h"
#include <QtWidgets>
#include <unistd.h>
using namespace Management;

class Traffic : public QWidget {
    Counters last;
    QElapsedTimer elapsed;
    QVector<QPointF> samples;
public:
    Traffic(){setMinimumHeight(142);}
    void clear(){last.clear();samples.clear();update();}
    QString sample(const QString &text){
        auto next=counters(text);
        qint64 ms=elapsed.isValid()?elapsed.elapsed():0;
        elapsed.start();
        if(next.isEmpty()){clear();return "No 64-bit link byte counters available";}
        bool valid=ms>0 && next.keys()==last.keys();
        QPointF rate;
        for(auto i=next.begin();valid && i!=next.end();++i){
            auto old=last.value(i.key());
            if(i.value()<old){valid=false;break;}
            auto delta=(i.value()-old)*1000./ms/1024;
            if(i.key().endsWith(":rbytes64")) rate.rx()+=delta;
            else rate.ry()+=delta;
        }
        last=next;
        if(!valid){samples.clear();update();return "Collecting link baseline…";}
        samples.append(rate);
        if(samples.size()>90) samples.removeFirst();
        update();
        return QString("All links    ↓ %1 KiB/s    ↑ %2 KiB/s").arg(rate.x(),0,'f',1).arg(rate.y(),0,'f',1);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        double peak=1;
        for(auto pt:samples) peak=qMax(peak,qMax(pt.x(),pt.y()));
        p.setPen(QColor("#798da5"));
        p.drawText(6,17,"Link totals  /  last 90 samples     "+QString::number(peak,'f',1)+" KiB/s scale");
        for(int j=0;j<2;++j){
            p.setPen(QPen(QColor(j?"#e0a44e":"#18bada"),2));
            p.drawText(j?115:6,height()-4,j?"Transmit":"Receive");
            QPolygonF line;
            for(int i=0;i<samples.size();++i){
                auto pt=samples.at(i);
                line<<QPointF(width()*(90-samples.size()+i)/90.,height()-24-(height()-52)*(j?pt.y():pt.x())/peak);
            }
            p.drawPolyline(line);
        }
    }
};

static bool audit(const QString &event){
    auto path=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QFile f(path+"/actions.log");
    if(!QDir().mkpath(path) || !f.open(QIODevice::Append)) return false;
    auto bytes=(QDateTime::currentDateTimeUtc().toString(Qt::ISODate)+" uid="+QString::number(getuid())+" "+event+"\n").toUtf8();
    return f.write(bytes)==bytes.size() && f.flush();
}
ManagementPage::ManagementPage(Module list):ops(list){
    setMinimumHeight(450);
    auto layout=new QVBoxLayout(this);
    auto bar=new QHBoxLayout;
    layout->addLayout(bar);
    bar->addWidget(choice=new QComboBox,1);
    for(auto op:ops) choice->addItem(op.label+(op.changes?"…":""));
    bar->addWidget(run=new QPushButton);
    layout->addWidget(target=new QLineEdit);
    layout->addWidget(filter=new QLineEdit);
    filter->setPlaceholderText("Filter result lines");
    layout->addWidget(status=new QLabel);
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(chart=new Traffic);
    layout->addWidget(result=new QPlainTextEdit,1);
    result->setReadOnly(true);
    result->setLineWrapMode(QPlainTextEdit::NoWrap);
    result->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    connect(filter,&QLineEdit::textChanged,this,&ManagementPage::render);
    connect(choice,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{reset();refresh();});
    connect(run,&QPushButton::clicked,this,[this]{start(false);});
    connect(target,&QLineEdit::returnPressed,this,[this]{start(false);});
    connect(result,&QPlainTextEdit::cursorPositionChanged,this,[this]{
        if(!result->hasFocus() || choice->currentIndex()>1) return;
        auto name=result->textCursor().block().text().simplified().section(' ',0,0);
        auto input=ops.last().input;
        if((input==Package || input==Service) && validate(ops.last(),name).isEmpty())
            target->setText(name);
    });
    connect(&process,&QProcess::readyReadStandardOutput,this,&ManagementPage::drain);
    connect(&process,&QProcess::errorOccurred,this,[this](QProcess::ProcessError e){
        if(e==QProcess::FailedToStart) finish(false,process.errorString());
    });
    connect(&process,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,
        [this](int code,QProcess::ExitStatus state){
            drain();
            bool ok=state==QProcess::NormalExit && !code;
            finish(ok,expired?"Read timed out":ok?"Completed":QString("Command failed · exit %1").arg(code));
        });
    process.setProcessChannelMode(QProcess::MergedChannels);
    auto env=QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL","C");
    env.insert("PATH","/usr/bin:/usr/sbin");
    process.setProcessEnvironment(env);
    process.setStandardInputFile(QProcess::nullDevice());
    timeout.setSingleShot(true);
    connect(&timeout,&QTimer::timeout,this,[this]{if(pending && !writing){expired=true;process.kill();}});
    connect(&poll,&QTimer::timeout,this,[this]{if(isVisible() && !chart->isHidden()) refresh();});
    if(ops.first().program=="/usr/bin/kstat") poll.start(3000);
    reset();
}
void ManagementPage::reset(){
    auto op=ops.at(choice->currentIndex());
    run->setText(op.changes?"Review…":"Read");
    target->setVisible(op.input!=None || ops.last().input==Package || ops.last().input==Service);
    target->setPlaceholderText(op.input==Path?"Absolute path":ops.last().input==Package?
        "Exact package stem · select a list line or type here":"Service FMRI · select an instance line or type here");
    chart->setVisible(op.program=="/usr/bin/kstat");
    chart->clear();
    output.clear();
    filter->clear();
    result->clear();
    status->setText(op.input==None?"Ready":"Enter or check the target, then press "+run->text());
}
void ManagementPage::refresh(){
    if(!pending && ops.at(choice->currentIndex()).input==None) start(false);
}
void ManagementPage::start(bool commit){
    if(pending) return;
    auto op=ops.at(choice->currentIndex());
    current=target->text().trimmed();
    auto error=validate(op,current);
    if(!error.isEmpty()){status->setText(error);return;}
#ifndef __sun
    if(op.program!="internal"){
        status->setText("Requires OpenIndiana · "+op.program);
        return;
    }
#endif
    QString program=executable(op.program);
    auto args=arguments(op,current,op.changes && !commit);
    if(program=="internal"){
        program=QCoreApplication::applicationFilePath();
        args.prepend("--inspect");
    }
    if(!QFileInfo(program).isExecutable()){status->setText("Unavailable executable · "+program);return;}
    if(op.input==Service && op.changes && !commit){
        args=QStringList{"-l",current};
        program=executable("/usr/bin/svcs");
    }
    if(commit){
        args.prepend(program);
        program="/usr/bin/pfexec";
        if(!QFileInfo(program).isExecutable()){status->setText("Missing pfexec. Change blocked.");return;}
    }
    if(commit && !audit("requested "+op.label+" "+current)){
        status->setText("Cannot record the request. Operation blocked.");return;
    }
    pending=true;
    writing=commit;
    expired=truncated=false;
    output.clear();
    result->clear();
    if(op.changes) filter->clear();
    choice->setEnabled(false);
    run->setEnabled(false);
    target->setEnabled(false);
    status->setText((op.changes && !commit?"Checking target and plan… ":"Running… ")+program);
    if(!commit) timeout.start(op.program=="/usr/bin/pkg"?180000:30000);
    process.start(program,args);
}
void ManagementPage::drain(){
    auto bytes=process.readAllStandardOutput();
    int room=8*1024*1024-int(output.size());
    if(bytes.size()>room) truncated=true;
    output+=bytes.left(room);
    if(writing) result->moveCursor(QTextCursor::End);
    if(writing && room>0) result->insertPlainText(QString::fromLocal8Bit(bytes.left(room)));
}
void ManagementPage::render(){
    auto text=QString::fromLocal8Bit(output);
    if(!filter->text().isEmpty()) text=text.split('\n').filter(filter->text(),Qt::CaseInsensitive).join("\n");
    auto scroll=result->verticalScrollBar()->value();
    result->setPlainText(text);
    result->verticalScrollBar()->setValue(scroll);
}
void ManagementPage::finish(bool ok,QString message){
    timeout.stop();
    auto op=ops.at(choice->currentIndex());
    render();
    if(truncated) message+=" · output limited to 8 MiB";
    if(ok && !chart->isHidden()) message=chart->sample(QString::fromLocal8Bit(output));
    if(writing){
        if(!audit((ok?"accepted ":"failed ")+op.label+" "+current)) message+=" · audit write failed";
        if(ok) message+=" · recheck the list to verify final state";
    }
    status->setText(message);
    bool approved=false;
    if(ok && op.changes && !writing && !truncated && !output.trimmed().isEmpty()){
        QMessageBox box(QMessageBox::Warning,"Review system change","",QMessageBox::Yes|QMessageBox::Cancel,this);
        box.setTextFormat(Qt::PlainText);
        box.setText(op.label+"\n"+current+"\n\n"+(op.input==Service?
            "This may interrupt dependent services and active sessions.":
            "IPS may change dependencies or require a reboot. Review the dry run first.")+
            "\nUses pfexec with your assigned OpenIndiana rights. See details before continuing.");
        box.setDetailedText(QString::fromLocal8Bit(output));
        box.setDefaultButton(QMessageBox::Cancel);
        approved=box.exec()==QMessageBox::Yes;
        if(!approved) status->setText("Cancelled · no change requested");
    }
    pending=writing=false;
    choice->setEnabled(true);
    run->setEnabled(true);
    target->setEnabled(true);
    if(approved) start(true);
}
