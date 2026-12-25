#include "lab.h"
#include <cerrno>
#include <cstring>
#include <mutex>
#include <thread>
#include <semaphore.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
namespace lab {
static void check(bool ok,const string &op){
    if(!ok) throw runtime_error(op+" failed: "+strerror(errno));
}
static void reap(pid_t child){
    check(child>=0,"fork");
    int status=0;
    pid_t result;
    do result=waitpid(child,&status,0); while(result==-1 && errno==EINTR);
    check(result==child,"waitpid");
    if(!WIFEXITED(status) || WEXITSTATUS(status)!=0)
        throw runtime_error("Child did not complete the operation.");
}
static Trace threads(int count){
    require(count>0 && count<=100000,"Use 1..100000 increments.");
    Trace t;
    sem_t gate;
    check(sem_init(&gate,0,0)==0,"sem_init");
    mutex lock;
    int value=0,finish[2]={},errors[2]={};
    auto task=[&](int i){
        int rc;
        do rc=sem_wait(&gate);while(rc<0 && errno==EINTR);
        if(rc<0){errors[i]=errno;return;}
        for(int j=0;j<count;++j){
            lock_guard<mutex> guard(lock);
            ++value;
            if(j==count-1) finish[i]=value;
        }
    };
    t.add("Semaphore initialized to 0. Two workers require a permit.");
    thread a,b;
    try { a=thread(task,0);b=thread(task,1); }
    catch(...){
        if(a.joinable()){sem_post(&gate);a.join();}
        sem_destroy(&gate);throw;
    }
    sem_post(&gate);sem_post(&gate);
    a.join();b.join();
    check(sem_destroy(&gate)==0,"sem_destroy");
    require(!errors[0] && !errors[1],"A worker failed to acquire a semaphore.");
    t.add("Posted two permits. Each worker locks a shared counter per increment.");
    for(int i:{0,1}) t.add("Worker ",i," final increment observed ",finish[i]);
    t.add("Joined both threads. Counter ",value,"   expected ",2*count);
    require(value==2*count,"Counter mismatch");
    return t;
}
struct Mapping {
    void *address;
    ~Mapping(){munmap(address,sizeof(int));}
};
struct Queue {
    int id;
    ~Queue(){if(id>=0) msgctl(id,IPC_RMID,nullptr);}
};
Trace native(int id,const Data &v){
    require(v.size()==1,"Provide a single integer.");
    int input=v.front();
    if(id==25) return threads(input);
    Trace t;
    if(id==26){
        void *address=mmap(nullptr,sizeof(int),PROT_READ|PROT_WRITE,MAP_ANON|MAP_SHARED,-1,0);
        check(address!=MAP_FAILED,"mmap");
        Mapping region{address};
        auto cell=static_cast<volatile int*>(address);
        *cell=input;
        t.add("Parent PID ",getpid()," prepared a shared mapping with ",input);
        auto child=fork();
        if(child==0){*cell=input+1;_exit(0);}
        reap(child);
        int actual=*cell;
        t.add("Child PID ",child," incremented the mapped integer and exited.");
        t.add("Parent after waitpid reads ",actual);
        require(actual==input+1,"Shared value mismatch");
    } else {
        struct Message {long type;int value;};
        Queue queue{msgget(IPC_PRIVATE,IPC_CREAT|0600)};
        check(queue.id>=0,"msgget");
        t.add("Parent PID ",getpid()," created private queue ",queue.id," mode 0600");
        auto child=fork();
        if(child==0){
            Message msg{1,input};
            _exit(msgsnd(queue.id,&msg,sizeof(msg.value),IPC_NOWAIT)==0?0:1);
        }
        reap(child);
        t.add("Child PID ",child," sent one type-1 message.");
        Message msg{};
        auto bytes=msgrcv(queue.id,&msg,sizeof(msg.value),1,IPC_NOWAIT);
        check(bytes>=0,"msgrcv");
        require(bytes==sizeof(msg.value) && msg.value==input,"Message mismatch");
        t.add("Parent received ",bytes," bytes   payload ",msg.value);
        check(msgctl(queue.id,IPC_RMID,nullptr)==0,"msgctl");
        queue.id=-1;
        t.add("Queue removed.");
    }
    return t;
}
}
