#include "process.h"
#include <unistd.h>
#include <signal.h>
#ifdef __sun
#include <procfs.h>
#include <fcntl.h>
#include <cstring>
#endif
QString restriction(const Process &p){
    if(p.pid<=1 || p.pid==getpid() || p.pid==getppid() || !p.uid || !p.threads)
        return "Protected system, application, parent or exited process";
    if(!getuid() || p.uid!=getuid() || p.euid!=getuid() || geteuid()!=getuid())
        return "Only your own unprivileged processes can receive signals. Run as a regular user.";
    return {};
}
QString deliver(const Process &p,int sig){
    if(sig!=SIGTERM && sig!=SIGINT && sig!=SIGHUP) return "Unsupported signal";
    auto error=restriction(p);
    if(!error.isEmpty()) return error;
#ifdef __sun
    // Bind control to this process before rechecking the selected identity.
    auto path=QString("/proc/%1/ctl").arg(p.pid).toLocal8Bit();
    int fd=open(path.constData(),O_WRONLY);
    if(fd<0) return QString("Cannot open process control: ")+strerror(errno);
    Process now;
    if(readProcess(p.pid,now,error)){
        if(!now.same(p)) error="Process identity changed. Refresh and select again.";
        else if((error=restriction(now)).isEmpty()){
            long message[]={PCKILL,sig};
            auto n=write(fd,message,sizeof message);
            if(n<0) error=QString("Signal failed: ")+strerror(errno);
            else if(n!=sizeof message) error="Incomplete process control write";
        }
    }
    close(fd);
    return error;
#else
    return "Process control requires illumos";
#endif
}
