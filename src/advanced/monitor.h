#pragma once
#include "system/sample.h"
#include <QSet>
namespace Monitor {
struct Reading {
    QString text,error;
};
struct Snapshot {
    Reading services,ports,log;
    QStringList failed,listeners,auth;
    QString time;
};
struct Limits {
    int cpu=90,ram=90,disk=90,process=75;
};
struct Alerts {
    QMap<QString,QString> active;
    QStringList history;
    void update(const Sample&,const Snapshot&,const Limits&);
};
QStringList profiles();
QString script(int index);
Reading tail(const QString&);
QStringList sources();
QStringList select(const QString&,const QString&,int severity);
Snapshot inspect();
QString findings(const Sample&,const Snapshot&,const Limits&);
}
