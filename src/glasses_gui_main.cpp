#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QVBoxLayout>

class GlassesMap final : public QFrame {
public:
    using QFrame::QFrame;
protected:
    void paintEvent(QPaintEvent* event) override {
        QFrame::paintEvent(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#1C3347"), 1));
        for (int x = 0; x < width(); x += 32) p.drawLine(x, 0, x, height());
        for (int y = 0; y < height(); y += 32) p.drawLine(0, y, width(), y);
        p.setPen(QPen(QColor("#31506A"), 1, Qt::DashLine));
        p.drawEllipse(rect().center(), 70, 70);
        p.drawEllipse(rect().center(), 140, 140);
        p.setPen(QColor("#E8EEF6"));
        QFont f = p.font(); f.setBold(true); f.setPointSize(16); p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, "WAITING FOR AIRBALL MAP FEED");
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QMainWindow window;
    window.setWindowTitle("Airball-Map | Glasses Preview");
    window.resize(1000, 720);
    auto* root = new QWidget;
    root->setStyleSheet("QWidget{background:#09131E;color:#EAF1F8;} QLabel{background:transparent;}");
    auto* layout = new QVBoxLayout(root);
    layout->setContentsMargins(24, 20, 24, 24);
    auto* title = new QLabel("AIRBALL  /  FIELD MINIMAP");
    title->setStyleSheet("font-size:20px;font-weight:900;letter-spacing:2px;color:#F0F5FA;");
    layout->addWidget(title);
    auto* status = new QLabel("●  DISCONNECTED  •  DEVELOPMENT PREVIEW");
    status->setStyleSheet("color:#F3A24B;font-size:11px;font-weight:800;padding:12px 0;");
    layout->addWidget(status);
    auto* map = new GlassesMap;
    map->setStyleSheet("background:#0B1926;border:1px solid #24384B;border-radius:16px;");
    layout->addWidget(map, 1);
    auto* footer = new QLabel("Map points, labels and position overlays will appear after an authenticated live feed is connected.");
    footer->setStyleSheet("color:#8498AD;font-size:12px;padding-top:12px;");
    layout->addWidget(footer);
    window.setCentralWidget(root);
    window.show();
    return app.exec();
}
