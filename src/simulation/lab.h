#pragma once
#include <algorithm>
#include <deque>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
namespace lab {
using namespace std;
using Data=vector<int>;
struct Lesson { string group,title,guide,example; };
struct Trace {
    vector<string> steps;
    struct Frame { int at; Data values; int focus; };
    vector<Frame> frames;
    void draw(const Data &values,int focus=-1){frames.push_back({int(steps.size()),values,focus});}
    template<class ...Args> void add(const Args&... args){
        ostringstream out;
        (out<<...<<args);
        steps.push_back(out.str());
    }
};
inline string show(const Data& v){
    string s="[";
    for(auto n:v) s+=(s.size()>1?" ":"")+(n<0?string("-"):to_string(n));
    return s+"]";
}
inline void require(bool ok,const string &why){
    if(!ok) throw invalid_argument(why);
}
const vector<Lesson>& lessons();
Trace run(int,const string&);
Trace cpu(int,const Data&);
Trace memory(int,const Data&);
Trace disk(int,const Data&);
Trace coordination(int,const Data&);
Trace native(int,const Data&);
}
