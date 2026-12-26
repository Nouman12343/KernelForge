#pragma once
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QFile>
#include <QColor>
#include <QSvgRenderer>
#include <QString>

// Loads an SVG from the built-in resources and paints it in the given color
inline QPixmap iconPixmap(const QString &name, const QColor &color, int size = 20)
{
    QFile file(":/icons/" + name + ".svg");
    if (!file.open(QIODevice::ReadOnly))
        return QPixmap();
    QByteArray svg = file.readAll();
    svg.replace("#COLOR", color.name().toUtf8());

    QPixmap pixmap(size * 2, size * 2); // drawn twice as large so it stays sharp
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);
    QSvgRenderer renderer(svg);
    QPainter painter(&pixmap);
    renderer.render(&painter, QRectF(0, 0, size, size));
    return pixmap;
}

// An icon that is gray normally and green when selected
inline QIcon makeIcon(const QString &name, int size = 20)
{
    QIcon icon;
        icon.addPixmap(iconPixmap(name, QColor(0xa0, 0xa0, 0xa8), size), QIcon::Normal);
    icon.addPixmap(iconPixmap(name, QColor(0x3e, 0xcf, 0x8e), size), QIcon::Selected);
    return icon;
}