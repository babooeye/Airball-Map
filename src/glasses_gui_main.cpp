#include <QApplication>
#include <QHBoxLayout>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QTimer>
#include <QVBoxLayout>

class CornerRadar final : public QFrame {
public:
    using QFrame::QFrame;

    CornerRadar() {
        setFixedSize(292, 292);
        setStyleSheet("QFrame{background:rgba(8,20,32,238);border:1px solid #35516B;border-radius:16px;}");
        auto* timer = new QTimer(this);
        timer->setInterval(45);
        QObject::connect(timer, &QTimer::timeout, this, [this] {
            pingPhase_ = (pingPhase_ + 1) % 40;
            update();
        });
        timer->start();
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        QFrame::paintEvent(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRect area = rect().adjusted(12, 12, -12, -12);
        p.setPen(QPen(QColor("#1C3347"), 1));
        for (int x = area.left(); x < area.right(); x += 24) p.drawLine(x, area.top(), x, area.bottom());
        for (int y = area.top(); y < area.bottom(); y += 24) p.drawLine(area.left(), y, area.right(), y);

        const QPoint you(width() / 2, height() / 2 + 8);
        const int radius = 105;
        p.setPen(QPen(QColor("#31506A"), 1, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(you, 52, 52);
        p.drawEllipse(you, radius, radius);
        p.drawLine(you.x() - radius, you.y(), you.x() + radius, you.y());
        p.drawLine(you.x(), you.y() - radius, you.x(), you.y() + radius);

        const auto marker = [&p](QPoint point, QString glyph, QString label, QColor color) {
            p.setPen(QPen(color, 1.4));
            p.setBrush(QColor(color.red(), color.green(), color.blue(), 38));
            p.drawEllipse(point, 8, 8);
            p.setPen(color);
            QFont f = p.font(); f.setBold(true); f.setPointSize(7); p.setFont(f);
            p.drawText(QRect(point.x() - 7, point.y() - 7, 14, 14), Qt::AlignCenter, glyph);
            p.setPen(QColor("#D8E3EE"));
            f.setBold(false); p.setFont(f);
            p.drawText(point.x() - 20, point.y() + 19, label);
        };

        marker(QPoint(you.x() - 62, you.y() - 48), "C", "CAR", QColor("#D9B45B"));
        marker(QPoint(you.x() - 63, you.y() + 10), "D", "DUCK", QColor("#77C78A"));
        marker(QPoint(you.x() + 3, you.y() + 72), "J", "JERRY", QColor("#A998E8"));

        const QPoint drone(you.x() + 62, you.y() - 45);
        p.setPen(QPen(QColor(242, 138, 50, 125), 1, Qt::DashLine));
        p.drawLine(you, drone);
        for (int ring = 0; ring < 2; ++ring) {
            const int phase = (pingPhase_ + ring * 20) % 40;
            const qreal progress = static_cast<qreal>(phase) / 39.0;
            QColor ping(242, 138, 50, static_cast<int>(180 * (1.0 - progress)));
            p.setPen(QPen(ping, 2));
            p.setBrush(Qt::NoBrush);
            const int size = 9 + static_cast<int>(progress * 25);
            p.drawEllipse(drone, size, size);
        }
        p.setPen(QPen(QColor("#F28A32"), 2));
        p.setBrush(QColor("#F28A32"));
        p.drawEllipse(drone, 7, 7);
        p.setPen(QPen(QColor("#FFF2E5"), 1.5));
        p.drawLine(drone.x() - 11, drone.y(), drone.x() + 11, drone.y());
        p.drawLine(drone.x(), drone.y() - 11, drone.x(), drone.y() + 11);
        p.setPen(QColor("#F6A45D"));
        QFont f = p.font(); f.setBold(true); f.setPointSize(7); p.setFont(f);
        p.drawText(drone.x() - 28, drone.y() - 15, "DRONE");
        p.drawText(drone.x() - 30, drone.y() + 24, "SCAN");

        p.setPen(QPen(QColor("#63B5F5"), 2));
        p.setBrush(QColor("#123B5B"));
        p.drawEllipse(you, 9, 9);
        p.setPen(QColor("#EAF4FD"));
        p.drawText(QRect(you.x() - 16, you.y() + 13, 32, 13), Qt::AlignCenter, "YOU");

        p.setPen(QColor("#91A8BD"));
        QFont header = p.font(); header.setBold(true); header.setPointSize(8); p.setFont(header);
        p.drawText(QRect(12, 8, width() - 24, 14), Qt::AlignLeft, "NEARBY  /  PREVIEW");
    }

private:
    int pingPhase_{0};
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QMainWindow window;
    window.setWindowTitle("Airball-Map | Glasses Preview");
    window.resize(1000, 720);
    auto* root = new QWidget;
    root->setStyleSheet("QWidget{background:#07111B;color:#EAF1F8;} QLabel{background:transparent;}");
    auto* layout = new QVBoxLayout(root);
    layout->setContentsMargins(24, 20, 24, 24);
    auto* title = new QLabel("AIRBALL  /  FIELD VIEW");
    title->setStyleSheet("font-size:20px;font-weight:900;letter-spacing:2px;color:#F0F5FA;");
    layout->addWidget(title);
    auto* status = new QLabel("●  SIMULATED PREVIEW  •  NO LIVE DEVICES");
    status->setStyleSheet("color:#F3A24B;font-size:11px;font-weight:800;padding:12px 0;");
    layout->addWidget(status);

    auto* field = new QFrame;
    field->setMinimumSize(700, 500);
    field->setStyleSheet("QFrame{background:#091722;border:1px solid #24384B;border-radius:18px;}");
    auto* overlay = new QGridLayout(field);
    overlay->setContentsMargins(18, 18, 18, 18);
    auto* viewStatus = new QLabel("FIELD CAMERA FEED\nNOT CONNECTED");
    viewStatus->setAlignment(Qt::AlignCenter);
    viewStatus->setStyleSheet("color:#71869B;font-size:17px;font-weight:800;letter-spacing:1px;");
    overlay->addWidget(viewStatus, 0, 0, Qt::AlignCenter);
    auto* radar = new CornerRadar;
    overlay->addWidget(radar, 0, 0, Qt::AlignTop | Qt::AlignRight);

    auto* alert = new QFrame;
    alert->setStyleSheet(
        "QFrame{background:rgba(59,37,21,245);border:1px solid #C08038;border-radius:12px;}"
        "QLabel{background:transparent;}");
    auto* alertLayout = new QHBoxLayout(alert);
    alertLayout->setContentsMargins(14, 9, 14, 9);
    alertLayout->setSpacing(10);
    auto* warning = new QLabel("⚠");
    warning->setStyleSheet("color:#FFC15B;font-size:22px;font-weight:900;");
    alertLayout->addWidget(warning);
    auto* alertText = new QVBoxLayout;
    alertText->setSpacing(2);
    auto* alertTitle = new QLabel("DUSTIN APPROACHING");
    alertTitle->setStyleSheet("color:#FFF0D8;font-size:13px;font-weight:900;letter-spacing:1px;");
    alertText->addWidget(alertTitle);
    auto* alertAction = new QLabel("SEEK COVER  ·  SIMULATED ALERT");
    alertAction->setStyleSheet("color:#FFC15B;font-size:10px;font-weight:900;letter-spacing:1px;");
    alertText->addWidget(alertAction);
    alertLayout->addLayout(alertText, 1);
    auto* demoTag = new QLabel("DEMO");
    demoTag->setStyleSheet("color:#FFD99B;font-size:9px;font-weight:900;border:1px solid #8E5B2D;border-radius:6px;padding:5px;");
    alertLayout->addWidget(demoTag);
    overlay->addWidget(alert, 1, 0, Qt::AlignBottom);
    layout->addWidget(field, 1);

    auto* footer = new QLabel("The corner radar centers on you. The orange drone marker pulses while scanning. The alert above is an example only; live alerts require fresh, verified sensor data.");
    footer->setWordWrap(true);
    footer->setStyleSheet("color:#8498AD;font-size:12px;padding-top:12px;");
    layout->addWidget(footer);
    window.setCentralWidget(root);
    window.show();
    return app.exec();
}