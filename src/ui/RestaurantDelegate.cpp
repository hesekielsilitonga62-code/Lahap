#include "ui/RestaurantDelegate.h"

#include "ui/Theme.h"

#include <QPainter>
#include <QPainterPath>

RestaurantDelegate::RestaurantDelegate(const QVector<Restaurant>& restaurants, const CityGraph& city, QObject* parent)
    : QStyledItemDelegate(parent), m_restaurants(restaurants), m_city(city)
{
}

QSize RestaurantDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const Restaurant& r = m_restaurants[index.data(RestaurantRole).toInt()];
    return QSize(option.rect.width(), r.promo.isEmpty() ? 112 : 128);
}

void RestaurantDelegate::paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const int ri = index.data(RestaurantRole).toInt();
    const Restaurant& r = m_restaurants[ri];
    const double meters = m_city.routeMeters(ri);
    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = option.state & QStyle::State_MouseOver;

    p->save();
    p->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::TextAntialiasing);

    // Card
    const QRectF card = QRectF(option.rect).adjusted(16, 5, -16, -5);
    p->setPen(QPen(selected ? theme::orange() : (hovered ? QColor(0xE2E2E2) : QColor(0xF0F0F0)), selected ? 2 : 1));
    p->setBrush(selected ? theme::orangeSoft() : QColor(Qt::white));
    p->drawRoundedRect(card.adjusted(1, 1, -1, -1), 20, 20);

    // Illustration
    const double thumbSize = 84;
    const QRectF thumb(card.left() + 10, card.top() + 10, thumbSize, thumbSize);
    {
        p->save();
        QPainterPath clip;
        clip.addRoundedRect(thumb, 16, 16);
        p->setClipPath(clip);
        const QPixmap pm = theme::dish(r.sprite, !r.open);
        p->drawPixmap(thumb, pm, QRectF(pm.rect()));
        if (!r.open) {
            const QRectF tag(thumb.left() + 6, thumb.bottom() - 24, thumb.width() - 12, 18);
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(23, 23, 23, 195));
            p->drawRoundedRect(tag, 7, 7);
            QFont f = option.font;
            f.setPixelSize(10);
            f.setWeight(QFont::Bold);
            p->setFont(f);
            p->setPen(Qt::white);
            p->drawText(tag, Qt::AlignCenter, QStringLiteral("Tutup"));
        }
        p->restore();
    }

    const double x = thumb.right() + 14;
    const double w = card.right() - 14 - x;
    double y = card.top() + 12;

    // Name
    QFont nameFont = option.font;
    nameFont.setPixelSize(15);
    nameFont.setWeight(QFont::Bold);
    p->setFont(nameFont);
    p->setPen(theme::ink());
    p->drawText(QRectF(x, y, w, 20), Qt::AlignLeft | Qt::AlignVCenter,
                QFontMetrics(nameFont).elidedText(r.name, Qt::ElideRight, int(w)));
    y += 23;

    // Cuisine . price/orang
    QFont small = option.font;
    small.setPixelSize(12);
    QFont smallBold = small;
    smallBold.setWeight(QFont::Bold);
    const QFontMetrics sm(small);
    const QFontMetrics smb(smallBold);
    const bool priceSort = m_sortKey == SortKey::Price;
    const QString price = formatPrice(r.price);
    const QString perPerson = QStringLiteral("/orang");
    const QString dot = QStringLiteral("  \u2022  ");
    const double tailWidth = sm.horizontalAdvance(dot) + smb.horizontalAdvance(price) + sm.horizontalAdvance(perPerson);
    const QString cuisine = sm.elidedText(r.cuisine, Qt::ElideRight, int(qMax(30.0, w - tailWidth)));
    double cx = x;
    auto run = [&](const QString& text, const QFont& f, const QColor& color) {
        p->setFont(f);
        p->setPen(color);
        p->drawText(QRectF(cx, y, w, 18), Qt::AlignLeft | Qt::AlignVCenter, text);
        cx += QFontMetrics(f).horizontalAdvance(text);
    };
    run(cuisine, small, theme::muted());
    run(dot, small, QColor(0xD4D4D4));
    run(price, smallBold, priceSort ? theme::orange() : QColor(0x404040));
    run(perPerson, small, theme::muted());
    y += 24;

    // Rating, distance, ETA
    cx = x;
    theme::drawStar(*p, QRectF(cx, y + 3, 12, 12), theme::amber());
    cx += 16;
    run(QString::number(r.rating, 'f', 1), smallBold, theme::ink());
    run(QStringLiteral(" (%1)").arg(formatCount(r.reviews)), small, theme::faint());
    cx += 12;
    const bool distSort = m_sortKey == SortKey::Distance;
    theme::drawPin(*p, QRectF(cx, y + 2.5, 10, 13), distSort ? theme::orange() : theme::faint());
    cx += 15;
    run(formatDistance(meters), distSort ? smallBold : small, distSort ? theme::orange() : QColor(0x525252));
    cx += 12;
    theme::drawClock(*p, QRectF(cx, y + 3, 12, 12), theme::faint());
    cx += 16;
    run(QStringLiteral("%1 mnt").arg(etaMinutes(meters)), small, QColor(0x525252));
    y += 26;

    // Promo badge
    if (!r.promo.isEmpty()) {
        QFont badge = option.font;
        badge.setPixelSize(11);
        badge.setWeight(QFont::Bold);
        const double bw = QFontMetrics(badge).horizontalAdvance(r.promo) + 16;
        const QRectF pill(x, y, bw, 20);
        p->setPen(Qt::NoPen);
        p->setBrush(theme::emeraldSoft());
        p->drawRoundedRect(pill, 10, 10);
        p->setFont(badge);
        p->setPen(theme::emeraldDark());
        p->drawText(pill, Qt::AlignCenter, r.promo);
    }

    p->restore();
}
