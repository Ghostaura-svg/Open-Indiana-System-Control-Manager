#pragma once
#include "monitor.h"
namespace Monitor {
struct Report {
    QString title,stamp;
    QVector<QStringList> rows;
    QString plain() const;
    QString save(const QString &path,QString format) const;
};
QStringList categories();
Report generate(int index,const Sample&,const Snapshot&,const Limits&,const Alerts&,const QString &sampleTime);
Reading inventory(bool storage);
}
