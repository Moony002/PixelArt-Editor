#ifndef COLORPALETTE_H
#define COLORPALETTE_H

#include <QWidget>
#include <QColor>
#include <QVector>
#include <QMouseEvent>
#include <QPaintEvent>

class ColorPalette : public QWidget
{
    Q_OBJECT

public:
    explicit ColorPalette(QWidget *parent = nullptr);
    
    void initializeDefaultPalette();
    void setCustomPalette(const QVector<QColor> &colors);
    QVector<QColor> getPalette() const { return m_palette; }
    QColor getColor(int index) const;
    int getColorIndex(const QColor &color) const;
    void setSelectedIndex(int index);
    int getSelectedIndex() const { return m_selectedIndex; }
    bool isTransparentSelected() const { return m_selectedIndex == 256; }

signals:
    void colorSelected(int index, const QColor &color);
    void transparentSelected();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    QSize sizeHint() const override;

private:
    void createDefaultPalette();
    QPoint indexToPosition(int index) const;
    int positionToIndex(const QPoint &pos) const;
    
    QVector<QColor> m_palette;  // 256 colors
    int m_selectedIndex;
    int m_colorsPerRow;
    int m_colorSize;
    bool m_showTransparent;
};

#endif // COLORPALETTE_H
