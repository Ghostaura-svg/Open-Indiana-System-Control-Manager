#pragma once
#include <QPainter>
#include <QVector>
#include <QWidget>
class History : public QWidget {
    QVector<double> points;
public:
    History(){
        setMinimumHeight(180);
        setToolTip("Most recent 90 samples · gaps indicate missing data");
    }
    void append(double value){
        points.append(value);
        if(points.size()>90) points.removeFirst();
        update();
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF box=rect().adjusted(55,16,-10,-30);
        for(int i=0;i<=100;i+=25){
            auto y=box.bottom()-box.height()*i/100;
            p.setPen(QColor("#536f88"));
            p.drawLine(QPointF(box.left(),y),QPointF(box.right(),y));
            p.drawText(3,int(y)+5,QString::number(i)+"%");
        }
        p.setPen(palette().windowText().color());
        p.drawText(55,height()-5,"Usage history   /   last 90 samples");
        p.setPen(QPen(QColor("#22badb"),2.5));
        QPointF last;
        for(int i=0;i<points.size();++i){
            if(points[i]<0) continue;
            QPointF pt(box.right()-(points.size()-1-i)*box.width()/89,
                       box.bottom()-box.height()*points[i]/100);
            if(i && points[i-1]>=0) p.drawLine(last,pt);
            p.drawPoint(pt);
            last=pt;
        }
    }
};
