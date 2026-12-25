#include "sample.h"
#include <unistd.h>
#include <cstdlib>
#ifdef __sun
#include <kstat.h>
#include <sys/loadavg.h>
#include <cstring>
#include <memory>
static kstat_named_t *field(kstat_t *k,const char *key){
    return static_cast<kstat_named_t*>(kstat_data_lookup(k,const_cast<char*>(key)));
}
static QString model(kstat_t *k){
    for(auto name:{"brand","implementation"}){
        auto v=field(k,name);
        if(!v) continue;
        if(v->data_type==KSTAT_DATA_STRING) return QString::fromLocal8Bit(KSTAT_NAMED_STR_PTR(v));
        if(v->data_type==KSTAT_DATA_CHAR) return QString::fromLocal8Bit(v->value.c,strnlen(v->value.c,16));
    }
    return {};
}
struct Counters {quint64 busy,idle;};
#endif
void sampleCpu(Sample &s){
    auto count=sysconf(_SC_NPROCESSORS_ONLN);
    if(count>0) s.fields["Online CPUs"]=QString::number(count);
    s.fields["Instruction set"]=s.fields.value("Architecture","Unavailable");
    double loads[3];
    if(getloadavg(loads,3)==3)
        s.fields["Load · 1 / 5 / 15 min"]=QString("%1   %2   %3").arg(loads[0],0,'f',2).arg(loads[1],0,'f',2).arg(loads[2],0,'f',2);
    else s.warnings<<"Load averages unavailable";
#ifdef __sun
    static QMap<int,Counters> previous; // Only one collection runs at a time.
    QMap<int,Counters> current;
    std::unique_ptr<kstat_ctl_t,decltype(&kstat_close)> kc(kstat_open(),kstat_close);
    if(!kc){s.warnings<<QString("kstat_open: ")+strerror(errno);return;}
    quint64 busy=0,idle=0;
    QStringList readings;
    for(auto k=kc->kc_chain;k;k=k->ks_next){
        if(!strcmp(k->ks_module,"cpu_info") && !s.fields.contains("Processor")){
            if(kstat_read(kc.get(),k,nullptr)>=0){
                auto name=model(k);
                if(!name.isEmpty()) s.fields["Processor"]=name;
            }
        }
        if(strcmp(k->ks_module,"cpu") || strcmp(k->ks_name,"sys")) continue;
        if(kstat_read(kc.get(),k,nullptr)<0){s.warnings<<strerror(errno);continue;}
        auto u=field(k,"cpu_nsec_user"), b=field(k,"cpu_nsec_kernel"), i=field(k,"cpu_nsec_idle");
        if(!u || !b || !i || u->data_type!=KSTAT_DATA_UINT64 ||
           b->data_type!=KSTAT_DATA_UINT64 || i->data_type!=KSTAT_DATA_UINT64) continue;
        int id=k->ks_instance;
        Counters now{u->value.ui64+b->value.ui64,i->value.ui64};
        current.insert(id,now);
        if(!previous.contains(id)) continue;
        auto old=previous.value(id);
        if(now.busy<old.busy || now.idle<old.idle) continue;
        auto db=now.busy-old.busy, di=now.idle-old.idle;
        if(db+di==0) continue;
        busy+=db;
        idle+=di;
        readings<<QString("CPU %1    %2").arg(id).arg(percent(100.*db/(db+di)));
    }
    previous=current;
    if(current.isEmpty()) s.warnings<<"No readable cpu:sys nanosecond counters";
    else if(busy+idle){
        s.cpu=100.*busy/(busy+idle);
        s.fields["Logical CPU usage"]=readings.join("     ");
        if(readings.size()!=count) s.warnings<<"Partial CPU sample";
    } else s.fields["CPU"]="Collecting baseline…";
#endif
    if(s.cpu>=0) s.fields["CPU"]=percent(s.cpu);
    s.fields["Current CPU"]=s.fields.value("CPU","Unavailable");
}
