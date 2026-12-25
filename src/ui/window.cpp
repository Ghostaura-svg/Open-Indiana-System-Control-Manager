#include "simulation.h"
#include "icons.h"
#include "management.h"
#include "tasks.h"
#include "history.h"
#include "window.h"
#include <QtConcurrent/QtConcurrentRun>
#include <QtWidgets>
QVBoxLayout *Window::page(QString name,int){
    nav->addItem(new QListWidgetItem(sectionIcon(name),name));
    auto area=new QScrollArea;
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    auto body=new QWidget;
    area->setWidget(body);
    stack->addWidget(area);
    auto layout=new QVBoxLayout(body);
    layout->setAlignment(Qt::AlignTop);
    layout->setSpacing(12);
    return layout;
}
void Window::rows(QVBoxLayout *layout,QStringList keys){
    auto form=new QFormLayout;
    form->setVerticalSpacing(13);
    form->setHorizontalSpacing(32);
    for(auto key:keys){
        auto value=new QLabel("Unavailable");
        value->setTextFormat(Qt::PlainText);
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        value->setObjectName("value");
        values[key]=value;
        form->addRow(key,value);
    }
    layout->addLayout(form);
}
Window::Window(bool test):smoke(test){
    setWindowTitle(qApp->applicationName());
    resize(qMin(1080, QGuiApplication::primaryScreen()->availableGeometry().width()-20),qMin(760,QGuiApplication::primaryScreen()->availableGeometry().height()-40));
    auto root=new QHBoxLayout(this);
    root->setContentsMargins(0,0,18,0);
    auto side=new QVBoxLayout;
    root->addLayout(side);
    auto brand=new QLabel("  OpenIndiana\n  Control Center");
    brand->setObjectName("brand");
    side->addWidget(brand);
    nav=new QListWidget;
    nav->setIconSize(QSize(18,18));
    nav->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setWindowIcon(sectionIcon("Overview"));
    nav->setFixedWidth(width()<920?185:222);
    side->addWidget(nav);
    auto main=new QVBoxLayout;
    main->setContentsMargins(14,20,0,16);
    root->addLayout(main,1);
    auto head=new QHBoxLayout;
    auto title=new QLabel;
    title->setObjectName("title");
    head->addWidget(title);
    head->addStretch();
    status=new QLabel;
    head->addWidget(status);
    auto button=new QPushButton(style()->standardIcon(QStyle::SP_BrowserReload),"Refresh");
    head->addWidget(button);
    main->addLayout(head);
    stack=new QStackedWidget;
    main->addWidget(stack,1);
    notice=new QLabel;
    notice->setWordWrap(true);
    notice->setTextFormat(Qt::PlainText);
    main->addWidget(notice);
    auto dashboard=page("Overview",QStyle::SP_ComputerIcon);
    auto embed=[this](QVBoxLayout *layout,int first,int last,QString caption){
        auto panel=new Simulation(first,last,caption);
        models.append(panel);
        layout->addWidget(panel);
        panel->sendReport=[this](const Monitor::Report &r){previewModel(r);};
    };
    rows(dashboard,{"CPU","Physical memory","Root filesystem","Processes","Operating system","Host","Architecture","Kernel","Uptime","User"});
    auto processor=page("CPU",QStyle::SP_DesktopIcon);
    embed(processor,1,5,"Simulate scheduling");
    rows(processor,{"Current CPU","Processor","Instruction set","Online CPUs","Load · 1 / 5 / 15 min"});
    processor->addWidget(cpu=new History);
    rows(processor,{"Logical CPU usage"});
    auto ram=page("Memory",QStyle::SP_DriveHDIcon);
    embed(ram,6,13,"Simulate memory");
    rows(ram,{"Utilization","Total RAM","Available pages","Used RAM"});
    ram->addWidget(memory=new History);
    rows(ram,{"Virtual swap capacity","Allocated","Available for reservation"});
    auto processesPage=page("Processes",QStyle::SP_FileDialogDetailedView);
    embed(processesPage,20,27,"Coordination && IPC");
    processesPage->addWidget(tasks=new Tasks);
    tasks->setMinimumHeight(400);
    auto add=[this,embed](QString name,int icon,Management::Module ops){
        auto layout=page(name,icon);
        if(name=="Storage") embed(layout,14,19,"Simulate disk I/O");
        auto panel=new ManagementPage(ops);
        layout->addWidget(panel);
        management.insert(nav->count()-1,panel);
    };
    add("Services",QStyle::SP_MediaPlay,Management::services());
    add("Storage",QStyle::SP_DriveHDIcon,Management::storage());
    add("Network",QStyle::SP_DriveNetIcon,Management::network());
    add("Users & permissions",QStyle::SP_DirHomeIcon,Management::accounts());
    add("IPS packages",QStyle::SP_FileDialogListView,Management::packages());
    tracePage();
    logsPage();
    healthPages();
    reportsPage();
    main->addWidget(banner=new QLabel);
    banner->setTextFormat(Qt::PlainText);
    banner->setWordWrap(true);
    banner->setObjectName("alert");
    banner->hide();
    connect(nav,&QListWidget::currentRowChanged,this,[this](int i){
        if(!smoke && management.contains(i)) management[i]->refresh();
    });
    connect(button,&QPushButton::clicked,this,[this]{
        auto panel=management.value(nav->currentRow());
        if(panel) panel->refresh();
    });
    connect(nav,&QListWidget::currentRowChanged,stack,&QStackedWidget::setCurrentIndex);
    connect(nav,&QListWidget::currentTextChanged,title,&QLabel::setText);
    nav->setCurrentRow(0);
    setStyleSheet(R"(
    QWidget {background:#111821;color:#aebed0;font-size:14px}
    #brand,#title {color:#edf7ff;font-size:21px;font-weight:bold;padding:14px}
    #brand,QListWidget {background:#192431;border:none}
    QListWidget::item {padding:9px 8px;border-left:3px solid transparent}
    QListWidget::item:selected {border-left:3px solid #61d4ef;background:#214560;color:#bdf2ff}
    QListWidget::item:hover,QPushButton:hover {background:#214560;color:#7ae4ff}
    #modelRun,#expandModel {background:#15546b;color:#c5f4ff;border-radius:4px}
    #expandModel:checked {background:#303e52}
    #comparison {color:#89e6cf;background:#163336;padding:6px}
    QProgressBar {background:#24394c;border:none}
    QProgressBar::chunk {background:#51d7bf}
    #alert {background:#412e19;color:#ffd694;padding:9px}
    QPlainTextEdit,QTreeWidget {background:#151f2b;border:1px solid #2a3b50;border-radius:5px;padding:6px}
    QPushButton:disabled {color:#708096}
    #value {color:#76dcf8;font-weight:bold;padding:6px;background:#192431}
    QPushButton,QComboBox,QSpinBox,QLineEdit,QHeaderView::section {background:#26364a;color:#edf7ff;padding:8px;border:0}
    )");
    connect(&worker,&QFutureWatcher<Sample>::finished,this,[this]{display(worker.result());});
    connect(button,&QPushButton::clicked,this,&Window::refresh);
    connect(&timer,&QTimer::timeout,this,&Window::refresh);
    preferences();
    timer.start();
    if(!smoke){checkSystem();inspectTimer.start(30000);}
    refresh();
}
void Window::refresh(){
    if(worker.isRunning()) return;
    status->setText("Reading…");
    worker.setFuture(QtConcurrent::run(collect));
}
void Window::display(const Sample &s){
    for(auto it=values.begin();it!=values.end();++it)
        it.value()->setText(s.fields.value(it.key(),"Unavailable"));
    status->setText("Updated  "+QTime::currentTime().toString());
    notice->setText(s.warnings.join("  ·  "));
    cpu->append(s.cpu);
    memory->append(s.memory);
    tasks->updateList(s.tasks);
    latest=s;
    for(auto panel:models) panel->sample(s);
    sampled=QDateTime::currentDateTime().toString(Qt::ISODate);
    evaluate();
    if(smoke){
#ifdef __sun
        static bool baseline=true;
        if(baseline){baseline=false;timer.stop();QTimer::singleShot(1200,this,&Window::refresh);return;}
        if(s.cpu<0 || s.cpu>100 || s.tasks.isEmpty() || !s.fields.contains("Virtual swap capacity") || !s.fields.contains("Operating system") || !s.fields.contains("Uptime")){
            qWarning()<<s.fields<<s.warnings; qApp->exit(2);return;
        }
#endif
        if(nav->count()!=15){qApp->exit(3);return;}
        for(int i=0;i<nav->count();++i){
            nav->setCurrentRow(i);
            if(stack->currentIndex()!=i || grab().isNull()){qApp->exit(4);return;}
        }
        if(!(s.memory>=0 && s.memory<=100)) qWarning()<<"Invalid physical memory percentage"<<s.memory;
        for(auto key:{"Online CPUs","Host","Root filesystem"})
            if(!s.fields.contains(key)) qWarning()<<"Missing reading"<<key;
        if(!s.warnings.isEmpty()) qWarning()<<s.warnings;
        qApp->exit(s.memory>=0 && s.memory<=100 && s.fields.contains("Online CPUs") && s.fields.contains("Host") && s.fields.contains("Root filesystem") ? 0:1);
    }
}
void Window::closeEvent(QCloseEvent *e){
    for(auto panel:models) if(panel->busy()){e->ignore();return;}
    for(auto panel:management){
        if(panel->modifying()){
            e->ignore();
            QMessageBox::warning(this,"System change in progress","Wait for the administrative command to finish before closing.");
            return;
        }
    }
    if(tracing.state()!=QProcess::NotRunning){tracing.kill();tracing.waitForFinished(1000);}
    QWidget::closeEvent(e);
}
