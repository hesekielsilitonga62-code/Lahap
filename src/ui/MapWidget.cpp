#include "ui/MapWidget.h"

#include "ds/QuickSort.h"
#include "ui/Theme.h"

#include <QEasingCurve>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QWheelEvent>

#include <cmath>

namespace {

constexpr double kMinZoom = 1.0;
constexpr double kMaxZoom = 3.0;
constexpr double kPinRadius = 17.0;
constexpr double kPinLift = 25.0; // distance from the anchor point to the pin head centre

const QColor kGrass(0x8CC47B);
const QColor kGrassDot(0x7FB86E);
const QColor kPark(0x5E9F52);
const QColor kRoadEdge(0xDDB57A);
const QColor kRoadFill(0xF9E8C6);
const QColor kWater(0x7CC7EA);
const QColor kWaterEdge(0xBDE7F6);

// Small deterministic hash so the scenery stays identical between runs.
double noise(int a, int b)
{
    unsigned h = static_cast<unsigned>(a) * 374761393u + static_cast<unsigned>(b) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0;
}

QPainterPath riverPath()
{
    QPainterPath path(QPointF(520, -30));
    path.cubicTo(QPointF(540, 80), QPointF(640, 120), QPointF(660, 220));
    path.cubicTo(QPointF(680, 320), QPointF(760, 340), QPointF(830, 362));
    return path;
}

QPointF eventPos(QMouseEvent* e)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return e->position();
#else
    return e->localPos();
#endif
}

QPointF eventPos(QWheelEvent* e)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return e->position();
#else
    return e->posF();
#endif
}

} // namespace

MapWidget::MapWidget(const QVector<Restaurant>& restaurants, const CityGraph& city, QWidget* parent)
    : QWidget(parent), m_restaurants(restaurants), m_city(city)
{
    setMinimumSize(420, 320);
    setMouseTracking(true);
    setCursor(Qt::OpenHandCursor);

    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(480);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);

    // Drives the marching route dashes and the pulse around the user dot.
    m_ticker = new QTimer(this);
    m_ticker->setInterval(40);
    connect(m_ticker, &QTimer::timeout, this, [this] {
        m_phase = std::fmod(m_phase + 0.025, 1.0);
        update();
    });
    m_ticker->start();

    buildScenery();
    buildOverlay();
    updateOverlay();
}

// ---------------------------------------------------------------- scenery

void MapWidget::buildScenery()
{
    const ds::Graph& g = m_city.graph();
    const QColor blockColors[3] = {QColor(0xF6E6C8), QColor(0xF2D7B0), QColor(0xF8EDD8)};

    for (int r = 0; r + 1 < CityGraph::kRows; ++r) {
        for (int c = 0; c + 1 < CityGraph::kCols; ++c) {
            const QPointF tl = g.position(m_city.junction(r, c));
            const QPointF tr = g.position(m_city.junction(r, c + 1));
            const QPointF bl = g.position(m_city.junction(r + 1, c));
            const QPointF br = g.position(m_city.junction(r + 1, c + 1));
            const QRectF cell(QPointF(qMax(tl.x(), bl.x()) + 18, qMax(tl.y(), tr.y()) + 18),
                              QPointF(qMin(tr.x(), br.x()) - 18, qMin(bl.y(), br.y()) - 18));

            const bool park = (r == 0 && c == 0) || (r == 2 && c == 1) || (r == 3 && c == 4) || (r == 1 && c == 5);
            if (park) {
                m_parks.append(cell);
                for (int t = 0; t < 7; ++t) {
                    const double tx = cell.left() + 12 + noise(r * 10 + c, t) * (cell.width() - 24);
                    const double ty = cell.top() + 12 + noise(t, r * 10 + c + 99) * (cell.height() - 24);
                    m_trees.append({QPointF(tx, ty), 8 + noise(t, c) * 7});
                }
                continue;
            }

            // Split remaining cells into a 2x2 grid of buildings; skipped lots get trees.
            const double gap = 10;
            const double bw = (cell.width() - gap) / 2;
            const double bh = (cell.height() - gap) / 2;
            for (int i = 0; i < 4; ++i) {
                const QRectF lot(cell.left() + (i % 2) * (bw + gap), cell.top() + (i / 2) * (bh + gap), bw, bh);
                if (noise(r * 7 + c, i) < 0.22) {
                    m_trees.append({lot.center(), qMin(lot.width(), lot.height()) * 0.32});
                    continue;
                }
                m_blocks.append({lot, blockColors[int(noise(c, r * 5 + i) * 3) % 3]});
            }
        }
    }
}

