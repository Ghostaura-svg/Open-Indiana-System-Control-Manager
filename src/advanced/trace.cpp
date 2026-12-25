#include "monitor.h"
namespace Monitor {
QStringList profiles(){
    return {"Process execution","System calls","File opens","CPU sampling"};
}
QString script(int index){
    static const QStringList probes={
        "proc:::exec-success { @hits[execname] = count(); }",
        "syscall:::entry { @hits[probefunc] = count(); }",
        "syscall::open*:entry { @hits[execname] = count(); }",
        "profile-97 /pid != 0/ { @hits[execname] = count(); }"
    };
    if(index<0 || index>=probes.size()) return {};
    return probes.at(index)+R"(
tick-2sec {
    printf("\n%Y   Top counts over two seconds\n", walltimestamp);
    trunc(@hits, 12);
    printa(@hits);
    trunc(@hits);
}
tick-31sec { exit(0); }
)";
}
}
