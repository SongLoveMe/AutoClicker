#include <QApplication>
#include <QScreen>
#include <QStyleFactory>
#include <QPalette>
#include "MainWindow.h"
#include "AppTheme.h"

#ifndef AUTOCLICKER_VERSION
#define AUTOCLICKER_VERSION "0.0.0"
#endif

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("AutoClicker");
    app.setApplicationVersion(QStringLiteral(AUTOCLICKER_VERSION));

    applyAppTheme(app);
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/autoclicker.png")));

    MainWindow window;
    window.setWindowTitle(QStringLiteral("AutoClicker v") + app.applicationVersion());
    const QSize available = window.screen()->availableGeometry().size();
    window.setMinimumSize(QSize(880, 460).boundedTo(available - QSize(40, 60)));
    window.resize(QSize(1020, 700).boundedTo(available - QSize(40, 60)));
    window.show();

    return app.exec();
}
