#include "simulation/lab.h"
#include "management/module.h"
#include <cstdio>
#include <QApplication>
#include "ui/window.h"
int main(int argc,char **argv){
    // Reuse this binary for short-lived IPC workers and headless regression checks.
    if(argc>=3 && QByteArray(argv[1])=="--model"){
        try {
            std::string key=argv[2],input;
            if(key.empty() || key.size()>2 || key.find_first_not_of("0123456789")!=std::string::npos) return 2;
            int id=std::stoi(key);
            if(id<1 || id>int(lab::lessons().size())) return 2;
            if(argc==3) input=lab::lessons().at(id-1).example;
            for(int i=3;i<argc;++i) input+=std::string(argv[i])+" ";
            auto trace=lab::run(id,input);
            for(auto &line:trace.steps) std::cout<<line<<"\n";
            return 0;
        } catch(const std::exception &e){
            std::cerr<<e.what()<<"\n";
            return 1;
        }
    }
    if(argc>=3 && QByteArray(argv[1])=="--inspect"){
        QCoreApplication helper(argc,argv);
        int code=0;
        auto bytes=Management::inspect(helper.arguments().at(2),helper.arguments().value(3),code).toLocal8Bit();
        fwrite(bytes.constData(),1,bytes.size(),stdout);
        return code;
    }
    QApplication app(argc,argv);
    app.setOrganizationName("OICC");
    app.setApplicationVersion(OICC_VERSION);
    app.setApplicationName("OpenIndiana System Control Center");
    if(app.arguments().contains("--exercise")){
        extern int exercise();
        return exercise();
    }
    Window window(app.arguments().contains("--smoke"));
    window.show();
    return app.exec();
}
