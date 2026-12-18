#include "core/Restaurant.h"

#include <QLocale>

#include <cmath>

const QVector<Restaurant>& allRestaurants()
{
    // id, name, cuisine, category, sprite, price (rb), rating, reviews, open, promo, x, y
    static const QVector<Restaurant> data = {
    {"sate-khas-senayan", "Sate Khas Senayan", "Sate, Indonesia", "Indonesia", 0, 65, 4.8, 2140, true, "Diskon 20%", 164, 214},
    {"bakmi-ayam-pak-kumis", "Bakmi Ayam Pak Kumis", "Mie, Chinese-Indonesia", "Indonesia", 1, 28, 4.7, 1832, true, "", 447, 307},
    {"nasi-goreng-kebon-sirih", "Nasi Goreng Kebon Sirih", "Nasi Goreng, Kambing", "Indonesia", 2, 35, 4.6, 3021, true, "Gratis Ongkir", 353, 130},
    {"martabak-manis-om-bro", "Martabak Manis Om Bro", "Martabak, Jajanan", "Kopi & Dessert", 3, 45, 4.9, 987, false, "", 99, 392},
    {"kopi-senja-kemang", "Kopi Senja Kemang", "Kopi, Roti", "Kopi & Dessert", 4, 38, 4.5, 1290, true, "Beli 1 Gratis 1", 65, 97},
    {"sushi-hana", "Sushi Hana", "Sushi, Jepang", "Jepang", 5, 120, 4.7, 2405, true, "", 703, 126},
    {"ayam-geprek-juara", "Ayam Geprek Juara", "Ayam, Pedas", "Indonesia", 6, 22, 4.4, 4512, true, "Diskon 30%", 306, 506},
    {"pizza-napoli-kemang", "Pizza Napoli Kemang", "Pizza, Italia", "Barat", 7, 110, 4.6, 1176, true, "", 595, 303},
    {"bakso-solo-samrat", "Bakso Solo Samrat", "Bakso, Sup", "Indonesia", 8, 30, 4.8, 2763, true, "", 312, 448},
    {"rm-padang-salero", "RM Padang Salero", "Padang, Rendang", "Indonesia", 9, 40, 4.7, 3398, true, "Gratis Ongkir", 565, 405},
    {"es-teler-nusantara", "Es Teler Nusantara", "Es, Dessert", "Kopi & Dessert", 10, 25, 4.5, 856, false, "", 633, 90},
    {"gado-gado-bonbin", "Gado-Gado Bonbin", "Gado-Gado, Sehat", "Indonesia", 11, 32, 4.6, 1542, true, "", 446, 539},
    {"sate-taichan-goreng", "Sate Taichan Goreng", "Sate, Pedas", "Indonesia", 0, 30, 4.5, 2210, true, "Diskon 15%", 234, 315},
    {"sate-padang-ajo-ramon", "Sate Padang Ajo Ramon", "Sate, Padang", "Indonesia", 0, 35, 4.7, 1980, true, "", 357, 303},
    {"mie-setan-level-lima", "Mie Setan Level Lima", "Mie, Pedas", "Indonesia", 1, 20, 4.3, 5120, true, "Diskon 25%", 504, 537},
    {"ramen-hachi", "Ramen Hachi", "Ramen, Jepang", "Jepang", 1, 85, 4.6, 1330, true, "", 74, 213},
    {"mie-aceh-seulawah", "Mie Aceh Seulawah", "Mie, Aceh", "Indonesia", 1, 35, 4.6, 1104, true, "", 421, 123},
    {"nasi-goreng-gila-mas-joko", "Nasi Goreng Gila Mas Joko", "Nasi Goreng, Kaki Lima", "Indonesia", 2, 25, 4.4, 2890, true, "", 361, 393},
    {"nasi-uduk-kebon-kacang", "Nasi Uduk Kebon Kacang", "Nasi Uduk, Betawi", "Indonesia", 2, 27, 4.5, 1650, false, "", 647, 345},
    {"warung-tegal-bahari", "Warung Tegal Bahari", "Warteg, Rumahan", "Indonesia", 2, 18, 4.3, 3420, true, "Gratis Ongkir", 429, 415},
    {"terang-bulan-kartika", "Terang Bulan Kartika", "Martabak, Manis", "Kopi & Dessert", 3, 40, 4.6, 760, true, "", 375, 510},
    {"roti-bakar-88", "Roti Bakar 88", "Roti Bakar, Jajanan", "Kopi & Dessert", 3, 30, 4.5, 1420, true, "", 692, 345},
    {"kopi-teras-tetangga", "Kopi Teras Tetangga", "Kopi Susu", "Kopi & Dessert", 4, 24, 4.7, 3870, true, "Diskon 20%", 99, 325},
    {"kedai-kopi-ruang-temu", "Kedai Kopi Ruang Temu", "Kopi, Manual Brew", "Kopi & Dessert", 4, 45, 4.6, 920, true, "", 733, 218},
    {"teh-tarik-bang-ali", "Teh Tarik Bang Ali", "Teh, Minuman", "Kopi & Dessert", 4, 18, 4.4, 640, true, "", 486, 231},
    {"sushi-kuro", "Sushi Kuro", "Sushi, Omakase", "Jepang", 5, 180, 4.8, 845, true, "", 204, 131},
    {"bento-bento-kitchen", "Bento Bento Kitchen", "Bento, Jepang", "Jepang", 5, 55, 4.4, 2160, true, "Gratis Ongkir", 485, 432},
    {"izakaya-tora", "Izakaya Tora", "Izakaya, Yakitori", "Jepang", 0, 150, 4.7, 690, true, "", 441, 206},
    {"ayam-bakar-mbok-sri", "Ayam Bakar Mbok Sri", "Ayam Bakar, Jawa", "Indonesia", 6, 35, 4.6, 2470, true, "", 505, 141},
    {"ayam-penyet-ria-rasa", "Ayam Penyet Ria Rasa", "Ayam, Sambal", "Indonesia", 6, 30, 4.5, 1980, true, "", 213, 526},
    {"crispy-chicken-co", "Crispy Chicken Co.", "Fried Chicken, Burger", "Barat", 6, 50, 4.3, 1340, true, "Beli 1 Gratis 1", 153, 118},
    {"pizza-forno-brava", "Pizza Forno Brava", "Pizza, Kayu Bakar", "Barat", 7, 140, 4.8, 1020, true, "", 510, 345},
    {"slice-co-pizzeria", "Slice & Co. Pizzeria", "Pizza, Pasta", "Barat", 7, 75, 4.4, 860, false, "", 135, 534},
    {"bakso-urat-pak-min", "Bakso Urat Pak Min", "Bakso, Urat", "Indonesia", 8, 25, 4.6, 3210, true, "", 711, 434},
    {"soto-betawi-bang-udin", "Soto Betawi Bang Udin", "Soto, Betawi", "Indonesia", 8, 38, 4.7, 2100, true, "", 230, 438},
    {"sop-buntut-cut-meutia", "Sop Buntut Cut Meutia", "Sop, Iga", "Indonesia", 8, 95, 4.8, 1450, true, "", 298, 129},
    {"nasi-kapau-uni-lis", "Nasi Kapau Uni Lis", "Kapau, Minang", "Indonesia", 9, 45, 4.7, 1210, true, "", 239, 218},
    {"rendang-bundo-kanduang", "Rendang Bundo Kanduang", "Padang, Rendang", "Indonesia", 9, 55, 4.8, 990, true, "Diskon 10%", 310, 315},
    {"nasi-bebek-madura-cak-ri", "Nasi Bebek Madura Cak Ri", "Bebek, Madura", "Indonesia", 9, 40, 4.5, 2780, true, "", 556, 502},
    {"es-campur-pelangi", "Es Campur Pelangi", "Es Campur, Dessert", "Kopi & Dessert", 10, 20, 4.4, 1160, true, "", 564, 130},
    {"gelato-dolce-vita", "Gelato Dolce Vita", "Gelato, Italia", "Kopi & Dessert", 10, 55, 4.7, 780, true, "", 137, 434},
    {"bingsu-seoul-garden", "Bingsu Seoul Garden", "Bingsu, Korea", "Kopi & Dessert", 10, 65, 4.5, 1030, true, "Gratis Ongkir", 629, 255},
    {"karedok-teh-imas", "Karedok Teh Imas", "Karedok, Sunda", "Indonesia", 11, 22, 4.5, 640, true, "", 356, 227},
    {"green-bowl-salad-bar", "Green Bowl Salad Bar", "Salad, Sehat", "Barat", 11, 70, 4.6, 1290, true, "", 642, 396},
    {"pecel-madiun-bu-tini", "Pecel Madiun Bu Tini", "Pecel, Jawa", "Indonesia", 11, 20, 4.6, 1730, true, "", 78, 524},
    {"wings-republic", "Wings Republic", "Chicken Wings, Amerika", "Barat", 6, 60, 4.5, 1110, true, "", 633, 516},
    {"yakiniku-kenji", "Yakiniku Kenji", "Yakiniku, BBQ", "Jepang", 0, 160, 4.7, 580, false, "", 557, 201},
    {"udon-maru", "Udon Maru", "Udon, Jepang", "Jepang", 1, 60, 4.5, 1890, true, "Diskon 20%", 311, 249},
    {"pasta-nonna-rosa", "Pasta Nonna Rosa", "Pasta, Italia", "Barat", 7, 95, 4.6, 640, true, "", 720, 544},
    {"kwetiau-sapi-mangga-besar", "Kwetiau Sapi Mangga Besar", "Kwetiau, Chinese", "Indonesia", 1, 45, 4.7, 2350, true, "", 153, 322},
    };
    return data;
}

const QStringList& allCategories()
{
    static const QStringList list = {"Semua", "Indonesia", "Jepang", "Barat", "Kopi & Dessert"};
    return list;
}

QPointF userLocation()
{
    return QPointF(395, 395);
}

static const QLocale& idLocale()
{
    static const QLocale locale(QLocale::Indonesian, QLocale::Indonesia);
    return locale;
}

QString formatPrice(int thousands)
{
    return QStringLiteral("Rp%1rb").arg(thousands);
}

QString formatDistance(double meters)
{
    if (meters < 1000) return QStringLiteral("%1 m").arg(qRound(meters / 10.0) * 10);
    const double km = std::round(meters / 100.0) / 10.0;
    QString text = idLocale().toString(km, 'f', 1);
    if (text.endsWith(QStringLiteral(",0"))) text.chop(2);
    return text + QStringLiteral(" km");
}

QString formatCount(int value)
{
    return idLocale().toString(value);
}

int etaMinutes(double meters)
{
    // ~20 km/h city riding plus a few minutes of preparation.
    return qMax(5, qRound(meters / 333.0) + 5);
}
