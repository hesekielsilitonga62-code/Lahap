#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QString>

class QPainter;
class QRectF;
class QWidget;

namespace theme {

inline QColor emerald() { return QColor(0x059669); }
inline QColor emeraldDark() { return QColor(0x047857); }
inline QColor emeraldSoft() { return QColor(0xECFDF5); }
inline QColor orange() { return QColor(0xF97316); }
inline QColor orangeSoft() { return QColor(0xFFF7ED); }
inline QColor amber() { return QColor(0xF59E0B); }
inline QColor ink() { return QColor(0x171717); }
inline QColor muted() { return QColor(0x737373); }
inline QColor faint() { return QColor(0xA3A3A3); }
inline QColor line() { return QColor(0xEDEDED); }

QString styleSheet();

// Square 160px illustration of a dish from the bundled sprite.
QPixmap dish(int index, bool grayscale = false);
// Dish illustration cropped to a circle with a white ring.
QPixmap dishAvatar(int index, int size, bool grayscale = false);

void drawStar(QPainter& p, const QRectF& r, const QColor& color);
void drawPin(QPainter& p, const QRectF& r, const QColor& color);
void drawClock(QPainter& p, const QRectF& r, const QColor& color);

QIcon searchIcon();
QIcon locateIcon();
QPixmap logo(int size);

void addShadow(QWidget* w, int blur = 28, int dy = 8, int alpha = 55);

} // namespace theme
