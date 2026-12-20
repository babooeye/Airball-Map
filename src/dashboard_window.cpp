#include "airball/dashboard_window.hpp"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QSizePolicy>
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

class MapPreview final : public QFrame {
public:
    explicit MapPreview(QWidget* parent = nullptr) : QFrame(parent) {
        setMinimumHeight(270);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setStyleSheet("QFrame{background:#0A1420;border:1px solid #223246;border-radius:16px;}");
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        QFrame::paintEvent(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRect area = rect().adjusted(18, 18, -18, -18);
        p.setPen(QPen(QColor("#152538"), 1));
        for (int x = area.left(); x < area.right(); x += 28)
            p.drawLine(x, area.top(), x, area.bottom());
        for (int y = area.top(); y < area.bottom(); y += 28)
            p.drawLine(area.left(), y, area.right(), y);

        p.setPen(QPen(QColor("#30445B"), 1, Qt::DashLine));
        p.drawEllipse(QPoint(width()/2, height()/2), 54, 54);
        p.drawEllipse(QPoint(width()/2, height()/2), 104, 104);
        p.drawLine(width()/2 - 120, height()/2, width()/2 + 120, height()/2);
        p.drawLine(width()/2, height()/2 - 120, width()/2, height()/2 + 120);

        p.setPen(QColor("#E7EEF7"));
        QFont font = p.font();
        font.setBold(true);
        font.setPointSize(13);
        p.setFont(font);
        p.drawText(QRect(0, height()/2 - 22, width(), 28),
                   Qt::AlignCenter, "NO LIVE MAP FEED");
        p.setPen(QColor("#7F93A9"));
        font.setBold(false);
        font.setPointSize(10);
        p.setFont(font);
        p.drawText(QRect(0, height()/2 + 8, width(), 24),
                   Qt::AlignCenter, "Connect mapper and aircraft telemetry to populate this view");
    }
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
    titles->addWidget(make_label("Drone launch, sensor mapping and wearable status", "color:#8294A8;font-size:12px;"));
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
    lower->addWidget(make_section("LIVE MINIMAP", map), 3);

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
