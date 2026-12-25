#include "module.h"
namespace Management {
Module network(){
    return {
        {"Link traffic","/usr/bin/kstat",{"-p","-m","link"}},
        {"Addresses and MAC","/usr/sbin/ifconfig",{"-a"}},
        {"Physical links","/usr/sbin/dladm",{"show-phys"}},
        {"Link status","/usr/sbin/dladm",{"show-link"}},
        {"Packets and errors","/usr/bin/netstat",{"-in"}},
        {"Active connections","/usr/bin/netstat",{"-an"}},
        {"Routing table","/usr/bin/netstat",{"-rn"}}
    };
}
Counters counters(const QString &text){
    Counters data;
    for(const auto &line:text.split('\n')){
        auto parts=line.simplified().split(' ');
        if(parts.size()!=2) continue;
        auto key=parts.first().split(':');
        if(key.size()!=4 || key.first()!="link") continue;
        bool ok;
        auto value=parts.last().toULongLong(&ok);
        if(ok && (key.last()=="rbytes64" || key.last()=="obytes64"))
            data.insert(parts.first(),value);
    }
    return data;
}
}
