#include "ui/window.h"
#include <QtWidgets>
void Window::preferences(){
    auto layout=page("Settings",QStyle::SP_FileDialogContentsView);
    auto form=new QFormLayout;
    form->setVerticalSpacing(18);
    layout->addLayout(form);
    auto theme=new QComboBox;
    theme->addItems({"Charcoal","Desktop theme"});
    auto interval=new QSpinBox;
    interval->setRange(1,60);
    interval->setSuffix(" seconds");
    auto startup=new QComboBox;
    for(int i=0;i<nav->count();++i) startup->addItem(nav->item(i)->text());
    auto notifications=new QCheckBox("Show sampling warnings and active alerts");
    form->addRow("Theme",theme);
    form->addRow("Refresh every",interval);
    form->addRow("Open at startup",startup);
    form->addRow("Notifications",notifications);
    auto about=new QLabel(qApp->applicationName()+"   ·   "+qApp->applicationVersion()+
                          "\nLive monitoring and interactive simulations\nOperating Systems course project   ·   C++17\nQt "+qVersion());
    about->setObjectName("value");
    layout->addWidget(about);
    QSettings config;
    theme->setCurrentIndex(config.value("desktop",false).toBool()?1:0);
    interval->setValue(config.value("seconds",3).toInt());
    startup->setCurrentText(config.value("page","Overview").toString());
    notifications->setChecked(config.value("warnings",true).toBool());
    nav->setCurrentRow(startup->currentIndex());
    const auto dark=styleSheet();
    if(theme->currentIndex()) setStyleSheet({});
    timer.setInterval(interval->value()*1000);
    notice->setVisible(notifications->isChecked());
    connect(theme,&QComboBox::currentTextChanged,this,[this,dark,theme]{
        QSettings().setValue("desktop",theme->currentIndex()==1);
        setStyleSheet(theme->currentIndex()?QString():dark);
    });
    connect(interval,qOverload<int>(&QSpinBox::valueChanged),this,[this](int seconds){
        QSettings().setValue("seconds",seconds);
        timer.setInterval(seconds*1000);
    });
    connect(startup,&QComboBox::currentTextChanged,this,[](QString name){
        QSettings().setValue("page",name);
    });
    connect(notifications,&QCheckBox::toggled,this,[this](bool checked){
        QSettings().setValue("warnings",checked);
        notice->setVisible(checked);
        evaluate();
    });
}
