#pragma once
#include <functional>
#include "advanced/report.h"
#include <QProcess>
#include "system/sample.h"
#include <QWidget>
#include <QFutureWatcher>
#include <QTimer>
class QLabel;
class QVBoxLayout;
class QListWidget;
class QStackedWidget;
class Window : public QWidget {
    QFutureWatcher<Sample> worker;
    QTimer timer;
    QListWidget *nav;
    QStackedWidget *stack;
    QLabel *status,*notice;
    QMap<QString,QLabel*> values;
    QVBoxLayout *page(QString name,int icon);
    void rows(QVBoxLayout*,QStringList);
    void refresh();
    void closeEvent(QCloseEvent*) override;
    QVector<class Simulation*> models;
    std::function<void(const Monitor::Report&)> previewModel;
    QMap<int,class ManagementPage*> management;
    void preferences();
    void display(const Sample&);
    bool smoke;
    Sample latest;
    QString sampled;
    Monitor::Snapshot checks;
    Monitor::Limits limits;
    Monitor::Alerts events;
    Monitor::Report report;
    QFutureWatcher<Monitor::Snapshot> review;
    QFutureWatcher<Monitor::Reading> reader;
    QFutureWatcher<Monitor::Report> generator;
    QTimer inspectTimer;
    QProcess tracing;
    class QPlainTextEdit *security,*transitions;
    QLabel *banner,*active;
    void tracePage();
    void logsPage();
    void healthPages();
    void reportsPage();
    void checkSystem();
    void evaluate();
    class History *cpu;
    History *memory;
    class Tasks *tasks;
public:
    explicit Window(bool test);
};
