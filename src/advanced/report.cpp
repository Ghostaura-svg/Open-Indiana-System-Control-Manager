#include "report.h"
#include <QDateTime>
#include <QSaveFile>
#include <QPdfWriter>
#include <QTextDocument>
#include <QFont>
namespace Monitor {
QStringList categories(){
    return {"System overview","CPU and memory","Processes","Storage","Network","Services","Security","Alert history"};
}
Report generate(int index,const Sample &s,const Snapshot &snap,const Limits &limits,const Alerts &alerts,const QString &sampleTime){
    Report r{categories().value(index),QDateTime::currentDateTime().toString(Qt::ISODate),{}};
    r.rows.append(QStringList{"Monitor sample",sampleTime});
    auto lines=[&](const QString &name,const QString &text){
        for(auto line:text.split('\n')) if(!line.isEmpty()) r.rows.append(QStringList{name,line});
    };
    auto reading=[&](QString name,Reading value){
        if(!value.error.isEmpty()) lines(name,"Unavailable · "+value.error);
        else lines(name,value.text.isEmpty()?QString("No records"):value.text);
    };
    if(index==4 || index==5 || index==6) lines("System checks",snap.time.isEmpty()?"Pending":snap.time);
    switch(index){
    case 0:
        for(auto it=s.fields.begin();it!=s.fields.end();++it) lines(it.key(),it.value());
        lines("Sampling warnings",s.warnings.join("\n"));
        break;
    case 1:
        for(auto key:{"Processor","Online CPUs","CPU","Logical CPU usage","Load · 1 / 5 / 15 min","Physical memory","Used RAM","Virtual swap capacity","Allocated","Available for reservation"})
            lines(key,s.fields.value(key,"Unavailable"));
        break;
    case 2:
        r.rows.append(QStringList{"PID","Parent","Name","User","CPU %","RSS KiB","State","Started"});
        for(auto &p:s.tasks) r.rows.append(QStringList{QString::number(p.pid),QString::number(p.parent),p.name,p.user,
            QString::number(p.cpu,'f',2),QString::number(p.rss),p.state,QDateTime::fromSecsSinceEpoch(p.seconds).toString(Qt::ISODate)});
        if(s.tasks.isEmpty()) lines("Processes","No visible process records");
        break;
    case 3:
        lines("Root filesystem",s.fields.value("Root filesystem","Unavailable"));
        reading("ZFS pools",inventory(true));
        break;
    case 4:
        reading("Interface statistics",inventory(false));
        reading("TCP",snap.ports);
        break;
    case 5: reading("SMF",snap.services);break;
    case 6: lines("Review",findings(s,snap,limits));break;
    case 7: lines("Transitions",alerts.history.isEmpty()?"No recorded transitions":alerts.history.join("\n"));break;
    }
    return r;
}
QString Report::plain() const {
    QString result="OpenIndiana System Control Center\n"+title+"    "+stamp+"\n\n";
    for(auto &row:rows) result+=row.join("    ")+"\n";
    return result;
}
static QString csv(QStringList row){
    for(auto &cell:row){
        auto t=cell.trimmed();
        if(!t.isEmpty() && QString("=+-@").contains(t.front())) cell.prepend(QChar(39));
        cell.replace("\"","\"\"");
        cell="\""+cell+"\"";
    }
    return row.join(',')+"\r\n";
}
QString Report::save(const QString &path,QString format) const {
    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly)) return file.errorString();
    if(!file.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner)) return "Cannot make export private";
    if(format=="pdf"){
        QPdfWriter pdf(&file);
        pdf.setTitle(title);
        pdf.setResolution(96);
        QTextDocument document;
        document.setDefaultFont(QFont("Monospace",9));
        document.setPlainText(plain());
        document.print(&pdf);
    } else {
        QString data;
        if(format=="csv"){
            data=csv({title,stamp});
            for(auto row:rows) data+=csv(row);
        } else if(format=="txt") data=plain();
        else return "Unsupported format";
        auto bytes=data.toUtf8();
        if(file.write(bytes)!=bytes.size()) return file.errorString();
    }
    if(file.size()<=0 || file.error()!=QFileDevice::NoError) return "Export could not be written";
    return file.commit()?QString():file.errorString();
}
}