void MapWidget::buildOverlay()
{
    // Top-left chip: result count, replaced by the navigation banner.
    m_chip = new QFrame(this);
    m_chip->setObjectName(QStringLiteral("mapChip"));
    auto* chipLayout = new QHBoxLayout(m_chip);
    chipLayout->setContentsMargins(14, 9, 16, 9);
    m_chipText = new QLabel(m_chip);
    m_chipText->setObjectName(QStringLiteral("chipText"));
    chipLayout->addWidget(m_chipText);
    theme::addShadow(m_chip, 24, 6, 50);

    m_banner = new QFrame(this);
    m_banner->setObjectName(QStringLiteral("mapBanner"));
    auto* bannerLayout = new QHBoxLayout(m_banner);
    bannerLayout->setContentsMargins(16, 10, 10, 10);
    auto* bannerTextCol = new QVBoxLayout();
    bannerTextCol->setSpacing(0);
    m_bannerDistance = new QLabel(m_banner);
    m_bannerDistance->setObjectName(QStringLiteral("bannerDistance"));
    m_bannerText = new QLabel(m_banner);
    m_bannerText->setObjectName(QStringLiteral("bannerText"));
    bannerTextCol->addWidget(m_bannerDistance);
    bannerTextCol->addWidget(m_bannerText);
    bannerLayout->addLayout(bannerTextCol, 1);
    auto* turn = new QLabel(QStringLiteral("\u21B1"), m_banner);
    turn->setObjectName(QStringLiteral("turnBadge"));
    turn->setFixedSize(42, 42);
    turn->setAlignment(Qt::AlignCenter);
    turn->setStyleSheet(QStringLiteral("color: white; font-size: 20px; font-weight: 800;"));
    bannerLayout->addWidget(turn);
    theme::addShadow(m_banner, 28, 8, 60);
    m_banner->hide();

    // Zoom controls.
    m_controls = new QFrame(this);
    m_controls->setObjectName(QStringLiteral("mapControls"));
    auto* controlsLayout = new QVBoxLayout(m_controls);
    controlsLayout->setContentsMargins(4, 4, 4, 4);
    controlsLayout->setSpacing(2);
    auto makeControl = [this](const QString& text, const QString& tip) {
        auto* b = new QToolButton(m_controls);
        b->setObjectName(QStringLiteral("mapControl"));
        b->setText(text);
        b->setToolTip(tip);
        b->setCursor(Qt::PointingHandCursor);
        return b;
    };
    m_zoomIn = makeControl(QStringLiteral("+"), QStringLiteral("Perbesar peta"));
    m_zoomOut = makeControl(QStringLiteral("\u2212"), QStringLiteral("Perkecil peta"));
    auto* locate = makeControl(QString(), QStringLiteral("Kembali ke lokasi saya"));
    locate->setIcon(theme::locateIcon());
    locate->setIconSize(QSize(18, 18));
    controlsLayout->addWidget(m_zoomIn);
    controlsLayout->addWidget(m_zoomOut);
    controlsLayout->addWidget(locate);
    theme::addShadow(m_controls, 24, 6, 50);
    connect(m_zoomIn, &QToolButton::clicked, this, [this] {
        animateTo(qMin(kMaxZoom, m_zoom + 0.35), m_center);
    });
    connect(m_zoomOut, &QToolButton::clicked, this, [this] {
        animateTo(qMax(kMinZoom, m_zoom - 0.35), m_center);
    });
    connect(locate, &QToolButton::clicked, this, [this] {
        emit closeRequested();
        animateTo(1.4, userLocation());
    });

    // Selected restaurant card.
    m_card = new QFrame(this);
    m_card->setObjectName(QStringLiteral("mapCard"));
    auto* cardLayout = new QHBoxLayout(m_card);
    cardLayout->setContentsMargins(12, 12, 12, 12);
    cardLayout->setSpacing(12);
    m_cardThumb = new QLabel(m_card);
    m_cardThumb->setFixedSize(50, 50);
    cardLayout->addWidget(m_cardThumb);
    auto* cardText = new QVBoxLayout();
    cardText->setSpacing(2);
    m_cardTitle = new QLabel(m_card);
    m_cardTitle->setObjectName(QStringLiteral("cardTitle"));
    m_cardMeta = new QLabel(m_card);
    m_cardMeta->setObjectName(QStringLiteral("cardMeta"));
    m_cardMeta->setTextFormat(Qt::RichText);
    cardText->addWidget(m_cardTitle);
    cardText->addWidget(m_cardMeta);
    cardLayout->addLayout(cardText, 1);
    m_orderButton = new QPushButton(QStringLiteral("Pesan"), m_card);
    m_orderButton->setObjectName(QStringLiteral("secondary"));
    m_orderButton->setCursor(Qt::PointingHandCursor);
    m_orderButton->setToolTip(QStringLiteral("Masukkan ke antrian pesanan (queue)"));
    m_navButton = new QPushButton(QStringLiteral("Navigasi"), m_card);
    m_navButton->setObjectName(QStringLiteral("navButton"));
    m_navButton->setCursor(Qt::PointingHandCursor);
    auto* close = new QToolButton(m_card);
    close->setObjectName(QStringLiteral("closeButton"));
    close->setText(QStringLiteral("\u00D7"));
    close->setToolTip(QStringLiteral("Tutup"));
    close->setCursor(Qt::PointingHandCursor);
    cardLayout->addWidget(m_orderButton);
    cardLayout->addWidget(m_navButton);
    cardLayout->addWidget(close);
    theme::addShadow(m_card, 36, 12, 70);
    m_card->hide();

    connect(m_navButton, &QPushButton::clicked, this, [this] { emit navigateToggled(!m_navigating); });
    connect(m_orderButton, &QPushButton::clicked, this, [this] {
        if (m_selected >= 0) emit orderRequested(m_selected);
    });
    connect(close, &QToolButton::clicked, this, &MapWidget::closeRequested);
}

