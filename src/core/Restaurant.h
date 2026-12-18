#pragma once

#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>

struct Restaurant {
    QString id;
    QString name;
    QString cuisine;
    QString category;
    int sprite;     // dish illustration index in the 4x3 sprite
    int price;      // average spend per person, thousands of Rupiah
    double rating;
    int reviews;
    bool open;
    QString promo;  // empty when there is no promo
    int x;          // position on the 800x600 map
    int y;

    QPointF pos() const { return QPointF(x, y); }
};

constexpr double kMapWidth = 800.0;
constexpr double kMapHeight = 600.0;

const QVector<Restaurant>& allRestaurants();
const QStringList& allCategories(); // first entry is "Semua"
QPointF userLocation();

QString formatPrice(int thousands);
QString formatDistance(double meters);
QString formatCount(int value);
int etaMinutes(double meters);
