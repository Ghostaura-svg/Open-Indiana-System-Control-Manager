#pragma once
#include <QString>
#include <QVector>
struct Process {
    int pid, parent;
    unsigned uid,euid;
    qint64 seconds,nanos;
    QString name,user,state;
    double cpu;
    qulonglong rss;
    int threads;
    bool same(const Process &p) const {
        return pid==p.pid && seconds==p.seconds && nanos==p.nanos && uid==p.uid && name==p.name;
    }
};
QVector<Process> processes(QString &warning);
QString restriction(const Process&);
QString deliver(const Process&,int);
#ifdef __sun
bool readProcess(int,Process&,QString&);
#endif
