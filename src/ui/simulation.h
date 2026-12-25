#pragma once
#include "system/sample.h"
#include "advanced/report.h"
#include "simulation/diagram.h"
#include <QProcess>
#include <QTimer>
#include <functional>
class QLabel;
class QPushButton;
class QLineEdit;
class QComboBox;
class QPlainTextEdit;
class QProgressBar;

class Simulation final : public QWidget {
    int first,step=0;
    lab::Trace trace;
    Diagram *diagram;
    QLabel *live,*guide,*status,*summary;
    QPushButton *toggle,*run,*next,*back,*play,*end,*reset,*save;
    QLineEdit *input;
    QComboBox *algorithm;
    QPlainTextEdit *output;
    QProgressBar *progress;
    QTimer timer;
    QProcess worker;
    QWidget *body;
    QMap<QString,QString> workloads;
    QString workloadKey,reading,stamp;
    int id() const;
    int sizeOfTrace() const;
    void selectModel();
    void compute();
    void showStep(int);
    void pause();
    void setBusy(bool);
    void compare();
    void hideEvent(QHideEvent*) override;
public:
    std::function<void(const Monitor::Report&)> sendReport;
    Simulation(int from,int to,QString caption);
    void sample(const Sample&);
    bool busy() const {return worker.state()!=QProcess::NotRunning;}
};
