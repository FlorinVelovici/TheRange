#pragma once
#include <QGraphicsSimpleTextItem>
#include <QPixmap>

// A text item that draws itself into a pixmap at the screen's scale once, and
// then only copies that pixmap. Outlined text is a stroked path, costly to
// draw every frame when Qt paints on the CPU (the browser). Qt's own item
// cache did not hold when the view is scaled, which is the usual case there.
class OutlinedText : public QGraphicsSimpleTextItem
{
public:
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    QPixmap m_pixmap;
    QString m_key;   // what m_pixmap shows: text, colours, font and scale
};
