#include "tasks.h"
#include <QtWidgets>
#include <signal.h>
#include <unistd.h>
#include <algorithm>
Tasks::Tasks(){
    auto layout=new QVBoxLayout(this);
    auto controls=new QHBoxLayout;
    layout->addLayout(controls);
    controls->addWidget(search=new QLineEdit);
    search->setPlaceholderText("Search by process name");
    controls->addWidget(owner=new QComboBox);
    auto inspect=new QPushButton("Details");
    controls->addWidget(inspect);
    layout->addWidget(table=new QTreeWidget);
    table->setRootIsDecorated(false);
    table->setUniformRowHeights(true);
    table->setHeaderLabels({"PID","Name","User","CPU %","RSS KiB","State","Started","PPID"});
    table->header()->setSectionsMovable(true);
    table->setColumnWidth(6,165);
    table->setColumnWidth(1,150);
    table->setSortingEnabled(true);
    table->sortByColumn(3,Qt::DescendingOrder);
    auto actions=new QHBoxLayout;
    layout->addLayout(actions);
    actions->addStretch();
    actions->addWidget(signalBox=new QComboBox);
    signalBox->addItem("Terminate · SIGTERM",SIGTERM);
    signalBox->addItem("Interrupt · SIGINT",SIGINT);
    signalBox->addItem("Hang up · SIGHUP",SIGHUP);
    auto button=new QPushButton("Send signal…");
    actions->addWidget(button);
    connect(button,&QPushButton::clicked,this,&Tasks::send);
    connect(inspect,&QPushButton::clicked,this,&Tasks::details);
    connect(table,&QTreeWidget::itemDoubleClicked,this,&Tasks::details);
    connect(search,&QLineEdit::textChanged,this,&Tasks::filter);
    connect(owner,&QComboBox::currentTextChanged,this,&Tasks::filter);
}
int Tasks::selected(){
    auto selection=table->selectedItems();
    if(selection.isEmpty() || selection.first()->isHidden()) return -1;
    return selection.first()->data(0,Qt::UserRole).toInt();
}
void Tasks::updateList(const QVector<Process> &next){
    auto old=items;
    int prior=selected();
    auto user=owner->currentText();
    QSignalBlocker block(owner);
    owner->clear();
    owner->addItem("All users");
    int pos=table->verticalScrollBar()->value();
    table->setSortingEnabled(false);
    table->clear();
    items=next;
    QSet<QString> users;
    for(int i=0;i<items.size();++i){
        auto &p=items[i];
        users.insert(p.user);
        auto row=new QTreeWidgetItem(table);
        row->setData(0,Qt::UserRole,i);
        row->setData(0,Qt::DisplayRole,p.pid);
        row->setText(1,p.name);
        row->setText(2,p.user);
        row->setData(3,Qt::DisplayRole,qRound(p.cpu*100)/100.);
        row->setData(4,Qt::DisplayRole,p.rss);
        row->setText(5,p.state);
        row->setText(6,QDateTime::fromSecsSinceEpoch(p.seconds).toString("yyyy-MM-dd HH:mm:ss"));
        row->setData(7,Qt::DisplayRole,p.parent);
        if(prior>=0 && old[prior].same(p)) table->setCurrentItem(row);
    }
    QStringList names=users.values();
    names.sort();
    owner->addItems(names);
    owner->setCurrentText(user);
    table->setSortingEnabled(true);
    filter();
    table->verticalScrollBar()->setValue(pos);
}
void Tasks::filter(){
    for(int i=0;i<table->topLevelItemCount();++i){
        auto row=table->topLevelItem(i);
        row->setHidden(!row->text(1).contains(search->text(),Qt::CaseInsensitive) ||
                       (owner->currentIndex()>0 && owner->currentText()!=row->text(2)));
    }
}
void Tasks::details(){
    int i=selected();
    if(i<0){QMessageBox::information(this,"Details","Select a process first.");return;}
    auto p=items[i];
    QStringList path;
    QSet<int> seen;
    for(int id=p.pid;!seen.contains(id);){
        seen.insert(id);
        auto it=std::find_if(items.begin(),items.end(),[id](auto &x){return x.pid==id;});
        if(it==items.end()) break;
        path.prepend(it->name+" ("+QString::number(id)+")");
        id=it->parent;
    }
    QMessageBox box(this);
    box.setWindowTitle("Process details");
    box.setTextFormat(Qt::PlainText);
    box.setText(QString("Ancestry\n%1\n\nUID %2    Effective UID %3\nThreads %4    State %5\nCPU %6 %    RSS %7 KiB\n%8")
        .arg(path.join(" → ")).arg(p.uid).arg(p.euid).arg(p.threads).arg(p.state).arg(p.cpu,0,'f',2).arg(p.rss).arg(restriction(p)));
    box.exec();
}
void Tasks::send(){
    int i=selected();
    if(i<0){QMessageBox::information(this,"Signal","Select a process first.");return;}
    const Process p=items[i];
    auto error=restriction(p);
    if(!error.isEmpty()){QMessageBox::warning(this,"Action blocked",error);return;}
    int sig=signalBox->currentData().toInt();
    QMessageBox box(QMessageBox::Warning,"Confirm process signal","",QMessageBox::Yes|QMessageBox::Cancel,this);
    box.setTextFormat(Qt::PlainText);
    box.setText(QString("Send %1 to PID %2 (%3)?\nThis may stop the process and lose unsaved work.")
                .arg(signalBox->currentText()).arg(p.pid).arg(p.name));
    box.setDefaultButton(QMessageBox::Cancel);
    if(box.exec()!=QMessageBox::Yes) return;
    error=deliver(p,sig);
    auto outcome=error.isEmpty()?QString("Signal sent. Refresh to check process state."):error;
    auto folder=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QFile log(folder+"/actions.log");
    if(QDir().mkpath(folder) && log.open(QIODevice::Append|QIODevice::Text)){
        QTextStream stream(&log);
        stream<<QDateTime::currentDateTimeUtc().toString(Qt::ISODate)<<" uid="<<getuid()
              <<" pid="<<p.pid<<" signal="<<sig<<" "<<outcome<<"\n";
        stream.flush();
        if(stream.status()!=QTextStream::Ok) outcome+="\nAudit write failed";
    } else outcome+="\nAudit unavailable: "+log.errorString();
    QMessageBox::information(this,"Process control",outcome);
}
