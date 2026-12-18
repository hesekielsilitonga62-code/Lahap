#pragma once

#include "core/CityGraph.h"
#include "core/Restaurant.h"

#include <QPixmap>
#include <QPointF>
#include <QVector>
#include <QWidget>

class QFrame;
class QLabel;
class QPushButton;
class QTimer;
class QToolButton;
class QVariantAnimation;

// Illustrated, zoomable map. Roads are drawn straight from the CityGraph so
// the Dijkstra route always follows visible streets.
class MapWidget : public QWidget {
    Q_OBJECT
public:
    MapWidget(const QVector<Restaurant>& restaurants, const CityGraph& city, QWidget* parent = nullptr);

    void setVisibleRestaurants(const QVector<int>& indices);
    void setSelected(int restaurant);
    void setNavigating(bool on);
    void setQueuedCount(int count);
    void focusOn(int restaurant);
    void resetView();

signals:
    void restaurantClicked(int restaurant);
    void navigateToggled(bool on);
    void orderRequested(int restaurant);
    void closeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    struct Block {
        QRectF rect;
        QColor color;
    };
    struct Tree {
        QPointF pos;
        double radius;
    };

    void buildScenery();
    void buildOverlay();
    void layoutOverlay();
    void updateOverlay();

    double coverScale() const;
    double scale() const { return coverScale() * m_zoom; }
    QPointF toScreen(const QPointF& mapPoint) const;
    QPointF toMap(const QPointF& screenPoint) const;
    void clampCenter();
    void zoomAround(double zoom, const QPointF& screenAnchor);
    void animateTo(double zoom, const QPointF& center);
    void invalidate();

    void paintStaticLayer(QPainter& p);
    void paintRoute(QPainter& p);
    void paintUser(QPainter& p);
    void paintPins(QPainter& p);
    int pinAt(const QPointF& screenPoint) const;

    const QVector<Restaurant>& m_restaurants;
    const CityGraph& m_city;
    QVector<int> m_visible;
    int m_selected = -1;
    bool m_navigating = false;

    double m_zoom = 1.0;
    QPointF m_center{kMapWidth / 2, kMapHeight / 2};
    QPixmap m_cache;
    bool m_cacheValid = false;

    QVector<Block> m_blocks;
    QVector<QRectF> m_parks;
    QVector<Tree> m_trees;

    bool m_pressed = false;
    bool m_dragging = false;
    QPointF m_pressPos;
    QPointF m_pressCenter;

    QVariantAnimation* m_anim = nullptr;
    QTimer* m_ticker = nullptr;
    double m_phase = 0;

    // Overlay widgets
    QFrame* m_chip = nullptr;
    QLabel* m_chipText = nullptr;
    QFrame* m_banner = nullptr;
    QLabel* m_bannerDistance = nullptr;
    QLabel* m_bannerText = nullptr;
    QFrame* m_controls = nullptr;
    QToolButton* m_zoomIn = nullptr;
    QToolButton* m_zoomOut = nullptr;
    QFrame* m_card = nullptr;
    QLabel* m_cardThumb = nullptr;
    QLabel* m_cardTitle = nullptr;
    QLabel* m_cardMeta = nullptr;
    QPushButton* m_orderButton = nullptr;
    QPushButton* m_navButton = nullptr;
    int m_queuedCount = 0;
};
