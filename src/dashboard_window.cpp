#include "airball/dashboard_window.hpp"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QSizePolicy>
#include <QTimer>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

namespace {
QLabel* make_label(const QString& text, const QString& style = {}) {
    auto* result = new QLabel(text);
    result->setWordWrap(true);
    if (!style.isEmpty()) result->setStyleSheet(style);
    return result;
}

QFrame* make_card(const QString& icon, const QString& heading,
                  const QString& value, const QString& detail,
                  const QString& accent) {
    auto* frame = new QFrame;
    frame->setObjectName("statusCard");
    auto* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(9);

    auto* top = new QHBoxLayout;
    auto* glyph = make_label(icon, QString("color:%1;font-size:22px;font-weight:700;").arg(accent));
    glyph->setFixedWidth(34);
    top->addWidget(glyph);
    top->addWidget(make_label(heading, "color:#91A4B8;font-size:11px;font-weight:700;letter-spacing:1px;"));
    top->addStretch();
    layout->addLayout(top);
    layout->addWidget(make_label(value, "color:#F2F6FA;font-size:19px;font-weight:700;"));
    layout->addWidget(make_label(detail, "color:#8494A7;font-size:12px;"));
    return frame;
}


QFrame* make_alert_banner() {
    auto* frame = new QFrame;
    frame->setObjectName("alertBanner");
    frame->setStyleSheet(
        "QFrame#alertBanner{background:#352519;border:1px solid #B8752D;border-radius:13px;}"
        "QLabel{background:transparent;}");
    auto* layout = new QHBoxLayout(frame);
    layout->setContentsMargins(16, 11, 16, 11);
    layout->setSpacing(12);

    layout->addWidget(make_label("⚠", "color:#FFC15B;font-size:25px;font-weight:900;"));
    auto* message = new QVBoxLayout;
    message->setSpacing(3);
    message->addWidget(make_label("DUSTIN APPROACHING",
        "color:#FFF0D8;font-size:15px;font-weight:900;letter-spacing:1px;"));
    message->addWidget(make_label("SEEK COVER  ·  DEMO ALERT ONLY",
        "color:#FFC15B;font-size:11px;font-weight:800;letter-spacing:1px;"));
    layout->addLayout(message, 1);
    layout->addWidget(make_label("SIMULATED",
        "color:#FFD99B;background:#52351F;border:1px solid #8E5B2D;"
        "border-radius:8px;padding:7px 9px;font-size:9px;font-weight:900;"));
    return frame;
}

class MapPreview final : public QFrame {
public:
    explicit MapPreview(QWidget* parent = nullptr) : QFrame(parent) {
        setMinimumHeight(270);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setStyleSheet("QFrame{background:#0A1420;border:1px solid #223246;border-radius:16px;}");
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
        const QRect area = rect().adjusted(14, 14, -14, -14);
        p.setPen(QPen(QColor("#152538"), 1));
        for (int x = area.left(); x < area.right(); x += 28)
            p.drawLine(x, area.top(), x, area.bottom());
        for (int y = area.top(); y < area.bottom(); y += 28)
            p.drawLine(area.left(), y, area.right(), y);

        const QPoint you(width() / 2, height() / 2 + 9);
        const int radius = qMin(width(), height()) / 2 - 28;
        p.setPen(QPen(QColor("#30445B"), 1, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(you, radius / 2, radius / 2);
        p.drawEllipse(you, radius, radius);
        p.drawLine(you.x() - radius, you.y(), you.x() + radius, you.y());
        p.drawLine(you.x(), you.y() - radius, you.x(), you.y() + radius);

        QFont small = p.font();
        small.setPointSize(8);
        small.setBold(true);
        p.setFont(small);
        p.setPen(QColor("#7F93A9"));
        p.drawText(QRect(you.x() - 12, 8, 24, 16), Qt::AlignCenter, "N");

        // Sample nearby detections are deliberately illustrative until a live feed is connected.
        const auto objectMarker = [&p](const QPoint& point, const QString& glyph,
                                      const QString& name, const QColor& color) {
            p.setPen(QPen(color, 1.5));
            p.setBrush(QColor(color.red(), color.green(), color.blue(), 34));
            p.drawEllipse(point, 9, 9);
            p.setPen(color);
            QFont iconFont = p.font();
            iconFont.setBold(true);
            iconFont.setPointSize(8);
            p.setFont(iconFont);
            p.drawText(QRect(point.x() - 8, point.y() - 8, 16, 16),
                       Qt::AlignCenter, glyph);
            p.setPen(QColor("#D7E1EC"));
            QFont labelFont = p.font();
            labelFont.setPointSize(8);
            labelFont.setBold(false);
            p.setFont(labelFont);
            p.drawText(point.x() - 28, point.y() + 23, name);
        };

        objectMarker(QPoint(you.x() - radius * 0.62, you.y() - radius * 0.48),
                     "C", "CAR", QColor("#D9B45B"));
        objectMarker(QPoint(you.x() - radius * 0.62, you.y() + radius * 0.10),
                     "D", "DUCK", QColor("#77C78A"));
        objectMarker(QPoint(you.x() + radius * 0.03, you.y() + radius * 0.72),
                     "J", "JERRY", QColor("#A998E8"));

        // The drone is a separate orange marker. Expanding rings show its scan ping.
        const QPoint drone(you.x() + radius * 0.60, you.y() - radius * 0.42);
        p.setPen(QPen(QColor(242, 138, 50, 125), 1, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawLine(you, drone);
        for (int ring = 0; ring < 2; ++ring) {
            const int phase = (pingPhase_ + ring * 20) % 40;
            const qreal progress = static_cast<qreal>(phase) / 39.0;
            QColor ping(242, 138, 50, static_cast<int>(180 * (1.0 - progress)));
            p.setPen(QPen(ping, 2));
            p.drawEllipse(drone, 10 + static_cast<int>(progress * 27),
                          10 + static_cast<int>(progress * 27));
        }
        p.setPen(QPen(QColor("#F28A32"), 2));
        p.setBrush(QColor("#F28A32"));
        p.drawEllipse(drone, 8, 8);
        p.setPen(QPen(QColor("#FFF2E5"), 1.5));
        p.drawLine(drone.x() - 13, drone.y(), drone.x() + 13, drone.y());
        p.drawLine(drone.x(), drone.y() - 13, drone.x(), drone.y() + 13);
        p.setPen(QColor("#F6A45D"));
        QFont droneFont = p.font();
        droneFont.setBold(true);
        droneFont.setPointSize(8);
        p.setFont(droneFont);
        p.drawText(drone.x() - 38, drone.y() - 17, "DRONE");
        p.drawText(drone.x() - 38, drone.y() + 29, "SCANNING");

        p.setPen(QPen(QColor("#63B5F5"), 2));
        p.setBrush(QColor("#123B5B"));
        p.drawEllipse(you, 10, 10);
        p.setPen(QColor("#EAF4FD"));
        p.drawText(QRect(you.x() - 19, you.y() + 15, 38, 15),
                   Qt::AlignCenter, "YOU");

        p.setPen(QColor("#71859B"));
        QFont footer = p.font();
        footer.setPointSize(8);
        footer.setBold(false);
        p.setFont(footer);
        p.drawText(QRect(10, height() - 25, width() - 20, 16),
                   Qt::AlignCenter, "ILLUSTRATIVE RADAR  •  LIVE FEED NOT CONNECTED");
    }

private:
    int pingPhase_{0};
};

QFrame* make_section(const QString& title, QWidget* content) {
    auto* frame = new QFrame;
    frame->setObjectName("panel");
    auto* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(12);
    layout->addWidget(make_label(title, "color:#E8EEF6;font-size:14px;font-weight:700;"));
    layout->addWidget(content, 1);
    return frame;
}
} // namespace

DashboardWindow::DashboardWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Airball-Map | Dock Console");
    resize(1220, 820);
    setMinimumSize(980, 680);
    setStyleSheet(R"(
        QMainWindow, QWidget#root { background:#0B111A; color:#E8EEF6; }
        QFrame#sidebar { background:#101A27; border:1px solid #1D2B3B; border-radius:18px; }
        QFrame#panel, QFrame#statusCard { background:#111C29; border:1px solid #233448; border-radius:16px; }
        QLabel { background:transparent; }
    )");

    auto* root = new QWidget;
    root->setObjectName("root");
    auto* outer = new QHBoxLayout(root);
    outer->setContentsMargins(18, 18, 18, 18);
    outer->setSpacing(18);

    auto* sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(205);
    auto* side = new QVBoxLayout(sidebar);
    side->setContentsMargins(18, 22, 18, 18);
    side->setSpacing(18);
    side->addWidget(make_label("AIRBALL", "color:#F3F7FB;font-size:20px;font-weight:900;letter-spacing:2px;"));
    side->addWidget(make_label("MAP SYSTEM", "color:#F28A32;font-size:10px;font-weight:800;letter-spacing:2px;"));
    side->addSpacing(22);

    const QStringList nav = {
        "◫   Overview", "✈   Aircraft", "⌖   Mapping",
        "◉   Glasses", "⚙   System"
    };
    for (int i = 0; i < nav.size(); ++i) {
        const QString color = i == 0 ? "#F3A24B" : "#93A4B8";
        const QString weight = i == 0 ? "700" : "500";
        side->addWidget(make_label(nav[i],
            QString("color:%1;font-size:13px;font-weight:%2;padding:9px 4px;").arg(color, weight)));
    }
    side->addStretch();
    side->addWidget(make_label("DEVELOPMENT BUILD", "color:#F3A24B;font-size:10px;font-weight:800;letter-spacing:1px;"));
    side->addWidget(make_label("Hardware adapters are not connected.", "color:#7F91A5;font-size:11px;"));

    auto* main = new QWidget;
    auto* content = new QVBoxLayout(main);
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(16);

    auto* header = new QHBoxLayout;
    auto* titles = new QVBoxLayout;
    titles->addWidget(make_label("Dock overview", "color:#F1F5F9;font-size:25px;font-weight:800;"));
    titles->addWidget(make_label("One drone · person-centered radar · proximity awareness", "color:#8294A8;font-size:12px;"));
    header->addLayout(titles);
    header->addStretch();
    header->addWidget(make_label("●  SIMULATION / NO DEVICE",
        "color:#F3A24B;background:#2A2118;border:1px solid #68421F;border-radius:10px;padding:10px 12px;font-size:10px;font-weight:800;"));
    content->addLayout(header);

    auto* hero = new QFrame;
    hero->setObjectName("panel");
    auto* heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 20, 22, 20);
    auto* heroText = new QVBoxLayout;
    heroText->addWidget(make_label("SYSTEM STATUS", "color:#9AABBE;font-size:10px;font-weight:800;letter-spacing:2px;"));
    heroText->addWidget(make_label("STANDBY", "color:#F2F6FA;font-size:30px;font-weight:900;"));
    heroText->addWidget(make_label("Waiting for hardware configuration and verified device connections.", "color:#91A2B5;font-size:12px;"));
    heroLayout->addLayout(heroText, 1);
    auto* led = new QFrame;
    led->setFixedSize(190, 66);
    led->setStyleSheet("background:#0A1420;border:1px solid #26394D;border-radius:12px;");
    auto* ledLayout = new QHBoxLayout(led);
    ledLayout->setContentsMargins(14, 10, 14, 10);
    for (int i = 0; i < 4; ++i) {
        auto* dot = new QLabel("●");
        dot->setAlignment(Qt::AlignCenter);
        dot->setStyleSheet("color:#2587D8;font-size:20px;");
        ledLayout->addWidget(dot);
    }
    ledLayout->addWidget(make_label("BLUE / SOLID", "color:#8EA3B9;font-size:10px;font-weight:800;"));
    heroLayout->addWidget(led);
    content->addWidget(hero);
    content->addWidget(make_alert_banner());

    auto* grid = new QGridLayout;
    grid->setSpacing(12);
    grid->addWidget(make_card("✈", "AIRCRAFT", "Not connected",
        "Autopilot telemetry unavailable", "#F3A24B"), 0, 0);
    grid->addWidget(make_card("▱", "FOLDING DOCK", "Hardware pending",
        "Four panel sensors and locks not configured", "#E6B65A"), 0, 1);
    grid->addWidget(make_card("⌖", "MAPPER", "Offline",
        "LiDAR and thermal adapters not selected", "#62B9D1"), 0, 2);
    grid->addWidget(make_card("◉", "AR GLASSES", "Disconnected",
        "No glasses transport configured", "#9D91E8"), 0, 3);
    content->addLayout(grid);

    auto* lower = new QHBoxLayout;
    auto* map = new MapPreview;
    lower->addWidget(make_section("PERSON-CENTERED RADAR", map), 3);

    auto* sequenceContent = new QWidget;
    auto* sequence = new QVBoxLayout(sequenceContent);
    sequence->setContentsMargins(0, 0, 0, 0);
    sequence->setSpacing(10);
    const QStringList stages = {
        "01   Ground verification",
        "02   Open and lock four panels",
        "03   Autopilot preflight",
        "04   Drone launch and clearance",
        "05   Fold and lock dock",
        "06   Mapper + glasses ready"
    };
    for (const auto& stage : stages) {
        auto* row = new QHBoxLayout;
        row->addWidget(make_label("○", "color:#657A91;font-size:16px;"));
        row->addWidget(make_label(stage, "color:#9BAABD;font-size:11px;"));
        sequence->addLayout(row);
    }
    sequence->addStretch();
    sequence->addWidget(make_label("The sequence will unlock as hardware reports verified states.",
        "color:#71859B;font-size:10px;"));
    lower->addWidget(make_section("LAUNCH SEQUENCE", sequenceContent), 2);
    content->addLayout(lower, 1);

    outer->addWidget(sidebar);
    outer->addWidget(main, 1);
    setCentralWidget(root);
}
