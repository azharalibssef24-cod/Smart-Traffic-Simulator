#include "intersection.h"
#include <QPainter>
#include <QJsonArray>
#include <algorithm>

namespace {
void drawVehicle(QPainter &p, qreal y, const QString &type) {
    const bool ambulance = type == "ambulance";
    const bool longVehicle = type == "bus" || type == "truck";
    const int width = type == "motorcycle" ? 15 : 36;
    const int height = longVehicle ? 34 : 25;
    const QRectF body(-48 - width / 2.0, y, width, height);
    p.setPen(Qt::NoPen);
    p.setBrush(ambulance ? QColor("#ffe4e6") : longVehicle ? QColor("#ffc857") : QColor("#69b7eb"));
    p.drawRoundedRect(body, 4, 4);
    p.setPen(QColor("#0c1925"));
    p.drawText(body, Qt::AlignCenter, ambulance ? QString("+") : type.left(1).toUpper());
}
}
Intersection::Intersection(QWidget *parent) : QWidget(parent) {
    setMinimumSize(520, 500);
    connect(&animation, &QTimer::timeout, this, [this] {
        if (elapsed.elapsed() >= duration) animation.stop();
        update();
    });
    elapsed.start();
}
void Intersection::setState(const QJsonObject &value, int milliseconds) {
    const bool finishing = value["event"].toString() == "completed" && animation.isActive();
    const auto previousCrossings = state["crossed"];
    const auto previousTypes = state["crossingTypes"];
    state = value;
    if (finishing) {
        state["crossed"] = previousCrossings;
        state["crossingTypes"] = previousTypes;
    } else {
        duration = milliseconds;
        elapsed.restart();
        animation.stop();
        for (const auto &id : state["crossed"].toArray())
            if (id.toInt()) { animation.start(16); break; }
    }
    update();
}
void Intersection::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#111d29"));
    const double scale = std::min(width(), height()) / 600.0;
    p.translate(width()/2.0, height()/2.0); p.scale(scale, scale);
    p.fillRect(QRectF(-85,-300,170,600), QColor("#344353"));
    p.fillRect(QRectF(-300,-85,600,170), QColor("#344353"));
    p.setPen(QPen(QColor("#bdc8d1"),2,Qt::DashLine));
    p.drawLine(0,-300,0,-90); p.drawLine(0,90,0,300);
    p.drawLine(-300,0,-90,0); p.drawLine(90,0,300,0);
    const QStringList names = {"NORTH", "SOUTH", "EAST", "WEST"};
    const int rotations[] = {0,180,90,270};
    auto queues = state["queues"].toArray();
    auto signalColors = state["signals"].toArray();
    auto crossed = state["crossed"].toArray();
    auto types = state["crossingTypes"].toArray();
    auto preview = state["queuePreview"].toArray();
    const QColor colors[] = {QColor("#f06472"),QColor("#ffc857"),QColor("#54d6a0")};
    double progress = std::min(1.0, elapsed.elapsed() / double(std::max(1,duration)));
    for (int i=0;i<4;++i) {
        p.save(); p.rotate(rotations[i]);
        p.setPen(QPen(Qt::white,4)); p.drawLine(-78,-94,-6,-94);
        p.setPen(Qt::NoPen); p.setBrush(QColor("#07111c"));
        p.drawRoundedRect(QRectF(-124,-130,26,70),8,8);
        int signal = signalColors.size()==4 ? signalColors[i].toInt() : 0;
        for(int lamp=0;lamp<3;++lamp) {
            p.setBrush(lamp==signal ? colors[lamp] : QColor("#293744"));
            p.drawEllipse(QPointF(-111,-116+lamp*21),7,7);
        }
        int count = queues.size()==4 ? queues[i].toInt() : 0;
        const QPointF label = QTransform().rotate(rotations[i]).map(QPointF(0, i < 2 ? -282 : -235));
        p.save();
        p.rotate(-rotations[i]);
        p.setPen(Qt::white);
        p.drawText(QRectF(label.x()-65,label.y()-12,130,24),Qt::AlignCenter,names[i]+"  "+QString::number(count));
        p.restore();
        const auto upcoming = preview.at(i).toArray();
        for (int car = 0; car < upcoming.size(); ++car) {
            const auto vehicle = upcoming.at(car).toObject();
            drawVehicle(p, -132 - car * 34, vehicle["type"].toString());
        }
        if(crossed.size()==4 && crossed[i].toInt()!=0 && progress<1) {
            drawVehicle(p, -118 + progress * 390, types.at(i).toString());
        }
        p.restore();
    }
    p.setPen(QColor("#c4d4e4"));
    p.drawText(QRectF(-80,-20,160,40),Qt::AlignCenter,"SMART TRAFFIC");
}
