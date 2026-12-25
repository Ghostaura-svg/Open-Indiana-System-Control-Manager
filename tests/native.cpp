#include "process/process.h"
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <QDebug>
int main(){
    if(!getuid()){qWarning()<<"Run as an ordinary user";return 1;}
    Process self;
    QString error;
    if(!readProcess(getpid(),self,error) || restriction(self).isEmpty()) return 2;
    pid_t child=fork();
    if(child<0) return 3;
    if(!child){
        alarm(6);
        for(;;) pause();
    }
    Process target;
    if(!readProcess(child,target,error) || target.parent!=getpid()) return 4;
    auto stale=target;
    --stale.seconds;
    if(deliver(stale,SIGTERM).isEmpty()) return 5;
    error=deliver(target,SIGTERM);
    if(!error.isEmpty()){qWarning()<<error;return 6;}
    int status;
    return waitpid(child,&status,0)==child && WIFSIGNALED(status) && WTERMSIG(status)==SIGTERM ? 0:7;
}
