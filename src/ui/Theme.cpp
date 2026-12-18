#include "ui/Theme.h"

#include <QGraphicsDropShadowEffect>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QWidget>

#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
}

namespace theme {

QString styleSheet()
{
    return QStringLiteral(R"(
* { font-family: "Plus Jakarta Sans"; }
QMainWindow, #rightPane { background: #F4F5F3; }
QToolTip { background: #171717; color: white; border: none; padding: 6px 8px; border-radius: 6px; }

#sidePanel { background: white; border-right: 1px solid #ECECEC; }
#brand { color: #047857; font-size: 20px; font-weight: 800; }
#location { color: #737373; font-size: 12px; }
#avatar { background: #FEF3C7; color: #B45309; border-radius: 20px; font-weight: 800; font-size: 13px; }
#title { color: #171717; font-size: 23px; font-weight: 800; }
#caption { color: #737373; font-size: 12px; }
#sectionLabel { color: #737373; font-size: 12px; font-weight: 600; }

QLineEdit#search {
  background: #F4F4F5; border: 2px solid transparent; border-radius: 16px;
  padding: 9px 10px; font-size: 14px; color: #171717;
  selection-background-color: #FDBA74;
}
QLineEdit#search:focus { background: white; border-color: #FB923C; }

QPushButton[chip="true"] {
  background: white; border: 1px solid #E5E5E5; border-radius: 15px;
  padding: 6px 13px; font-size: 12px; font-weight: 600; color: #525252;
}
QPushButton[chip="true"]:hover { border-color: #D4D4D4; }
QPushButton[chip="true"]:checked { background: #059669; border-color: #059669; color: white; }

QFrame#fieldSegment { background: #F4F4F5; border-radius: 17px; }
QPushButton[seg="field"] {
  background: transparent; border: none; border-radius: 13px; padding: 7px 10px;
  font-size: 12px; font-weight: 700; color: #737373;
}
QPushButton[seg="field"]:hover { color: #262626; }
QPushButton[seg="field"]:checked { background: white; color: #171717; }

QFrame#dirSegment { background: #FFF7ED; border-radius: 15px; }
QPushButton[seg="dir"] {
  background: transparent; border: none; border-radius: 11px; padding: 5px 12px;
  font-size: 12px; font-weight: 700; color: #C2410C;
}
QPushButton[seg="dir"]:checked { background: #F97316; color: white; }

QComboBox {
  background: white; border: 1px solid #E5E5E5; border-radius: 12px;
  padding: 6px 12px; font-size: 12px; font-weight: 600; color: #404040;
}
QComboBox:hover { border-color: #D4D4D4; }
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView {
  background: white; border: 1px solid #E5E5E5; border-radius: 10px; padding: 4px;
  selection-background-color: #FFF7ED; selection-color: #C2410C; outline: 0;
}

QListWidget#results { background: white; border: none; outline: 0; }
QListWidget#results::item, QListWidget#results::item:selected, QListWidget#results::item:hover { background: transparent; border: none; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 4px 2px; }
QScrollBar::handle:vertical { background: #D4D4D4; border-radius: 3px; min-height: 40px; }
QScrollBar::handle:vertical:hover { background: #A3A3A3; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical, QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { height: 0; background: none; }
QScrollBar:horizontal { height: 0; }

QPushButton#primary, QPushButton#navButton {
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #F97316, stop:1 #F59E0B);
  color: white; border: none; border-radius: 18px; padding: 9px 18px;
  font-size: 13px; font-weight: 800;
}
QPushButton#primary:hover, QPushButton#navButton:hover { background: #EA580C; }
QPushButton#primary:disabled { background: #FED7AA; }
QPushButton#navButton[active="true"] { background: #171717; }
QPushButton#secondary {
  background: white; color: #EA580C; border: 1.5px solid #FDBA74; border-radius: 18px;
  padding: 8px 16px; font-size: 13px; font-weight: 700;
}
QPushButton#secondary:hover { background: #FFF7ED; }
QPushButton#secondary:disabled { color: #D4D4D4; border-color: #E5E5E5; }
QPushButton#ghost {
  background: transparent; color: #525252; border: none; border-radius: 14px;
  padding: 7px 12px; font-size: 12px; font-weight: 700;
}
QPushButton#ghost:hover { background: #F4F4F5; }
QPushButton#ghost:disabled { color: #D4D4D4; }

QFrame#mapChip, QFrame#mapBanner, QFrame#mapControls, QFrame#mapCard { background: white; }
QFrame#mapChip { border-radius: 16px; }
QFrame#mapBanner { border-radius: 18px; }
QFrame#mapControls { border-radius: 16px; }
QFrame#mapCard { border-radius: 22px; }
#chipText { color: #404040; font-size: 12px; font-weight: 600; }
#bannerDistance { color: #171717; font-size: 21px; font-weight: 800; }
#bannerText { color: #737373; font-size: 12px; }
#turnBadge { background: #3B2412; border-radius: 21px; }
#cardTitle { color: #171717; font-size: 14px; font-weight: 800; }
#cardMeta { color: #737373; font-size: 12px; }
QToolButton#mapControl {
  background: transparent; border: none; color: #404040;
  font-size: 18px; font-weight: 700; min-width: 40px; min-height: 38px;
}
QToolButton#mapControl:hover { background: #F5F5F5; border-radius: 10px; }
QToolButton#mapControl:disabled { color: #D4D4D4; }
QToolButton#closeButton {
  background: transparent; border: none; color: #A3A3A3; font-size: 18px; border-radius: 14px;
  min-width: 28px; min-height: 28px;
}
QToolButton#closeButton:hover { background: #F4F4F5; color: #525252; }

QTabWidget#dsTabs::pane { border: none; background: white; border-top: 1px solid #EDEDED; }
QTabWidget#dsTabs > QTabBar { background: white; }
QTabBar::tab {
  background: white; color: #737373; border: none; border-bottom: 3px solid transparent;
  padding: 11px 16px; font-size: 12px; font-weight: 700;
}
QTabBar::tab:hover { color: #262626; }
QTabBar::tab:selected { color: #047857; border-bottom-color: #059669; }

QListWidget[panel="true"], QTreeWidget {
  background: #FAFAF9; border: 1px solid #EFEFEF; border-radius: 14px; padding: 6px;
  font-size: 12px; color: #262626; outline: 0;
}
QListWidget[panel="true"]::item, QTreeWidget::item { padding: 6px 8px; border-radius: 8px; }
QListWidget[panel="true"]::item:hover, QTreeWidget::item:hover { background: #F4F4F5; }
QListWidget[panel="true"]::item:selected, QTreeWidget::item:selected { background: #FFF7ED; color: #C2410C; }
#panelTitle { color: #171717; font-size: 15px; font-weight: 800; }
#panelBody { color: #525252; font-size: 12px; }
#algoBadge {
  background: #ECFDF5; color: #047857; border-radius: 10px; padding: 4px 10px;
  font-size: 11px; font-weight: 700;
}
QStatusBar { background: white; color: #525252; border-top: 1px solid #EDEDED; font-size: 12px; }
)");
}

static const QPixmap& sprite()
{
    static const QPixmap pm(QStringLiteral(":/food-sprite.png"));
    return pm;
}

QPixmap dish(int index, bool grayscale)
{
    static QHash<int, QPixmap> cache;
    const int key = index * 2 + (grayscale ? 1 : 0);
    auto it = cache.find(key);
    if (it != cache.end()) return *it;

    const QPixmap& sheet = sprite();
    const int cw = sheet.width() / 4;
    const int ch = sheet.height() / 3;
    QPixmap cell = sheet.copy((index % 4) * cw, (index / 4) * ch, cw, ch);
    if (grayscale) {
        QImage img = cell.toImage().convertToFormat(QImage::Format_Grayscale8);
        cell = QPixmap::fromImage(img);
    }
    cache.insert(key, cell);
    return cell;
}

QPixmap dishAvatar(int index, int size, bool grayscale)
{
    const qreal dpr = 2.0;
    QPixmap out(int(size * dpr), int(size * dpr));
    out.setDevicePixelRatio(dpr);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath clip;
    clip.addEllipse(QRectF(0, 0, size, size));
    p.setClipPath(clip);
    p.drawPixmap(QRectF(0, 0, size, size), dish(index, grayscale), QRectF(dish(index).rect()));
    p.setClipping(false);
    p.setPen(QPen(QColor(0xFFEDD5), 2));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QRectF(1, 1, size - 2, size - 2));
    return out;
}

void drawStar(QPainter& p, const QRectF& r, const QColor& color)
{
    QPainterPath path;
    const QPointF c = r.center();
    const double R = r.width() / 2.0;
    const double inner = R * 0.48;
    for (int i = 0; i < 10; ++i) {
        const double a = -kPi / 2 + i * kPi / 5;
        const double rad = (i % 2 == 0) ? R : inner;
        const QPointF pt(c.x() + rad * std::cos(a), c.y() + rad * std::sin(a));
        if (i == 0)
            path.moveTo(pt);
        else
            path.lineTo(pt);
    }
    path.closeSubpath();
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPath(path);
    p.restore();
}

void drawPin(QPainter& p, const QRectF& r, const QColor& color)
{
    p.save();
    QPen pen(color, 1.4);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const double w = r.width();
    QPainterPath path;
    const QPointF tip(r.center().x(), r.bottom());
    path.moveTo(tip);
    path.cubicTo(QPointF(r.left() - w * 0.05, r.top() + w * 0.55), QPointF(r.left() + w * 0.05, r.top()),
                 QPointF(r.center().x(), r.top()));
    path.cubicTo(QPointF(r.right() - w * 0.05, r.top()), QPointF(r.right() + w * 0.05, r.top() + w * 0.55), tip);
    p.drawPath(path);
    p.drawEllipse(QPointF(r.center().x(), r.top() + w * 0.42), w * 0.15, w * 0.15);
    p.restore();
}

void drawClock(QPainter& p, const QRectF& r, const QColor& color)
{
    p.save();
    QPen pen(color, 1.4);
    pen.setCapStyle(Qt::RoundCap);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const QRectF c = r.adjusted(0.7, 0.7, -0.7, -0.7);
    p.drawEllipse(c);
    const QPointF m = c.center();
    p.drawLine(m, QPointF(m.x(), c.top() + c.height() * 0.25));
    p.drawLine(m, QPointF(c.right() - c.width() * 0.28, m.y() + c.height() * 0.12));
    p.restore();
}

QIcon searchIcon()
{
    QPixmap pm(40, 40);
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(faint(), 2.0);
    pen.setCapStyle(Qt::RoundCap);
    p.setPen(pen);
    p.drawEllipse(QRectF(3.5, 3.5, 10, 10));
    p.drawLine(QPointF(12, 12), QPointF(16.5, 16.5));
    return QIcon(pm);
}

QIcon locateIcon()
{
    QPixmap pm(40, 40);
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    path.moveTo(17, 3);
    path.lineTo(3, 9);
    path.lineTo(9, 11.5);
    path.lineTo(11.5, 17);
    path.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x0284C7));
    p.drawPath(path);
    return QIcon(pm);
}

QPixmap logo(int size)
{
    const qreal dpr = 2.0;
    QPixmap pm(int(size * dpr), int(size * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(emerald());
    p.drawRoundedRect(QRectF(0, 0, size, size), size * 0.32, size * 0.32);

    // Fork and spoon glyph.
    const double s = size / 24.0;
    QPen pen(Qt::white, 1.9 * s);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawLine(QPointF(9 * s, 6 * s), QPointF(9 * s, 18 * s));
    QPainterPath fork;
    fork.moveTo(6.5 * s, 6 * s);
    fork.lineTo(6.5 * s, 10 * s);
    fork.quadTo(6.5 * s, 12 * s, 9 * s, 12 * s);
    fork.quadTo(11.5 * s, 12 * s, 11.5 * s, 10 * s);
    fork.lineTo(11.5 * s, 6 * s);
    p.drawPath(fork);
    p.drawLine(QPointF(16 * s, 12 * s), QPointF(16 * s, 18 * s));
    p.drawEllipse(QRectF(14 * s, 5.5 * s, 4 * s, 6.5 * s));
    return pm;
}

void addShadow(QWidget* w, int blur, int dy, int alpha)
{
    auto* effect = new QGraphicsDropShadowEffect(w);
    effect->setBlurRadius(blur);
    effect->setOffset(0, dy);
    effect->setColor(QColor(20, 40, 10, alpha));
    w->setGraphicsEffect(effect);
}

} // namespace theme
