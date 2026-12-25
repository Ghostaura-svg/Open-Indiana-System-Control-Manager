#include "lab.h"
namespace lab {
Trace cpu(int id,const Data& v){
    require(v.size()>=4 && v.size()%3==1 && v.size()<=31 && v[0]>0,"Use a positive quantum and 1..10 complete job triples.");
    struct Job {int arrival,burst,priority,left,finish=0,first=-1;};
    vector<Job> jobs;
    int total=0;
    Trace t;
    if(id==5) t.add("Strict foreground RR. Background FCFS pauses on foreground arrival.");
    else t.add(id==3?"RR puts arrivals ahead of the returning job.":"Non-preemptive dispatch. Ties use arrival then input order.");
    for(size_t i=1;i<v.size();i+=3){
        require(v[i+1]>0,"Burst must be positive.");
        jobs.push_back({v[i],v[i+1],v[i+2],v[i+1]});
        total+=v[i+1];
        t.add("P",jobs.size(),"   arrives ",v[i],"   burst ",v[i+1],"   priority ",v[i+2]);
    }
    require(total<=500,"Limit total burst to 500 ticks.");
    Data order(jobs.size());
    iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int a,int b){return jobs[a].arrival<jobs[b].arrival;});
    deque<int> ready;
    int now=0;
    size_t next=0;
    auto admit=[&]{while(next<order.size() && jobs[order[next]].arrival<=now) ready.push_back(order[next++]);};
    while(next<order.size() || !ready.empty()){
        admit();
        if(ready.empty()){
            t.add(now,"..",jobs[order[next]].arrival,"  idle");
            now=jobs[order[next]].arrival;
            admit();
        }
        auto rank=[&](int i){
            auto &j=jobs[i];
            if(id==2) return j.burst;
            if(id==4) return j.priority;
            if(id==5) return int(j.priority!=0);
            return 0;
        };
        auto pos=min_element(ready.begin(),ready.end(),[&](int a,int b){return rank(a)<rank(b);});
        int p=*pos;
        ready.erase(pos);
        auto &j=jobs[p];
        bool rr=id==3 || (id==5 && !j.priority);
        int span=rr?min(v[0],j.left):j.left;
        if(id==5 && !rr) for(size_t i=next;i<order.size();++i){
            auto &incoming=jobs[order[i]];
            if(!incoming.priority) span=min(span,incoming.arrival-now);
        }
        if(j.first<0) j.first=now;
        int start=now;
        now+=span;
        j.left-=span;
        admit();
        if(!j.left) j.finish=now;
        else if(rr) ready.push_back(p);
        else ready.push_front(p);
        string waiting;
        for(int q:ready) waiting+=" P"+to_string(q+1);
        t.add(start,"..",now,"  | P",p+1," |  remaining ",j.left,"  ready:",waiting.empty()?" empty":waiting);
        t.draw({start,now,p+1});
    }
    double wait=0,turn=0;
    t.add("Job     Finish    Turnaround    Wait    Response");
    for(size_t i=0;i<jobs.size();++i){
        auto &j=jobs[i];
        int a=j.finish-j.arrival,b=a-j.burst;
        turn+=a; wait+=b;
        t.add("P",i+1,setw(11),j.finish,setw(14),a,setw(8),b,setw(12),j.first-j.arrival);
    }
    t.add("Mean wait ",fixed,setprecision(2),wait/jobs.size(),"   mean turnaround ",turn/jobs.size());
    return t;
}
}
