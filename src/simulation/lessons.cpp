#include "lab.h"
namespace lab {
const vector<Lesson>& lessons(){
    static const vector<Lesson> list=[]{
        vector<Lesson> v;
        for(auto name:{"FCFS","Shortest job first","Round robin","Priority","Multilevel queue"})
            v.push_back({"CPU",name,"Quantum, then arrival / burst / priority triples. Lower priority number wins. Priority 0 is interactive in MLQ.",
                "2  0 6 2  1 4 0  2 2 1  3 1 0"});
        for(auto name:{"FIFO","LRU","Optimal"})
            v.push_back({"Replacement",name,"Frame count followed by page references. A dash means an empty frame.","3  7 0 1 2 0 3 0 4 2 3 0 3 2"});
        v.push_back({"Translation","Paging","Page size in bytes, then logical addresses. Page table maps pages 0..3 to frames 5, 2, absent, 7.","1024  0 1027 2048 4095 4096"});
        v.push_back({"Translation","Segmentation","Segment / offset pairs. Each segment has its own base and exclusive size limit.","0 12  1 99  1 100  2 50  3 0"});
        for(auto name:{"First fit","Best fit","Worst fit"})
            v.push_back({"Allocation",name,"Five free holes in KiB, followed by allocation requests in KiB.","100 500 200 300 600  212 417 112 426"});
        for(auto name:{"FCFS","SSTF","SCAN","C-SCAN","LOOK","C-LOOK"})
            v.push_back({"Disk",name,"Initial head, then requests on tracks 0..199. Sweeps begin toward 199. Wraps count toward travel.","53  98 183 37 122 14 124 65 67"});
        v.push_back({"Deadlock","Detection","Three processes each hold one resource. Enter each requested owner (1..3), or 0 for none. Try 2 3 0.","2 3 1"});
        v.push_back({"Deadlock","Banker's algorithm","Process (0..4) then request A B C. Compare 1 1 0 2 with 4 3 3 0.","1 1 0 2"});
        v.push_back({"Synchronization","Producer / consumer","Capacity followed by operations. 1 produces, 0 consumes. A blocked operation waits for a permit.","2  1 1 1 0 0 0 0 1"});
        v.push_back({"Synchronization","Readers / writers","1 queues a reader, 2 queues a writer, 0 releases the oldest active user. Arrivals are served in order.","1 1 2 1 0 0 0 0"});
        v.push_back({"Synchronization","Dining philosophers","Number of philosophers around the table. Compare circular wait with ordered fork acquisition.","5"});
        v.push_back({"Live","Mutex and semaphore","Real threads. Enter the number of increments per thread. Requires POSIX semaphores.","10000"});
        v.push_back({"Live","Shared memory","A child changes a shared integer. Enter its initial value.","41"});
        v.push_back({"Live","Message queue","A child sends one integer to its parent using a private System V queue.","73"});
        return v;
    }();
    return list;
}
Trace run(int id,const string &input){
    require(id>=1 && id<=int(lessons().size()),"Unknown lesson");
    istringstream in(input);
    Data v;
    string token;
    while(in>>token){
        require(token.size()<=6 && token.find_first_not_of("0123456789")==string::npos,"Use whole numbers from 0 to 999999.");
        v.push_back(stoi(token));
        require(v.size()<=64,"Use at most 64 numbers.");
    }
    require(!v.empty(),"Enter a workload.");
    if(id<=5) return cpu(id,v);
    if(id<=13) return memory(id,v);
    if(id<=19) return disk(id,v);
    if(id<=24) return coordination(id,v);
    return native(id,v);
}
}
