#pragma once
#include "management/module.h"
#include <QWidget>
#include <QProcess>
#include <QTimer>
#include <QElapsedTimer>
class QComboBox;
class QLineEdit;
class QPushButton;
class QLabel;
class QPlainTextEdit;
class Traffic;
class ManagementPage : public QWidget {
    Management::Module ops;
    QComboBox *choice;
    QLineEdit *target,*filter;
    QPushButton *run;
    QLabel *status;
    QPlainTextEdit *result;
    Traffic *chart;
    QProcess process;
    QTimer poll,timeout;
    QByteArray output;
    QString current;
    bool pending=false,writing=false,truncated=false,expired=false;
    void start(bool commit);
    void finish(bool ok,QString message);
    void render();
    void drain();
    void reset();
public:
    explicit ManagementPage(Management::Module);
    void refresh();
    bool busy() const {return pending;}
    bool modifying() const {return writing;}
};
