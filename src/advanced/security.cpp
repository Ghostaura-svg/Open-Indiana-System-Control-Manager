#include "monitor.h"
#include <QProcess>
#include <QDateTime>
#include <QRegularExpression>
#include <QFileInfo>
namespace Monitor {
#ifdef __sun
static Reading query(const QString &name,const QStringList &args){
    QProcess p;
    auto env=QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL","C");
    p.setProcessEnvironment(env);
    QString path="/usr/bin/"+name;
    if(!QFileInfo(path).isExecutable()) path="/usr/sbin/"+name;
    p.start(path,args);
    if(!p.waitForStarted(3000)) return {{},p.errorString()};
    if(!p.waitForFinished(8000)){
        p.kill();
        p.waitForFinished(1000);
        return {{},name+" timed out"};
    }
    if(p.exitStatus()!=QProcess::NormalExit || p.exitCode()){
        return {{},name+" failed · "+QString::fromLocal8Bit(p.readAllStandardError()).trimmed()};
    }
    return {QString::fromLocal8Bit(p.readAllStandardOutput()),{}};
}
#endif
Snapshot inspect(){
    Snapshot s;
#ifdef __sun
    s.services=query("svcs",{"-aH","-o","state,fmri"});
    s.ports=query("netstat",{"-an","-P","tcp"});
    s.log=tail("/var/adm/messages");
#else
    s.services.error=s.ports.error=s.log.error="Requires OpenIndiana";
#endif
    for(auto line:s.services.text.split('\n')){
        auto state=line.simplified().section(' ',0,0);
        if(state.startsWith("maintenance") || state.startsWith("degraded")) s.failed<<line.trimmed();
    }
    for(auto line:s.ports.text.split('\n'))
        if(line.simplified().endsWith(" LISTEN")) s.listeners<<line.simplified();
    QRegularExpression auth(R"(authentication failure|failed (login|password)|login incorrect|invalid user)",QRegularExpression::CaseInsensitiveOption);
    for(auto line:s.log.text.split('\n')) if(auth.match(line).hasMatch()) s.auth<<line;
    s.time=QDateTime::currentDateTime().toString(Qt::ISODate);
    return s;
}
static QStringList heavy(const Sample &s,const Limits &limits){
    QStringList result;
    for(auto &p:s.tasks) if(p.cpu>=limits.process)
        result<<QString("%1 · PID %2 · %3").arg(p.name).arg(p.pid).arg(percent(p.cpu));
    return result;
}
QString findings(const Sample &s,const Snapshot &snap,const Limits &limits){
    QStringList lines{"Last system checks  "+snap.time,
        "These are review signals. They do not establish compromise or external reachability."};
    auto section=[&](QString title,QStringList rows,QString error){
        lines<<""<<title;
        if(!error.isEmpty()) lines<<"Unavailable · "+error;
        else if(rows.isEmpty()) lines<<"No matches in the current sample";
        else lines<<rows;
    };
    section("High process CPU",heavy(s,limits),s.tasks.isEmpty()?"No visible process data":"");
    section("SMF maintenance or degraded",snap.failed,snap.services.error);
    section("Local TCP listeners",snap.listeners,snap.ports.error);
    section("Authentication keywords · recent messages",snap.auth.mid(qMax(0,int(snap.auth.size())-20)),snap.log.error);
    return lines.join("\n");
}
void Alerts::update(const Sample &s,const Snapshot &snap,const Limits &limits){
    auto apply=[&](QString key,bool valid,bool high,QString detail){
        if(!valid){active.remove(key);return;}
        bool old=active.contains(key);
        if(high) active[key]=detail;
        else active.remove(key);
        if(old==high) return;
        history.prepend(QDateTime::currentDateTime().toString(Qt::ISODate)+"   "+key+
                        (high?" · "+detail:" · cleared"));
        if(history.size()>200) history.removeLast();
    };
    apply("CPU",s.cpu>=0,s.cpu>=limits.cpu,percent(s.cpu));
    apply("RAM",s.memory>=0,s.memory>=limits.ram,percent(s.memory));
    apply("Root usage",s.disk>=0,s.disk>=limits.disk,percent(s.disk));
    auto hot=heavy(s,limits);
    apply("Process CPU",!s.tasks.isEmpty(),!hot.isEmpty(),hot.mid(0,4).join(", "));
    apply("SMF",!snap.time.isEmpty() && snap.services.error.isEmpty(),!snap.failed.isEmpty(),snap.failed.mid(0,4).join(", "));
}
}
namespace Monitor {
Reading inventory(bool storage){
#ifdef __sun
    if(storage) return query("zpool",{"list"});
    return query("netstat",{"-in"});
#else
    Q_UNUSED(storage)
    return {{},"Requires OpenIndiana"};
#endif
}
}