void MapWidget::layoutOverlay()
{
    const int margin = 18;
    m_controls->adjustSize();
    m_controls->move(width() - m_controls->width() - margin, margin);

    const int leftMax = width() - m_controls->width() - margin * 3;
    m_chip->adjustSize();
    m_chip->move(margin, margin);
    m_banner->setFixedWidth(qMin(leftMax, 440));
    m_banner->adjustSize();
    m_banner->move(margin, margin);

    const int cardWidth = qMin(width() - margin * 2, 520);
    m_card->setFixedWidth(cardWidth);
    m_card->adjustSize();
    m_card->move((width() - cardWidth) / 2, height() - m_card->height() - margin);
}

void MapWidget::updateOverlay()
{
    m_chipText->setText(QStringLiteral("%1 dari %2 restoran di sekitar Anda").arg(m_visible.size()).arg(m_restaurants.size()));
    m_zoomIn->setEnabled(m_zoom < kMaxZoom - 1e-6);
    m_zoomOut->setEnabled(m_zoom > kMinZoom + 1e-6);

    const bool hasSelection = m_selected >= 0;
    m_card->setVisible(hasSelection);
    const bool navigating = hasSelection && m_navigating;
    m_banner->setVisible(navigating);
    m_chip->setVisible(!navigating);

    if (hasSelection) {
        const Restaurant& r = m_restaurants[m_selected];
        const double meters = m_city.routeMeters(m_selected);
        m_cardThumb->setPixmap(theme::dishAvatar(r.sprite, 50, !r.open));
        m_cardTitle->setText(navigating ? QStringLiteral("Menuju %1").arg(r.name) : r.name);
        m_cardMeta->setText(QStringLiteral("<span style='color:#F59E0B'>\u2605</span> <b style='color:#262626'>%1</b>"
                                           " &nbsp;\u2022&nbsp; %2 &nbsp;\u2022&nbsp; %3 mnt &nbsp;\u2022&nbsp; %4%5")
                                .arg(QString::number(r.rating, 'f', 1), formatDistance(meters))
                                .arg(etaMinutes(meters))
                                .arg(formatPrice(r.price),
                                     r.open ? QString() : QStringLiteral(" &nbsp;<b style='color:#DC2626'>Tutup</b>")));
        m_navButton->setText(navigating ? QStringLiteral("Selesai") : QStringLiteral("Navigasi"));
        m_navButton->setProperty("active", navigating);
        m_navButton->style()->unpolish(m_navButton);
        m_navButton->style()->polish(m_navButton);
        m_orderButton->setEnabled(r.open);
        m_orderButton->setToolTip(r.open ? QStringLiteral("Masukkan ke antrian pesanan (queue)")
                                         : QStringLiteral("Restoran sedang tutup"));

        m_bannerDistance->setText(formatDistance(meters));
        m_bannerText->setText(QStringLiteral("Ikuti jalur oranye menuju %1 \u2022 %2 persimpangan")
                                  .arg(r.name)
                                  .arg(m_city.junctionsOnRoute(m_selected)));
    }
    layoutOverlay();
}

