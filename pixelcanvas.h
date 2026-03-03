#ifndef PIXELCANVAS_H
#define PIXELCANVAS_H

#include <QWidget>
#include <QImage>
#include <QColor>
#include <QPoint>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QVector>
#include "layer.h"

class PixelCanvas : public QWidget
{
    Q_OBJECT

public:
    enum Tool {
        Pencil,
        Eraser,
        FillBucket
    };

    explicit PixelCanvas(QWidget *parent = nullptr);
    ~PixelCanvas();
    
    void setCanvasSize(int width, int height);
    void setPixelSize(int size);
    void setCurrentColor(const QColor &color);
    void setTransparentMode(bool transparent);
    void setCurrentTool(Tool tool);
    void setShowGrid(bool show);
    void setBackgroundColor(const QColor &color);
    void clearCanvas();
    
    // Layer management
    void addLayer(const QString &name = "Layer");
    void removeLayer(int index);
    void setActiveLayer(int index);
    int getActiveLayerIndex() const { return m_activeLayerIndex; }
    int getLayerCount() const { return m_layers.size(); }
    Layer* getLayer(int index);
    QImage getCompositeImage() const;
    
    QImage getImage() const;  // Returns composite image
    void setImage(const QImage &image);
    
    void zoomIn();
    void zoomOut();
    void resetZoom();

signals:
    void pixelChanged();
    void layerChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QPoint pixelFromPoint(const QPoint &point) const;
    void drawPixel(int x, int y);
    void fillArea(int x, int y, const QColor &targetColor, const QColor &fillColor);
    QImage renderComposite() const;
    
    QVector<Layer*> m_layers;
    int m_activeLayerIndex;
    int m_pixelSize;
    int m_canvasWidth;
    int m_canvasHeight;
    QColor m_currentColor;
    QColor m_backgroundColor;
    Tool m_currentTool;
    bool m_showGrid;
    bool m_isDrawing;
    QPoint m_lastPixel;
    double m_zoomFactor;
    bool m_useTransparent;
};

#endif // PIXELCANVAS_H
