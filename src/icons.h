#pragma once
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QFile>
#include <QColor>
#include <QSvgRenderer>
#include <QString>

// Loads an SVG from the built-in resources and paints it in the given color
inline QPixmap iconPixmap(const QString &name, const QColor &color, int size = 20) {
    QFile file(":/icons/" + name + ".svg");
    if (!file.open(QIODevice::ReadOnly)) {
        return QPixmap();
    };
    QByteArray svg = file.readAll();
    svg.replace("#COLOR", color.name().toUtf8());

    QPixmap pixmap(size * 2, size * 2); // Drawn twice as large so it stays sharp
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);
    QSvgRenderer renderer(svg);
    QPainter painter(&pixmap);
    renderer.render(&painter, QRectF(0, 0, size, size));
    return pixmap;
}

// An icon for flat buttons: Gray normally, brighter when hovered
inline QIcon makeButtonIcon(const QString &name, int size = 16) {
    QIcon icon;
    icon.addPixmap(iconPixmap(name, QColor(0xa0, 0xa0, 0xa8), size), QIcon::Normal);
    icon.addPixmap(iconPixmap(name, QColor(0xe6, 0xe6, 0xe6), size), QIcon::Active);
    return icon;
}