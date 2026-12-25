#include "module.h"
namespace Management {
Module services(){
    const QString list="/usr/bin/svcs", action="/usr/sbin/svcadm";
    return {
        {"Instances",list,{"-aH","-o","fmri,state,stime"}},
        {"Details and enabled state",list,{"-l"},Service},
        {"Dependencies",list,{"-d"},Service},
        {"Dependents",list,{"-D"},Service},
        {"Start temporarily",action,{"enable","-t"},Service,true},
        {"Stop temporarily",action,{"disable","-t"},Service,true},
        {"Restart",action,{"restart"},Service,true},
        {"Enable persistently",action,{"enable"},Service,true},
        {"Disable persistently",action,{"disable"},Service,true}
    };
}
}
