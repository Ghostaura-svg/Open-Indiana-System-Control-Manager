#include "lab.h"
#include <functional>
namespace lab {
static Trace banker(const Data &v){
    require(v.size()==4 && v[0]<5,"Use process index 0..4 and three quantities.");
    vector<Data> alloc{{0,1,0},{2,0,0},{3,0,2},{2,1,1},{0,0,2}};
    vector<Data> need{{7,5,3},{3,2,2},{9,0,2},{2,2,2},{4,3,3}};
    Data work{3,3,2};
    int p=v.front();
    Trace t;
    for(int i=0;i<5;++i){
        t.add("P",i,"   allocation ",show(alloc[i]),"   maximum ",show(need[i]));
        for(int j=0;j<3;++j) need[i][j]-=alloc[i][j];
    }
    t.add("Available ",show(work),"   P",p," asks ",show(Data(v.begin()+1,v.end())));
    for(int j=0;j<3;++j){
        if(v[j+1]>need[p][j]){t.add("Reject: exceeds declared maximum.");return t;}
        if(v[j+1]>work[j]){t.add("Wait: resources unavailable.");return t;}
    }
    for(int j=0;j<3;++j){
        work[j]-=v[j+1];alloc[p][j]+=v[j+1];need[p][j]-=v[j+1];
    }
    t.add("Trial grant. Work ",show(work));
    Data done(5);
    string path;
    for(int step=0;step<5;++step){
        int k=-1;
        for(int i=0;i<5;++i)
            if(!done[i] && equal(need[i].begin(),need[i].end(),work.begin(),less_equal<int>())){k=i;break;}
        if(k<0){t.add("UNSAFE: no remaining claim fits. Roll back the trial grant.");return t;}
        done[k]=1;
        path+=" P"+to_string(k);
        for(int j=0;j<3;++j) work[j]+=alloc[k][j];
        t.add("P",k," need ",show(need[k])," fits. Finish and release -> ",show(work));
    }
    t.add("SAFE: grant. Completion order",path);
    return t;
}
Trace coordination(int id,const Data &v){
    Trace t;
    if(id==20){
        require(v.size()==3 && *max_element(v.begin(),v.end())<=3,"Use three owner IDs from 0 to 3.");
        for(int i=0;i<3;++i) t.add("P",i+1," holds R",i+1,v[i]?" and waits on R"+to_string(v[i]):" and can finish");
        for(int i=1;i<=3;++i){
            Data path;
            int p=i;
            while(p){
                auto repeat=find(path.begin(),path.end(),p);
                if(repeat!=path.end()){
                    Data cycle(repeat,path.end());cycle.push_back(p);
                    t.add("DEADLOCK: wait cycle ",show(cycle));
                    t.add("Recovery model: abort P",p," to break this cycle. No real signal sent.");
                    return t;
                }
                path.push_back(p);
                p=v[p-1];
            }
            t.add("Chain ",show(path)," ends at a runnable owner.");
        }
        t.add("No deadlock. Single-instance wait graph is acyclic.");
    } else if(id==21) return banker(v);
    else if(id==22){
        require(v.size()>=2 && v[0]>0 && v[0]<=12,"Use capacity 1..12 and at least one operation.");
        Data buffer;
        int serial=0,prod=0,cons=0;
        for(size_t i=1;i<v.size();++i){
            require(v[i]<=1,"Operations must be 1 or 0.");
            if(v[i]) ++prod; else ++cons;
            t.add(v[i]?"Producer requests empty permit":"Consumer requests full permit");
            while((prod && int(buffer.size())<v[0]) || (cons && !buffer.empty())){
                if(prod && int(buffer.size())<v[0]){
                    --prod;buffer.push_back(++serial);
                    t.add("  lock -> enqueue ",serial," -> unlock -> post full");
                } else {
                    --cons;t.add("  lock -> remove ",buffer.front()," -> unlock -> post empty");
                    buffer.erase(buffer.begin());
                }
            }
            t.add("Buffer ",show(buffer),"   empty=",v[0]-buffer.size()," full=",buffer.size(),"   blocked P=",prod," C=",cons);
            Data cells(buffer); cells.resize(v[0],-1); t.draw(cells);
        }
    } else if(id==23){
        deque<string> pending,active;
        int seq=0;
        for(int op:v){
            require(op<=2,"Choose 0, 1 or 2.");
            if(op){
                pending.push_back(string(op==1?"R":"W")+to_string(++seq));
                t.add("Arrival ",pending.back());
            } else if(!active.empty()){
                t.add("Release ",active.front());active.pop_front();
            } else t.add("Release ignored: idle");
            while(!pending.empty() && (active.empty() || (active.front()[0]=='R' && pending.front()[0]=='R'))){
                active.push_back(pending.front());pending.pop_front();
            }
            string a,b;
            for(auto &s:active) a+=" "+s;
            for(auto &s:pending) b+=" "+s;
            t.add("  Active:",a.empty()?" none":a,"   waiting:",b.empty()?" none":b);
        }
    } else {
        int n=v.front();
        require(v.size()==1 && n>=2 && n<=10,"Use 2..10 philosophers.");
        Data owner(n,-1);
        for(int i=0;i<n;++i){owner[i]=i;t.add("P",i," picks left fork ",i,"   owners ",show(owner));t.draw(owner,i);}
        for(int i=0;i<n;++i) t.add("P",i," waits for P",owner[(i+1)%n]);
        t.add("Circular wait. Restart with lower-numbered fork first.");
        fill(owner.begin(),owner.end(),-1);
        Data stage(n);
        int finished=0;
        while(finished<n){
            bool progress=false;
            for(int i=0;i<n;++i){
                int lo=min(i,(i+1)%n),hi=max(i,(i+1)%n);
                if(stage[i]==3) continue;
                if(stage[i]==2){
                    owner[lo]=owner[hi]=-1;++finished;
                    t.add("P",i," finishes and releases both forks.");
                } else {
                    int k=stage[i]?hi:lo;
                    if(owner[k]!=-1) continue;
                    owner[k]=i;
                    t.add("P",i," takes ",k,stage[i]?" and eats   ":"   ",show(owner));
                }
                t.draw(owner);
                ++stage[i];progress=true;
            }
            require(progress,"No progress in ordered acquisition");
        }
        t.add("All ",finished," finished. Resource ordering prevents a cycle.");
    }
    return t;
}
}
