#include "module.h"
#include <QFile>
#include <QTextStream>
#include <pwd.h>
#include <grp.h>
#include <sys/stat.h>
#include <cstring>
namespace Management {
Module accounts(){
    return {
        {"Accounts","internal",{"users"}},
        {"Groups and members","internal",{"groups"}},
        {"File permissions","internal",{"file"},Path},
        {"Access control list","/usr/bin/ls",{"-ldV"},Path}
    };
}
// Run in a separate process so NSS enumeration cannot interfere with the sampler.
QString inspect(const QString &mode,const QString &path,int &status){
    status=0;
    QString out;
    QTextStream stream(&out);
    if(mode=="file" && path.startsWith('/')){
        struct stat info{};
        if(lstat(QFile::encodeName(path).constData(),&info)){
            status=1;
            return QString::fromLocal8Bit(strerror(errno));
        }
        stream<<"Path    "<<path<<"\nMode    "<<QString::number(info.st_mode & 07777,8).rightJustified(4,'0')
              <<"\nUID     "<<info.st_uid;
        if(auto p=getpwuid(info.st_uid)) stream<<"   "<<QString::fromLocal8Bit(p->pw_name);
        stream<<"\nGID     "<<info.st_gid;
        if(auto g=getgrgid(info.st_gid)) stream<<"   "<<QString::fromLocal8Bit(g->gr_name);
        if(S_ISLNK(info.st_mode)) stream<<"\nSymbolic link · target not followed";
    } else if(mode=="users" || mode=="groups"){
        QMap<unsigned,QStringList> primary;
        if(mode=="users") stream<<"USER\tUID\tGID\tHOME\tSHELL\n";
        setpwent();
        while(auto p=getpwent()){
            auto name=QString::fromLocal8Bit(p->pw_name);
            primary[p->pw_gid]<<name;
            if(mode=="users") stream<<name<<'\t'<<p->pw_uid<<'\t'<<p->pw_gid<<'\t'
                <<QString::fromLocal8Bit(p->pw_dir)<<'\t'<<QString::fromLocal8Bit(p->pw_shell)<<'\n';
        }
        endpwent();
        if(mode=="groups"){
            stream<<"GROUP\tGID\tPRIMARY AND EXPLICIT MEMBERS\n";
            setgrent();
            while(auto g=getgrent()){
                auto members=primary.value(g->gr_gid);
                for(auto m=g->gr_mem;m && *m;++m) members<<QString::fromLocal8Bit(*m);
                members.removeDuplicates();
                stream<<QString::fromLocal8Bit(g->gr_name)<<'\t'<<g->gr_gid<<'\t'<<members.join(", ")<<'\n';
            }
            endgrent();
        }
    } else {status=1;return "Invalid inspection request";}
    stream.flush();
    return out;
}
}
