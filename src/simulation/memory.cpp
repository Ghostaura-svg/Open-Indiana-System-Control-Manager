#include "lab.h"
namespace lab {
Trace memory(int id,const Data &v){
    Trace t;
    require(v.size()>=2,"Supply the parameters and at least one request.");
    if(id<=8){
        require(v[0]>=1 && v[0]<=10,"Use 1..10 frames.");
        Data frames(v[0],-1),age(v[0]);
        int faults=0;
        t.add(id==6?"Evict earliest insertion.":id==7?"Evict least recently used.":"Evict furthest future use. Requires the future trace.");
        for(size_t i=1;i<v.size();++i){
            auto hit=find(frames.begin(),frames.end(),v[i]);
            int slot=int(hit-frames.begin()),old=-1;
            if(hit==frames.end()){
                ++faults;
                slot=int(find(frames.begin(),frames.end(),-1)-frames.begin());
                if(slot==v[0]){
                    slot=int(min_element(age.begin(),age.end())-age.begin());
                    if(id==8){
                        size_t far=0;
                        for(int k=0;k<v[0];++k){
                            size_t j=i+1;
                            while(j<v.size() && v[j]!=frames[k]) ++j;
                            if(j>far){far=j;slot=k;}
                        }
                    }
                }
                old=frames[slot];
                frames[slot]=v[i];
                age[slot]=int(i);
            } else if(id==7) age[slot]=int(i);
            t.add("Page ",v[i],hit==frames.end()?"  FAULT  ":"  hit    ",show(frames),old<0?"":"   evict "+to_string(old));
            t.draw(frames,slot);
        }
        t.add("Faults ",faults,"   hits ",v.size()-1-faults);
    } else if(id==9){
        Data table{5,2,-1,7};
        require(v[0]>0,"Page size must be positive.");
        t.add("Page table ",show(table),"   page size ",v[0]);
        for(size_t i=1;i<v.size();++i){
            int page=v[i]/v[0],offset=v[i]%v[0];
            string outcome=page>=4?"outside address space":table[page]<0?"page fault":"physical "+to_string(table[page]*v[0]+offset);
            t.add(v[i],"  -> page ",page," + ",offset,"  -> ",outcome);
        }
    } else if(id==10){
        require(v.size()%2==0,"Use segment and offset pairs.");
        Data base{1000,4000,9000},size{500,100,256};
        t.add("Bases ",show(base),"   lengths ",show(size));
        for(size_t i=0;i<v.size();i+=2){
            int seg=v[i],offset=v[i+1];
            t.add("S",seg," + ",offset,"  -> ",seg>=3 || offset>=size[seg]?"bounds fault":"physical "+to_string(base[seg]+offset));
        }
    } else {
        require(v.size()>5 && *min_element(v.begin(),v.end())>0,"Enter five positive holes and at least one positive allocation.");
        Data holes(v.begin(),v.begin()+5);
        t.add("Initial holes ",show(holes)," KiB");
        t.draw(holes);
        for(size_t i=5;i<v.size();++i){
            int k=-1;
            for(int j=0;j<5;++j) if(holes[j]>=v[i] &&
                (k<0 || (id==12 && holes[j]<holes[k]) || (id==13 && holes[j]>holes[k]))) k=j;
            if(k<0) t.add(v[i]," KiB rejected: ",accumulate(holes.begin(),holes.end(),0)>=v[i]?"external fragmentation":"insufficient space");
            else {holes[k]-=v[i]; t.add(v[i]," KiB -> hole ",k+1,"   ",show(holes));}
            t.draw(holes,k);
        }
        t.add("Total free ",accumulate(holes.begin(),holes.end(),0)," KiB   largest hole ",*max_element(holes.begin(),holes.end())," KiB");
    }
    return t;
}
}
