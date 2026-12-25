#include "management/module.h"
#include <QCoreApplication>
#include <QProcess>
#include <QFileInfo>
#include <QDebug>
using namespace Management;
#define CHECK(x) do {if(!(x)){qWarning()<<#x;return 1;}}while(false)
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    auto ops=MODULE();
    CHECK(!ops.isEmpty() && !ops.first().changes);
    for(auto op:ops){
        CHECK(!op.label.isEmpty());
        CHECK(op.program.startsWith("/") || op.program=="internal");
        if(op.changes) CHECK(op.input==Service || op.input==Package);
        if(op.input!=None){
            CHECK(!validate(op,"").isEmpty());
            CHECK(arguments(op,"-x").isEmpty());
        }
        if(op.input==Service){
            CHECK(validate(op,"svc:/application/test:default").isEmpty());
            CHECK(!validate(op,"svc:/application/*:default").isEmpty());
            if(op.changes) CHECK(!validate(op,"svc:/system/svc/restarter:default").isEmpty());
        }
        if(op.input==Package){
            CHECK(arguments(op,"library/qt").last()=="pkg:/library/qt");
            CHECK(arguments(op,"foo;bar").isEmpty());
            if(op.changes) CHECK(arguments(op,"library/qt",true).contains("-n"));
        }
#ifdef __sun
        if(op.program=="internal") continue;
        CHECK(QFileInfo(executable(op.program)).isExecutable());
        if(op.changes) CHECK(QFileInfo("/usr/bin/pfexec").isExecutable());
        if(op.input==None && !op.changes){
            QProcess process;
            process.start(executable(op.program),op.arguments);
            CHECK(process.waitForFinished(90000));
            if(process.exitCode()!=0) qWarning()<<op.label<<process.readAllStandardError();
            CHECK(process.exitStatus()==QProcess::NormalExit && process.exitCode()==0);
        }
#endif
    }
#ifdef CHECK_NETWORK
    CHECK(counters("invalid").isEmpty());
    CHECK(counters("link:0:net0:rbytes64 4294967297").value("link:0:net0:rbytes64")==4294967297ULL);
#endif
#ifdef CHECK_ACCOUNTS
    int code=0;
    CHECK(!inspect("users","",code).isEmpty() && !code);
    CHECK(!inspect("groups","",code).isEmpty() && !code);
    CHECK(inspect("file","/",code).contains("UID") && !code);
    inspect("file","/dev/null/invalid",code);
    CHECK(code!=0);
#endif
}
