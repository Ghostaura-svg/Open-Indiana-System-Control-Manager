#include "lab.h"
#include <cstdlib>
namespace lab {
Trace disk(int id,const Data &v){
    require(v.size()>1 && *max_element(v.begin(),v.end())<200,"Use a head and requests between 0 and 199.");
    Trace t;
    int head=v.front(),total=0;
    auto moveTo=[&](int dest,string why){
        int distance=abs(head-dest);
        total+=distance;
        t.add(head," -> ",dest,"    +",distance,"    ",why);
        head=dest;
        t.draw({head,total});
    };
    Data pending(v.begin()+1,v.end());
    t.add("Head ",head,"   requests ",show(pending));
    if(id<=15){
        while(!pending.empty()){
            auto pos=pending.begin();
            if(id==15) pos=min_element(pos,pending.end(),[&](int a,int b){return abs(a-head)<abs(b-head);});
            moveTo(*pos,"service");pending.erase(pos);
        }
    } else {
        sort(pending.begin(),pending.end());
        auto split=lower_bound(pending.begin(),pending.end(),head);
        for(auto it=split;it!=pending.end();++it) moveTo(*it,"service");
        pending.erase(split,pending.end());
        if(!pending.empty()){
            if(id<=17 && head!=199) moveTo(199,"edge");
            if(id==17) moveTo(0,"wrap");
            if(id==16 || id==18) reverse(pending.begin(),pending.end());
            bool wrap=id==19;
            for(int dest:pending){moveTo(dest,wrap?"wrap and service":"service");wrap=false;}
        }
    }
    t.add("Total movement ",total," tracks");
    return t;
}
}
