#pragma once
#include "process/process.h"
#include <QWidget>
class QTreeWidget;
class QLineEdit;
class QComboBox;
class Tasks : public QWidget {
    QTreeWidget *table;
    QLineEdit *search;
    QComboBox *owner,*signalBox;
    QVector<Process> items;
    void filter();
    int selected();
    void details();
    void send();
public:
    Tasks();
    void updateList(const QVector<Process>&);
};