// ---------------------------------------------------------------- public API

void MapWidget::setVisibleRestaurants(const QVector<int>& indices)
{
    m_visible = indices;
    updateOverlay();
    update();
}

void MapWidget::setSelected(int restaurant)
{
    m_selected = restaurant;
    if (restaurant < 0) m_navigating = false;
    updateOverlay();
    update();
}

void MapWidget::setNavigating(bool on)
{
    m_navigating = on && m_selected >= 0;
    if (m_navigating) {
        // Frame the whole route.
        const std::vector<int> nodes = m_city.routeNodes(m_selected);
        QRectF bounds;
        for (int n : nodes) {
            const QPointF p = m_city.graph().position(n);
            bounds = bounds.isNull() ? QRectF(p, QSizeF(1, 1)) : bounds.united(QRectF(p, QSizeF(1, 1)));
        }
        const double fit = qMin(width() / (bounds.width() + 160), (height() - 180) / (bounds.height() + 120));
        animateTo(qBound(kMinZoom, fit / coverScale(), 2.2), bounds.center());
    }
    updateOverlay();
    update();
}

void MapWidget::setQueuedCount(int count)
{
    m_queuedCount = count;
    m_orderButton->setText(count > 0 ? QStringLiteral("Pesan (%1)").arg(count) : QStringLiteral("Pesan"));
    layoutOverlay();
}

void MapWidget::focusOn(int restaurant)
{
    if (restaurant < 0) return;
    animateTo(qMax(m_zoom, 1.6), m_restaurants[restaurant].pos());
}

void MapWidget::resetView()
{
    animateTo(1.0, QPointF(kMapWidth / 2, kMapHeight / 2));
}

// ---------------------------------------------------------------- view math

double MapWidget::coverScale() const
{
    return qMax(width() / kMapWidth, height() / kMapHeight);
}

QPointF MapWidget::toScreen(const QPointF& mapPoint) const
{
    return (mapPoint - m_center) * scale() + QPointF(width() / 2.0, height() / 2.0);
}

QPointF MapWidget::toMap(const QPointF& screenPoint) const
{
    return (screenPoint - QPointF(width() / 2.0, height() / 2.0)) / scale() + m_center;
}

void MapWidget::clampCenter()
{
    const double s = scale();
    const double hw = qMin(kMapWidth / 2, width() / (2 * s));
    const double hh = qMin(kMapHeight / 2, height() / (2 * s));
    m_center.setX(qBound(hw, m_center.x(), kMapWidth - hw));
    m_center.setY(qBound(hh, m_center.y(), kMapHeight - hh));
}

void MapWidget::invalidate()
{
    m_cacheValid = false;
    update();
}

void MapWidget::zoomAround(double zoom, const QPointF& screenAnchor)
{
    const QPointF anchorMap = toMap(screenAnchor);
    m_zoom = qBound(kMinZoom, zoom, kMaxZoom);
    m_center = anchorMap - (screenAnchor - QPointF(width() / 2.0, height() / 2.0)) / scale();
    clampCenter();
    updateOverlay();
    invalidate();
}

void MapWidget::animateTo(double zoom, const QPointF& center)
{
    m_anim->stop();
    m_anim->disconnect(this);
    const double startZoom = m_zoom;
    const QPointF startCenter = m_center;
    const double endZoom = qBound(kMinZoom, zoom, kMaxZoom);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [=](const QVariant& v) {
        const double t = v.toDouble();
        m_zoom = startZoom + (endZoom - startZoom) * t;
        m_center = startCenter + (center - startCenter) * t;
        clampCenter();
        invalidate();
    });
    connect(m_anim, &QVariantAnimation::finished, this, [this] { updateOverlay(); });
    m_anim->start();
}

// ---------------------------------------------------------------- painting

void MapWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    const qreal dpr = devicePixelRatioF();
    if (!m_cacheValid || m_cache.size() != size() * dpr) {
        m_cache = QPixmap(size() * dpr);
        m_cache.setDevicePixelRatio(dpr);
        QPainter cp(&m_cache);
        paintStaticLayer(cp);
        m_cacheValid = true;
    }
    p.drawPixmap(0, 0, m_cache);

    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::TextAntialiasing);
    paintRoute(p);
    paintUser(p);
    paintPins(p);
}

