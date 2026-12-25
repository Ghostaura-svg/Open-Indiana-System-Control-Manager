#pragma once
#include <QIcon>
#include <QPainter>
inline QIcon sectionIcon(const QString &name){
    QPixmap image(48,48);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(2,2);
    p.setPen(QPen(QColor("#409dbd"),1.75,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    auto line=[&](int x,int y,int a,int b){p.drawLine(x,y,a,b);};
    auto rect=[&](int x,int y,int w,int h){p.drawRoundedRect(x,y,w,h,1.5,1.5);};
    auto circle=[&](int x,int y,int r){p.drawEllipse(QPoint(x,y),r,r);};
    if(name=="Overview"){
        for(int x:{3,14}) for(int y:{3,14}) rect(x,y,7,7);
    } else if(name=="CPU"){
        rect(5,5,14,14);
        rect(9,9,6,6);
        for(int i:{8,12,16}){line(2,i,5,i);line(19,i,22,i);line(i,2,i,5);line(i,19,i,22);}
    } else if(name=="Memory"){
        rect(2,6,20,11);
        for(int i:{6,10,14,18}){line(i,10,i,13);line(i,17,i,20);}
    } else if(name=="Processes"){
        rect(3,3,18,18);
        line(8,16,8,12);line(12,16,12,7);line(16,16,16,10);
    } else if(name=="Services"){
        rect(3,3,18,7);rect(3,14,18,7);
        line(6,6,8,6);line(6,17,8,17);
    } else if(name=="Storage"){
        p.drawEllipse(3,3,18,6);
        line(3,6,3,18);line(21,6,21,18);
        for(int y:{9,15}) p.drawArc(3,y,18,6,180*16,180*16);
    } else if(name=="Network"){
        rect(8,2,8,6);rect(2,16,7,6);rect(15,16,7,6);
        line(12,8,12,12);line(5,12,19,12);line(5,12,5,16);line(19,12,19,16);
    } else if(name.startsWith("Users")){
        circle(12,7,4);p.drawArc(4,14,16,14,0,180*16);
    } else if(name=="IPS packages"){
        p.drawPolygon(QPolygon(QVector<QPoint>{{12,2},{21,7},{21,17},{12,22},{3,17},{3,7}}));
        line(3,7,12,12);line(21,7,12,12);line(12,12,12,22);
    } else if(name=="DTrace"){
        p.drawPolyline(QPolygon(QVector<QPoint>{{2,12},{6,12},{9,3},{14,21},{17,12},{22,12}}));
    } else if(name=="Security"){
        p.drawPolygon(QPolygon(QVector<QPoint>{{12,2},{21,6},{19,16},{12,22},{5,16},{3,6}}));
        line(8,12,11,15);line(11,15,16,9);
    } else if(name=="Alerts"){
        p.drawPolygon(QPolygon(QVector<QPoint>{{12,2},{22,20},{2,20}}));
        line(12,9,12,13);line(12,16,12,16);
    } else if(name=="Settings"){
        for(int y:{5,12,19}){
            int x=y==12?15:8;
            line(3,y,x-2,y);circle(x,y,2);line(x+2,y,21,y);
        }
    } else {
        rect(4,2,16,20);
        for(int y:{7,12,17}) line(8,y,(y==17 && name=="Reports")?12:16,y);
    }
    p.end();
    return QIcon(image);
}
