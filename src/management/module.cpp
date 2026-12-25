#include "module.h"
#include <QFileInfo>
#include <QRegularExpression>
namespace Management {
QString executable(const QString &path){
    if(QFileInfo(path).isExecutable()) return path;
    const QString other=(path.startsWith("/usr/bin/")?"/usr/sbin/":"/usr/bin/")+QFileInfo(path).fileName();
    return QFileInfo(other).isExecutable()?other:path;
}
QString validate(const Operation &op,const QString &target){
    if(op.input==None) return {};
    if(op.input==Path) return target.startsWith('/') ? QString() : "Enter an absolute path.";
    if(op.input==Service){
        static const QRegularExpression fmri(R"(^svc:/[A-Za-z0-9_][-A-Za-z0-9_.]*(/[-A-Za-z0-9_.]+)*:[-A-Za-z0-9_.]+$)");
        if(!fmri.match(target).hasMatch()) return "Select one exact service instance FMRI.";
        if(op.changes && (target.startsWith("svc:/milestone/") ||
            target.startsWith("svc:/system/") || target.startsWith("svc:/network/") ||
            target.startsWith("svc:/platform/") || target.startsWith("svc:/device/")))
            return "Protected service namespace. Manage this instance outside the Control Center.";
    }
    if(op.input==Package){
        static const QRegularExpression stem(R"(^[a-zA-Z0-9_][A-Za-z0-9_+.-]*(/[A-Za-z0-9_][A-Za-z0-9_+.-]*)*$)");
        if(!stem.match(target).hasMatch()) return "Enter an exact package stem without version, options or wildcards.";
    }
    return {};
}
QStringList arguments(const Operation &op,const QString &target,bool preview){
    auto args=op.arguments;
    if(!validate(op,target).isEmpty()) return {};
    if(op.input==Package && op.changes && preview) args<<"-n"<<"-v";
    if(op.input!=None) args<<(op.input==Package ? "pkg:/"+target : target);
    return args;
}
}
