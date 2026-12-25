#include "monitor.h"
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
namespace Monitor {
QStringList sources(){
    QStringList paths;
#ifdef __sun
    paths<<"/var/adm/messages"<<"/var/log/syslog"<<"/var/adm/loginlog";
    QDir dir("/var/svc/log");
    for(auto name:dir.entryList({"*.log"},QDir::Files|QDir::NoSymLinks,QDir::Name))
        paths<<dir.absoluteFilePath(name);
#endif
    paths<<QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/actions.log";
    return paths;
}
Reading tail(const QString &path){
    int fd=open(QFile::encodeName(path).constData(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0) return {{},QString::fromLocal8Bit(strerror(errno))};
    struct stat info{};
    if(fstat(fd,&info)!=0 || !S_ISREG(info.st_mode)){
        close(fd);
        return {{},"Only regular log files are supported"};
    }
    QFile file;
    if(!file.open(fd,QIODevice::ReadOnly,QFileDevice::AutoCloseHandle)){
        close(fd);
        return {{},file.errorString()};
    }
    constexpr qint64 cap=256*1024;
    if(info.st_size>cap && !file.seek(info.st_size-cap)) return {{},file.errorString()};
    auto data=file.read(cap);
    if(file.error()!=QFileDevice::NoError) return {{},file.errorString()};
    if(info.st_size>cap && data.contains('\n')) data.remove(0,data.indexOf('\n')+1);
    return {QString::fromLocal8Bit(data),{}};
}
QStringList select(const QString &text,const QString &needle,int severity){
    static const QRegularExpression error(R"(\b(err(or)?s?|fatal|crit(ical)?|panic|failed|failure|denied|alert|emerg)\b)",QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression warning(R"(\b(warn(ing)?|degraded|maintenance)\b)",QRegularExpression::CaseInsensitiveOption);
    QStringList result;
    for(const auto &line:text.split('\n')){
        if(line.isEmpty() || !line.contains(needle,Qt::CaseInsensitive)) continue;
        if(severity==1 && !error.match(line).hasMatch()) continue;
        if(severity==2 && !warning.match(line).hasMatch()) continue;
        result<<line;
    }
    return result;
}
}
