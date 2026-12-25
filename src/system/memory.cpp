#include "sample.h"
#include <unistd.h>
#include <cstring>
#ifdef __sun
#include <sys/swap.h>
#endif
void sampleMemory(Sample &s){
    long total=sysconf(_SC_PHYS_PAGES), freePages=sysconf(_SC_AVPHYS_PAGES);
    double page=sysconf(_SC_PAGESIZE);
    if(page<=0){s.warnings<<"Invalid system page size";return;}
    if(total>0 && freePages>=0 && freePages<=total){
        s.memory=100.*(total-freePages)/total;
        s.fields["Physical memory"]=percent(s.memory)+" used   ·   "+gib(total*page)+" total   ·   "+gib(freePages*page)+" available";
        s.fields["Utilization"]=percent(s.memory);
        s.fields["Total RAM"]=gib(total*page);
        s.fields["Available pages"]=gib(freePages*page);
        s.fields["Used RAM"]=gib((total-freePages)*page);
    } else s.warnings<<"Physical page counts unavailable";
#ifdef __sun
    struct anoninfo a{};
    if(swapctl(SC_AINFO,&a)<0) s.warnings<<QString("swapctl: ")+strerror(errno);
    else {
        s.fields["Virtual swap capacity"]=gib(a.ani_max*page);
        s.fields["Allocated"]=gib((double(a.ani_max)-a.ani_free)*page);
        s.fields["Available for reservation"]=gib((double(a.ani_max)-a.ani_resv)*page);
    }
#endif
}
