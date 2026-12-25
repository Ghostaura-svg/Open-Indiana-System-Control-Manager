#include "sample.h"
#include <QFile>
#include <QDir>
#include <sys/utsname.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <pwd.h>
#include <cstring>
#ifdef __sun
#include <utmpx.h>
#include <ctime>
#endif
Sample collect(){
    Sample s;
    auto &f=s.fields;
    struct utsname u{};
    if(uname(&u)==0){
        f["Host"]=u.nodename;
        f["Architecture"]=u.machine;
        f["Kernel"]=QString("%1 %2 · %3").arg(u.sysname,u.release,u.version);
    } else s.warnings<<strerror(errno);
    auto pw=getpwuid(getuid());
    f["User"]=pw?QString::fromLocal8Bit(pw->pw_name):QString::number(getuid());
    struct statvfs v{};
    if(statvfs("/",&v)==0 && v.f_blocks){
        s.disk=100.*(v.f_blocks-v.f_bfree)/v.f_blocks;
        f["Root filesystem"]=percent(s.disk)
            +" used of "+gib(double(v.f_blocks)*v.f_frsize);
    } else s.warnings<<QString("statvfs: ")+strerror(errno);
#ifdef __sun
    QFile release("/etc/release");
    if(release.open(QIODevice::ReadOnly)) f["Operating system"]=QString::fromLocal8Bit(release.readLine()).trimmed();
    else s.warnings<<release.errorString();
    setutxent();
    while(auto entry=getutxent()){
        if(entry->ut_type!=BOOT_TIME) continue;
        auto t=time(nullptr)-entry->ut_tv.tv_sec;
        f["Uptime"]=QString("%1 d  %2 h  %3 min").arg(t/86400).arg(t/3600%24).arg(t/60%60);
        break;
    }
    endutxent();
    if(!f.contains("Uptime")) s.warnings<<"No boot record in utmpx";
#else
    s.warnings<<"Preview on another OS · illumos interfaces unavailable";
#endif
    sampleCpu(s);
    sampleMemory(s);
    QString warning;
    s.tasks=processes(warning);
    if(!warning.isEmpty()) s.warnings<<warning;
    if(!s.tasks.isEmpty()) s.fields["Processes"]=QString::number(s.tasks.size())+" visible";
    return s;
}
