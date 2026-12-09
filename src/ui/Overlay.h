#pragma once
#include <QColor>
#include <QList>
#include <QPointF>
#include <QRectF>
#include <QString>

class QGraphicsScene;
class QGraphicsItem;
class QGraphicsRectItem;
class QGraphicsSimpleTextItem;
class MenuModel;

// Full-screen panel drawn inside the scene (so it scales with the game and
// will work the same in the browser): a title, some text, the options of a
// MenuModel, and optionally the "who destroys what" legend.
class Overlay
{
public:
    explicit Overlay(QGraphicsScene *scene);
    ~Overlay();

    void show(const QString &title, const QColor &titleColor, const QString &body,
              const MenuModel &menu, bool legend = false);
    void hide();
    bool isVisible() const { return m_visible; }
    QString body() const { return m_body; }   // the text shown (tests read it)
    // Touch screens: bigger options, easier to hit with a finger (from the next show()).
    void setLarge(bool on) { m_large = on; }

    void refresh(const MenuModel &menu);          // labels and selection changed
    int optionAt(QPointF scenePos) const;         // -1 if none
    QList<QRectF> optionRects() const { return m_optionRects; }   // scene units, for tests

private:
    void clearItems();
    QGraphicsSimpleTextItem *addText(const QString &text, int px, bool bold, const QColor &color,
                                     bool mono = false);

    QGraphicsScene *m_scene;
    bool m_visible = false;
    QString m_body;
    bool m_large = false;
    QList<QGraphicsItem *> m_items;               // everything shown now
    QList<QGraphicsSimpleTextItem *> m_optionTexts;
    QList<QRectF> m_optionRects;
    QGraphicsRectItem *m_highlight = nullptr;
    double m_optionsTop = 0;
};
