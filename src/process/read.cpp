#include "process.h"
#ifdef __sun
#include <procfs.h>
#include <QFile>
#include <QDir>
#include <pwd.h>
#include <cstring>
bool readProcess(int pid,Process &out,QString &error){
    QFile file(QString("/proc/%1/psinfo").arg(pid));
    if(!file.open(QIODevice::ReadOnly)){
        error=file.errorString();
        return false;
    }
    psinfo_t p{};
    if(file.read(reinterpret_cast<char*>(&p),sizeof p)!=sizeof p || p.pr_pid!=pid){
        error="Process exited or psinfo is unreadable";
        return false;
    }
    auto pw=getpwuid(p.pr_uid);
    out={int(p.pr_pid),int(p.pr_ppid),unsigned(p.pr_uid),unsigned(p.pr_euid),
         p.pr_start.tv_sec,p.pr_start.tv_nsec,
         QString::fromLocal8Bit(p.pr_fname,strnlen(p.pr_fname,sizeof p.pr_fname)),
         pw?QString::fromLocal8Bit(pw->pw_name):QString::number(p.pr_uid),
         p.pr_nlwp?QString(QChar::fromLatin1(p.pr_lwp.pr_sname)):QString("Z"),
         100.*p.pr_pctcpu/32768.,p.pr_rssize,int(p.pr_nlwp)};
    return true;
}
#endif
QVector<Process> processes(QString &warning){
    QVector<Process> result;
#ifdef __sun
    int skipped=0;
    auto names=QDir("/proc").entryList(QDir::Dirs|QDir::NoDotAndDotDot,QDir::Unsorted);
    for(auto name:names){
        bool ok;
        int pid=name.toInt(&ok);
        if(!ok) continue;
        Process p;
        if(readProcess(pid,p,warning)) result.append(p);
        else ++skipped;
    }
    if(skipped) warning=QString("%1 unreadable or exited processes · %2").arg(skipped).arg(warning);
    if(result.isEmpty() && !skipped) warning="No process directories visible";
#else
    warning="Process manager requires illumos /proc";
#endif
    return result;
}
