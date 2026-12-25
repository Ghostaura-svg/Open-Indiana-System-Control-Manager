#include "ui/window.h"
#include "ui/management.h"
#include <QtWidgets>
#include <functional>

// Run on the GUI thread, using a separate temporary settings directory.
static bool until(std::function<bool()> done,int ms=15000){
    QElapsedTimer elapsed;
    elapsed.start();
    while(!done() && elapsed.elapsed()<ms){
        QCoreApplication::processEvents(QEventLoop::AllEvents,30);
        QThread::msleep(10);
    }
    return done();
}
#define REQUIRE(test) do { if(!(test)){qWarning()<<#test;return 1;} }while(false)
int exercise(){
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    QSettings::setPath(QSettings::NativeFormat,QSettings::UserScope,dir.path());
    Window w(false);
    w.show();
    auto nav=w.findChild<QListWidget*>();
    auto stack=w.findChild<QStackedWidget*>();
    REQUIRE(nav && stack && nav->count()==15);
    auto gotoPage=[&](QString name){
        auto matches=nav->findItems(name,Qt::MatchExactly);
        if(matches.size()!=1) return false;
        nav->setCurrentItem(matches.first());
        QCoreApplication::processEvents();
        return stack->currentIndex()==nav->currentRow();
    };
    REQUIRE(gotoPage("Alerts"));
    auto boxes=stack->currentWidget()->findChildren<QSpinBox*>();
    REQUIRE(boxes.size()==4);
    for(auto box:boxes) box->setValue(1);
    REQUIRE(until([&]{return w.findChild<QLabel*>("alert")->isVisible();}));
    REQUIRE(gotoPage("Settings"));
    auto interval=stack->currentWidget()->findChild<QSpinBox*>();
    REQUIRE(interval);
    interval->setValue(1);
    REQUIRE(QSettings().value("seconds").toInt()==1);
    auto toggle=stack->currentWidget()->findChild<QCheckBox*>();
    REQUIRE(toggle);
    toggle->setChecked(false);
    REQUIRE(!w.findChild<QLabel*>("alert")->isVisible());
    toggle->setChecked(true);
    for(int pass=0;pass<3;++pass){
        w.resize(pass==0?820:1150,pass==0?560:750);
        for(int i=0;i<nav->count();++i){
            nav->setCurrentRow(i);
            QCoreApplication::processEvents();
            REQUIRE(stack->currentIndex()==i && !w.grab().isNull());
            if(pass==2 && !qEnvironmentVariableIsEmpty("OICC_TEST_SHOTS"))
                w.grab().save(QDir(qEnvironmentVariable("OICC_TEST_SHOTS")).filePath(QString::number(i)+".png"));
        }
    }
    // The same live pages host all models, and send their traces to Reports.
    int covered=0;
    for(auto name:{"CPU","Memory","Storage","Processes"}){
        REQUIRE(gotoPage(name));
        auto host=stack->currentWidget();
        auto toggleModel=host->findChild<QPushButton*>("expandModel");
        auto method=host->findChild<QComboBox*>("algorithm");
        auto execute=host->findChild<QPushButton*>("modelRun");
        auto result=host->findChild<QPlainTextEdit*>("modelOutput");
        auto finish=host->findChild<QPushButton*>("modelEnd");
        auto send=host->findChild<QPushButton*>("modelReport");
        REQUIRE(toggleModel && method && execute && result && finish && send);
        toggleModel->click();
        REQUIRE(method->isVisible());
        for(int j=0;j<method->count();++j){
            method->setCurrentIndex(j);
            execute->click();
            REQUIRE(until([&]{return execute->isEnabled();}));
            finish->click();
            REQUIRE(send->isEnabled() && !result->toPlainText().isEmpty());
            ++covered;
            if(method->currentData().toInt()==3){
                REQUIRE(result->toPlainText().contains("Mean wait 5.00"));
                send->click();
                REQUIRE(nav->currentItem()->text()=="Reports");
                auto reportText=stack->currentWidget()->findChild<QPlainTextEdit*>();
                REQUIRE(reportText && reportText->toPlainText().contains("Round robin"));
                REQUIRE(gotoPage(name) && method->currentIndex()==j);
            }
            if(!qEnvironmentVariableIsEmpty("OICC_TEST_SHOTS") && (j==2 || j==0)){
                QCoreApplication::processEvents();
                w.grab().save(QDir(qEnvironmentVariable("OICC_TEST_SHOTS")).filePath(QString("integrated-%1.png").arg(method->currentData().toInt())));
            }
        }
        toggleModel->click();
        REQUIRE(!method->isVisible());
    }
    REQUIRE(covered==27);
    REQUIRE(gotoPage("Reports"));
    auto page=stack->currentWidget();
    auto category=page->findChild<QComboBox*>();
    auto preview=page->findChild<QPlainTextEdit*>();
    QPushButton *generate=nullptr;
    for(auto button:page->findChildren<QPushButton*>()) if(button->text()=="Generate") generate=button;
    REQUIRE(category && preview && generate && category->count()==8);
    for(int i=0;i<category->count();++i){
        category->setCurrentIndex(i);
        generate->click();
        REQUIRE(until([&]{return generate->isEnabled() && preview->toPlainText().contains(category->currentText());},35000));
    }
    REQUIRE(until([&]{
        for(auto widget:w.findChildren<QWidget*>()){
            auto panel=dynamic_cast<ManagementPage*>(widget);
            if(panel && panel->busy()) return false;
        }
        return true;
    },190000));
    return w.close()?0:1;
}
