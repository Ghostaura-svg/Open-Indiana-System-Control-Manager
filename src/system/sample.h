#pragma once
#include "process/process.h"
#include <QStringList>
#include <QMap>
struct Sample {
    QMap<QString,QString> fields;
    QStringList warnings;
    QVector<Process> tasks;
    double cpu=-1, memory=-1, disk=-1;
};
inline QString percent(double n){
    return n<0 ? QStringLiteral("Unavailable") : QString::number(n,'f',1)+" %";
}
inline QString gib(double bytes){return QString::number(bytes/1073741824.,'f',2)+" GiB";}
Sample collect();
void sampleCpu(Sample&);
void sampleMemory(Sample&);
