#pragma once
#include <QMap>
#include <QStringList>
#include <QVector>
namespace Management {
enum Input { None, Service, Package, Path };
struct Operation {
    QString label, program;
    QStringList arguments;
    Input input=None;
    bool changes=false;
};
using Module=QVector<Operation>;
Module services();
Module storage();
Module network();
using Counters=QMap<QString,quint64>;
Counters counters(const QString &);
Module accounts();
Module packages();
QString executable(const QString&);
QString validate(const Operation&,const QString&);
QStringList arguments(const Operation&,const QString&,bool preview=false);
QString inspect(const QString &mode,const QString &path,int &status);
}
