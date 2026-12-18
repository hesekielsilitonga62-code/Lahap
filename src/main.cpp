#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QStyleFactory>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("lahap"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    const int fontId = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/PlusJakartaSans.ttf"));
    const QStringList families = QFontDatabase::applicationFontFamilies(fontId);
    QFont base(families.isEmpty() ? QApplication::font().family() : families.first());
    base.setPixelSize(13);
    QApplication::setFont(base);
    app.setStyleSheet(theme::styleSheet());

    MainWindow window;
    window.show();
    return app.exec();
}
