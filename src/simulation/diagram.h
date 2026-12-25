#pragma once
#include <QWidget>
#include <QPainter>
#include "lab.h"
class Diagram final : public QWidget {
public:
    const lab::Trace &trace;
    int lesson=0,step=0;
    explicit Diagram(const lab::Trace &model):trace(model){setFixedHeight(94);}
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor("#101e2d"));
        p.setPen(QColor("#c7dfef"));
        int w=width()-28;
        int n=0;
        for(auto &f:trace.frames) if(f.at<=step) ++n;
        if(!n){p.drawText(rect(),Qt::AlignCenter,"Advance to the first state change");return;}
        auto &frame=trace.frames[n-1];
        if(lesson<=5){
            p.drawText(14,21,"CPU timeline   /   empty gaps are idle");
            int end=trace.frames.back().values[1];
            for(int i=0;i<n;++i){
                auto &v=trace.frames[i].values;
                int left=14+int(double(w)*v[0]/end),right=14+int(double(w)*v[1]/end);
                QRect box(left,31,qMax(1,right-left-1),32);
                p.fillRect(box,QColor::fromHsv((v[2]*51+128)%360,165,154));
                p.setPen(Qt::white);
                if(box.width()>24) p.drawText(box,Qt::AlignCenter,"P"+QString::number(v[2]));
                if(box.width()>33) p.drawText(left,81,QString::number(v[0]));
            }
            p.drawText(14,68,w,20,Qt::AlignRight,QString::number(end));
        } else if(lesson>=14 && lesson<=19){
            int head=frame.values[0];
            p.drawText(14,21,QString("Head %1     /     Travel %2 tracks").arg(head).arg(frame.values[1]));
            p.drawLine(14,51,w+14,51);
            for(int i=0;i<=199;i+=10) p.drawLine(14+w*i/199,47,14+w*i/199,55);
            p.drawText(14,79,"0");p.drawText(w-10,79,"199");
            p.setBrush(QColor("#48d8be"));
            p.drawEllipse(QPoint(14+w*head/199,51),8,8);
        } else {
            p.drawText(14,21,lesson==24?"Fork owners   /   philosopher IDs":lesson==22?"Bounded buffer   /   FIFO":
                            lesson<=8?"Page frames   /   highlighted access":"Free blocks   /   KiB");
            int count=int(frame.values.size());
            for(int i=0;i<count;++i){
                QRect box(14+i*w/count,34,w/count-4,42);
                p.fillRect(box,i==frame.focus?QColor("#146a70"):QColor("#263d54"));
                p.drawText(box,Qt::AlignCenter,frame.values[i]<0?QString("-"):QString::number(frame.values[i]));
            }
        }
    }
};
