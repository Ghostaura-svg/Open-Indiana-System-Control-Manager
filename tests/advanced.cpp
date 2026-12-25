#include "advanced/report.h"
#include "advanced/monitor.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDebug>
#include <QProcess>
#define CHECK(x) do { if(!(x)){qWarning()<<#x;return 1;} }while(false)
int main(int argc,char **argv){
    QApplication app(argc,argv);
    using namespace Monitor;
    auto mode=app.arguments().value(1);
    if(mode=="trace"){
        CHECK(script(-1).isEmpty() && script(profiles().size()).isEmpty());
        for(int i=0;i<profiles().size();++i){
            CHECK(script(i).contains("exit(0)") && script(i).contains("count()"));
#ifdef __sun
            QProcess p;
            p.start("/usr/sbin/dtrace",QStringList{"-e","-n",script(i)});
            if(!p.waitForFinished(10000) || p.exitCode() || p.exitStatus()!=QProcess::NormalExit){
                auto message=p.readAllStandardError();
                qWarning()<<p.errorString()<<message;
                auto reason=message.toLower();
                if(p.error()==QProcess::FailedToStart || reason.contains("privilege") || reason.contains("permission") || reason.contains("not permitted")) return 77;
                return 1;
            }
#endif
        }
    } else if(mode=="logs"){
        QTemporaryDir dir;
        QFile f(dir.filePath("test.log"));
        CHECK(f.open(QIODevice::WriteOnly));
        f.write(QByteArray(300000,'x')+"\nwarning: test\nerror: test\n");
        f.close();
        auto r=tail(f.fileName());
        CHECK(r.error.isEmpty() && r.text.size()<100);
        CHECK(Monitor::select(r.text,"TEST",1).size()==1 && Monitor::select(r.text,"warn",2).size()==1);
        CHECK(!tail(dir.path()).error.isEmpty() && !tail(dir.filePath("missing")).error.isEmpty());
        CHECK(f.link(dir.filePath("link")) && !tail(dir.filePath("link")).error.isEmpty());
    } else if(mode=="security"){
        auto snap=inspect();
        CHECK(!snap.time.isEmpty());
#ifdef __sun
        CHECK(snap.services.error.isEmpty() && snap.ports.error.isEmpty());
#else
        CHECK(!snap.ports.error.isEmpty());
#endif
    } else if(mode=="alerts"){
        Alerts alerts;
        Sample s;
        s.disk=95;
        alerts.update(s,{},{});
        alerts.update(s,{},{});
        CHECK(alerts.active.size()==1 && alerts.history.size()==1);
        s.disk=10;
        alerts.update(s,{},{});
        CHECK(alerts.active.isEmpty() && alerts.history.size()==2);
    } else if(mode=="reports"){
        QTemporaryDir dir;
        Report r{"Test","timestamp",{{"a,b","=\"a\""}}};
        for(auto ext:{"txt","csv","pdf"}){
            auto name=dir.filePath(QString("export.")+ext);
            CHECK(r.save(name,ext).isEmpty());
            QFile f(name);
            CHECK(f.open(QIODevice::ReadOnly));
            auto data=f.readAll();
            CHECK(!data.isEmpty() && !(f.permissions() & QFileDevice::ReadOther));
            if(QString(ext)=="pdf") CHECK(data.startsWith("%PDF-") && data.contains("%%EOF"));
            if(QString(ext)=="csv") CHECK(data.contains("\"a,b\"") && data.contains("'="));
        }
        CHECK(!r.save(dir.path(),"txt").isEmpty());
        CHECK(categories().size()==8);
        for(int i=0;i<categories().size();++i) CHECK(!generate(i,{},{},{},{},"").rows.isEmpty());
    } else return 1;
}