void MapWidget::paintStaticLayer(QPainter& p)
{
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    p.fillRect(rect(), kGrass);

    const double s = scale();
    p.save();
    p.translate(width() / 2.0, height() / 2.0);
    p.scale(s, s);
    p.translate(-m_center);

    // Grass speckles
    p.setPen(Qt::NoPen);
    p.setBrush(kGrassDot);
    for (int y = 0; y < int(kMapHeight); y += 28)
        for (int x = (y / 28) % 2 * 14; x < int(kMapWidth); x += 28) p.drawEllipse(QPointF(x + 6, y + 8), 1.4, 1.4);

    // Parks
    for (const QRectF& park : m_parks) {
        p.setBrush(kPark);
        p.drawRoundedRect(park, 22, 22);
    }
    if (!m_parks.isEmpty()) {
        const QRectF pond = m_parks[1].adjusted(m_parks[1].width() * 0.3, m_parks[1].height() * 0.35,
                                                -m_parks[1].width() * 0.3, -m_parks[1].height() * 0.35);
        p.setPen(QPen(kWaterEdge, 3));
        p.setBrush(QColor(0x8ED3EE));
        p.drawEllipse(pond);
        p.setPen(Qt::NoPen);
    }

    // Buildings: soft drop shadow, body, skylight stripe.
    for (const Block& b : m_blocks) {
        p.setBrush(QColor(201, 160, 107, 90));
        p.drawRoundedRect(b.rect.translated(0, 4), 9, 9);
        p.setBrush(b.color);
        p.drawRoundedRect(b.rect, 9, 9);
        p.setBrush(QColor(255, 255, 255, 120));
        p.drawRoundedRect(QRectF(b.rect.left() + 6, b.rect.top() + 6, b.rect.width() - 12, 6), 3, 3);
    }

    // River
    const QPainterPath river = riverPath();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(kWaterEdge, 58, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(river);
    p.setPen(QPen(kWater, 44, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(river);
    QPen ripple(QColor(255, 255, 255, 150), 3, Qt::CustomDashLine, Qt::RoundCap);
    ripple.setDashPattern({3, 7});
    p.setPen(ripple);
    p.drawPath(river);

    // Roads: all outlines first, then all fills so intersections merge cleanly.
    const ds::Graph& g = m_city.graph();
    for (int pass = 0; pass < 2; ++pass) {
        for (const CityGraph::Road& road : m_city.roads()) {
            const double w = road.major ? (pass == 0 ? 30 : 22) : (pass == 0 ? 19 : 12);
            p.setPen(QPen(pass == 0 ? kRoadEdge : kRoadFill, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawLine(g.position(road.a), g.position(road.b));
        }
    }
    // Lane markings on major roads
    QPen lane(QColor(0xE9CF9F), 1.6, Qt::CustomDashLine, Qt::FlatCap);
    lane.setDashPattern({4, 5});
    p.setPen(lane);
    for (const CityGraph::Road& road : m_city.roads())
        if (road.major) p.drawLine(g.position(road.a), g.position(road.b));

    // Central roundabout
    const QPointF hub = g.position(m_city.junction(2, 3));
    p.setPen(Qt::NoPen);
    p.setBrush(kRoadEdge);
    p.drawEllipse(hub, 40, 40);
    p.setBrush(kRoadFill);
    p.drawEllipse(hub, 35, 35);
    p.setPen(QPen(QColor(0xE9CF9F), 4));
    p.setBrush(kPark);
    p.drawEllipse(hub, 20, 20);
    p.setPen(QPen(Qt::white, 3));
    p.setBrush(QColor(0x8ED3EE));
    p.drawEllipse(hub, 7.5, 7.5);

    // Trees
    p.setPen(Qt::NoPen);
    for (int i = 0; i < m_trees.size(); ++i) {
        const Tree& t = m_trees[i];
        p.setBrush(QColor(47, 110, 42, 110));
        p.drawEllipse(t.pos + QPointF(0, 3), t.radius, t.radius);
        p.setBrush(i % 2 ? QColor(0x4E9644) : QColor(0x3F8A3A));
        p.drawEllipse(t.pos, t.radius, t.radius);
        p.setBrush(QColor(255, 255, 255, 38));
        p.drawEllipse(t.pos - QPointF(t.radius * 0.3, t.radius * 0.3), t.radius * 0.35, t.radius * 0.35);
    }

    // Street labels along a few segments
    QFont labelFont = font();
    labelFont.setPixelSize(9);
    labelFont.setWeight(QFont::Bold);
    labelFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.6);
    p.setFont(labelFont);
    p.setPen(QColor(0x9A7442));
    auto label = [&](int a, int b, const QString& text) {
        QPointF pa = g.position(a), pb = g.position(b);
        if (pa.x() > pb.x()) std::swap(pa, pb);
        const QPointF mid = (pa + pb) / 2;
        double angle = std::atan2(pb.y() - pa.y(), pb.x() - pa.x()) * 180.0 / 3.14159265358979323846;
        p.save();
        p.translate(mid);
        p.rotate(angle);
        p.drawText(QRectF(-80, -6, 160, 12), Qt::AlignCenter, text);
        p.restore();
    };
    label(m_city.junction(2, 4), m_city.junction(2, 5), QStringLiteral("JL. SUDIRMAN"));
    label(m_city.junction(2, 0), m_city.junction(2, 1), QStringLiteral("JL. SUDIRMAN"));
    label(m_city.junction(0, 3), m_city.junction(1, 3), QStringLiteral("JL. SENOPATI"));
    label(m_city.junction(3, 3), m_city.junction(4, 3), QStringLiteral("JL. SENOPATI"));
    label(m_city.junction(3, 0), m_city.junction(3, 1), QStringLiteral("JL. WIJAYA"));
    label(m_city.junction(4, 4), m_city.junction(4, 5), QStringLiteral("JL. PANGLIMA POLIM"));
    label(m_city.junction(1, 0), m_city.junction(1, 1), QStringLiteral("JL. MONGINSIDI"));
    label(m_city.junction(4, 1), m_city.junction(3, 2), QStringLiteral("JL. HANG LEKIR"));

    if (!m_parks.isEmpty()) {
        p.setPen(QColor(255, 255, 255, 220));
        p.drawText(m_parks[0].adjusted(0, 0, 0, -m_parks[0].height() * 0.55), Qt::AlignCenter,
                   QStringLiteral("TAMAN LANGSAT"));
    }
    p.restore();
}

void MapWidget::paintRoute(QPainter& p)
{
    if (m_selected < 0) return;
    const std::vector<int> nodes = m_city.routeNodes(m_selected);
    if (nodes.size() < 2) return;

    QPainterPath path;
    for (size_t i = 0; i < nodes.size(); ++i) {
        const QPointF sp = toScreen(m_city.graph().position(nodes[i]));
        if (i == 0)
            path.moveTo(sp);
        else
            path.lineTo(sp);
    }
    const double w = qBound(4.0, 5.0 * m_zoom, 9.0);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Qt::white, w + 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    if (m_navigating) {
        p.setPen(QPen(theme::orange(), w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    } else {
        QPen dash(theme::orange(), w, Qt::CustomDashLine, Qt::RoundCap, Qt::RoundJoin);
        dash.setDashPattern({0.4, 2.4});
        dash.setDashOffset(-m_phase * 2.8 * 3);
        p.setPen(dash);
    }
    p.drawPath(path);
}

void MapWidget::paintUser(QPainter& p)
{
    const QPointF sp = toScreen(userLocation());
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(56, 189, 248, int(110 * (1 - m_phase))));
    const double pulse = 10 + 16 * m_phase;
    p.drawEllipse(sp, pulse, pulse);
    p.setBrush(QColor(0, 0, 0, 40));
    p.drawEllipse(sp + QPointF(0, 2), 11, 11);
    p.setBrush(Qt::white);
    p.drawEllipse(sp, 11, 11);
    p.setBrush(QColor(0x0EA5E9));
    p.drawEllipse(sp, 7.5, 7.5);
}

void MapWidget::paintPins(QPainter& p)
{
    auto drawPin = [&](int index) {
        const Restaurant& r = m_restaurants[index];
        const bool active = index == m_selected;
        const double radius = active ? kPinRadius + 4 : kPinRadius;
        const QPointF anchor = toScreen(r.pos());
        const QPointF head = anchor - QPointF(0, active ? kPinLift + 4 : kPinLift);
        const QColor ring = active ? theme::orange() : QColor(Qt::white);

        // Shadow on the ground and behind the head
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(30, 60, 20, 70));
        p.drawEllipse(anchor, 6, 2.5);
        p.setBrush(QColor(30, 60, 20, 60));
        p.drawEllipse(head + QPointF(0, 4), radius + 1, radius + 1);

        // Pointer
        QPainterPath tail;
        tail.moveTo(anchor - QPointF(0, 1));
        tail.lineTo(head + QPointF(-radius * 0.45, radius * 0.7));
        tail.lineTo(head + QPointF(radius * 0.45, radius * 0.7));
        tail.closeSubpath();
        p.setBrush(ring);
        p.drawPath(tail);

        // Head with illustration
        p.drawEllipse(head, radius, radius);
        const double inner = radius - 3;
        QPainterPath clip;
        clip.addEllipse(head, inner, inner);
        p.save();
        p.setClipPath(clip);
        const QPixmap pm = theme::dish(r.sprite, !r.open);
        p.drawPixmap(QRectF(head.x() - inner, head.y() - inner, inner * 2, inner * 2), pm, QRectF(pm.rect()));
        p.restore();

        if (active) {
            QFont f = font();
            f.setPixelSize(11);
            f.setWeight(QFont::Bold);
            p.setFont(f);
            const QFontMetrics fm(f);
            const double tw = fm.horizontalAdvance(r.name) + 20;
            const QRectF pill(head.x() - tw / 2, head.y() - radius - 30, tw, 24);
            p.setPen(Qt::NoPen);
            p.setBrush(theme::ink());
            p.drawRoundedRect(pill, 12, 12);
            p.setPen(Qt::white);
            p.drawText(pill, Qt::AlignCenter, r.name);
        }
    };

    // Draw from north to south so lower pins overlap upper ones, selected last.
    std::vector<int> order(m_visible.begin(), m_visible.end());
    ds::quickSort(order, [this](int a, int b) { return m_restaurants[a].y < m_restaurants[b].y; });
    for (int i : order)
        if (i != m_selected) drawPin(i);
    if (m_selected >= 0 && m_visible.contains(m_selected)) drawPin(m_selected);
}

int MapWidget::pinAt(const QPointF& screenPoint) const
{
    int best = -1;
    double bestDist = kPinRadius + 6;
    for (int i : m_visible) {
        const QPointF head = toScreen(m_restaurants[i].pos()) - QPointF(0, kPinLift);
        const QPointF d = head - screenPoint;
        const double dist = std::hypot(d.x(), d.y());
        // Prefer the visually top-most (southern) pin on overlap.
        if (dist < bestDist || (best >= 0 && dist < kPinRadius && m_restaurants[i].y > m_restaurants[best].y)) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

// ---------------------------------------------------------------- input

void MapWidget::resizeEvent(QResizeEvent*)
{
    clampCenter();
    layoutOverlay();
    invalidate();
}

void MapWidget::mousePressEvent(QMouseEvent* e)
{
    if (e->button() != Qt::LeftButton) return;
    m_anim->stop();
    m_pressed = true;
    m_dragging = false;
    m_pressPos = eventPos(e);
    m_pressCenter = m_center;
}

void MapWidget::mouseMoveEvent(QMouseEvent* e)
{
    const QPointF pos = eventPos(e);
    if (m_pressed) {
        const QPointF delta = pos - m_pressPos;
        if (!m_dragging && delta.manhattanLength() > 4) {
            m_dragging = true;
            setCursor(Qt::ClosedHandCursor);
        }
        if (m_dragging) {
            m_center = m_pressCenter - delta / scale();
            clampCenter();
            invalidate();
        }
        return;
    }
    setCursor(pinAt(pos) >= 0 ? Qt::PointingHandCursor : Qt::OpenHandCursor);
}

void MapWidget::mouseReleaseEvent(QMouseEvent* e)
{
    if (e->button() != Qt::LeftButton || !m_pressed) return;
    m_pressed = false;
    if (!m_dragging) {
        const int hit = pinAt(eventPos(e));
        if (hit >= 0) emit restaurantClicked(hit);
    }
    m_dragging = false;
    setCursor(Qt::OpenHandCursor);
}

void MapWidget::wheelEvent(QWheelEvent* e)
{
    m_anim->stop();
    const double factor = std::pow(1.0015, e->angleDelta().y());
    zoomAround(m_zoom * factor, eventPos(e));
    e->accept();
}
