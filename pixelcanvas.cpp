#include "pixelcanvas.h"
#include <QPainter>
#include <QMouseEvent>
#include <QVector>
#include <QStack>
#include <QtAlgorithms>

PixelCanvas::PixelCanvas(QWidget *parent)
    : QWidget(parent)
    , m_activeLayerIndex(0)
    , m_pixelSize(16)
    , m_canvasWidth(32)
    , m_canvasHeight(32)
    , m_currentColor(Qt::black)
    , m_backgroundColor(Qt::white)
    , m_currentTool(Pencil)
    , m_showGrid(true)
    , m_isDrawing(false)
    , m_zoomFactor(1.0)
    , m_useTransparent(false)
{
    setCanvasSize(m_canvasWidth, m_canvasHeight);
    setMinimumSize(200, 200);
    setMouseTracking(true);
    addLayer("Layer 1");
}

PixelCanvas::~PixelCanvas()
{
    qDeleteAll(m_layers);
    m_layers.clear();
}

void PixelCanvas::setCanvasSize(int width, int height)
{
    m_canvasWidth = width;
    m_canvasHeight = height;
    // Resize all existing layers
    for (Layer *layer : m_layers) {
        if (layer) {
            layer->resize(width, height);
        }
    }
    update();
}

void PixelCanvas::setPixelSize(int size)
{
    m_pixelSize = size;
    update();
}

void PixelCanvas::setCurrentColor(const QColor &color)
{
    m_currentColor = color;
    m_useTransparent = false;
}

void PixelCanvas::setTransparentMode(bool transparent)
{
    m_useTransparent = transparent;
}

void PixelCanvas::setCurrentTool(Tool tool)
{
    m_currentTool = tool;
}

void PixelCanvas::setShowGrid(bool show)
{
    m_showGrid = show;
    update();
}

void PixelCanvas::setBackgroundColor(const QColor &color)
{
    m_backgroundColor = color;
    update();
}

void PixelCanvas::clearCanvas()
{
    if (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size()) {
        Layer *layer = m_layers[m_activeLayerIndex];
        QImage img = layer->getImage();
        img.fill(Qt::transparent);
        layer->setImage(img);
        update();
        emit pixelChanged();
        emit layerChanged();
    }
}

QImage PixelCanvas::getImage() const
{
    return getCompositeImage();
}

QImage PixelCanvas::getCompositeImage() const
{
    if (m_canvasWidth <= 0 || m_canvasHeight <= 0) {
        return QImage();
    }
    
    QImage composite(m_canvasWidth, m_canvasHeight, QImage::Format_ARGB32);
    composite.fill(m_backgroundColor);
    
    QPainter painter(&composite);
    for (Layer *layer : m_layers) {
        if (layer && layer->isVisible()) {
            painter.setOpacity(layer->getOpacity());
            QImage layerImage = layer->getImage();
            if (!layerImage.isNull()) {
                painter.drawImage(0, 0, layerImage);
            }
        }
    }
    
    return composite;
}

void PixelCanvas::setImage(const QImage &image)
{
    m_canvasWidth = image.width();
    m_canvasHeight = image.height();
    if (m_layers.isEmpty()) {
        addLayer("Layer 1");
    }
    m_layers[0]->setImage(image);
    update();
    emit pixelChanged();
    emit layerChanged();
}

void PixelCanvas::addLayer(const QString &name)
{
    Layer *layer = new Layer(m_canvasWidth, m_canvasHeight, name);
    m_layers.append(layer);
    m_activeLayerIndex = m_layers.size() - 1;
    update();
    emit layerChanged();
}

void PixelCanvas::removeLayer(int index)
{
    if (index >= 0 && index < m_layers.size() && m_layers.size() > 1) {
        delete m_layers[index];
        m_layers.removeAt(index);
        if (m_activeLayerIndex >= m_layers.size()) {
            m_activeLayerIndex = m_layers.size() - 1;
        }
        update();
        emit layerChanged();
    }
}

void PixelCanvas::setActiveLayer(int index)
{
    if (index >= 0 && index < m_layers.size()) {
        m_activeLayerIndex = index;
        update();
        emit layerChanged();
    }
}

Layer* PixelCanvas::getLayer(int index)
{
    if (index >= 0 && index < m_layers.size()) {
        return m_layers[index];
    }
    return nullptr;
}

void PixelCanvas::zoomIn()
{
    m_zoomFactor = qMin(m_zoomFactor * 1.2, 10.0);
    update();
}

void PixelCanvas::zoomOut()
{
    m_zoomFactor = qMax(m_zoomFactor / 1.2, 0.1);
    update();
}

void PixelCanvas::resetZoom()
{
    m_zoomFactor = 1.0;
    update();
}

void PixelCanvas::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    
    int scaledPixelSize = static_cast<int>(m_pixelSize * m_zoomFactor);
    int scaledWidth = m_canvasWidth * scaledPixelSize;
    int scaledHeight = m_canvasHeight * scaledPixelSize;
    
    // Center the canvas
    int offsetX = (width() - scaledWidth) / 2;
    int offsetY = (height() - scaledHeight) / 2;
    
    // Draw background
    painter.fillRect(offsetX, offsetY, scaledWidth, scaledHeight, m_backgroundColor);
    
    // Draw composite image (all layers)
    QImage composite = getCompositeImage();
    for (int y = 0; y < m_canvasHeight; ++y) {
        for (int x = 0; x < m_canvasWidth; ++x) {
            QColor pixelColor = composite.pixelColor(x, y);
            if (pixelColor.alpha() > 0) {
                painter.fillRect(
                    offsetX + x * scaledPixelSize,
                    offsetY + y * scaledPixelSize,
                    scaledPixelSize,
                    scaledPixelSize,
                    pixelColor
                );
            }
        }
    }
    
    // Draw grid
    if (m_showGrid && m_zoomFactor >= 0.5) {
        painter.setPen(QPen(Qt::lightGray, 1));
        for (int x = 0; x <= m_canvasWidth; ++x) {
            int lineX = offsetX + x * scaledPixelSize;
            painter.drawLine(lineX, offsetY, lineX, offsetY + scaledHeight);
        }
        for (int y = 0; y <= m_canvasHeight; ++y) {
            int lineY = offsetY + y * scaledPixelSize;
            painter.drawLine(offsetX, lineY, offsetX + scaledWidth, lineY);
        }
    }
    
    // Draw border
    painter.setPen(QPen(Qt::black, 2));
    painter.drawRect(offsetX, offsetY, scaledWidth, scaledHeight);
}

QPoint PixelCanvas::pixelFromPoint(const QPoint &point) const
{
    int scaledPixelSize = static_cast<int>(m_pixelSize * m_zoomFactor);
    int scaledWidth = m_canvasWidth * scaledPixelSize;
    int scaledHeight = m_canvasHeight * scaledPixelSize;
    
    int offsetX = (width() - scaledWidth) / 2;
    int offsetY = (height() - scaledHeight) / 2;
    
    int x = (point.x() - offsetX) / scaledPixelSize;
    int y = (point.y() - offsetY) / scaledPixelSize;
    
    if (x < 0 || x >= m_canvasWidth || y < 0 || y >= m_canvasHeight) {
        return QPoint(-1, -1);
    }
    
    return QPoint(x, y);
}

void PixelCanvas::drawPixel(int x, int y)
{
    if (x < 0 || x >= m_canvasWidth || y < 0 || y >= m_canvasHeight) {
        return;
    }
    
    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }
    
    Layer *layer = m_layers[m_activeLayerIndex];
    QImage img = layer->getImage();
    
    if (m_currentTool == Pencil) {
        if (m_useTransparent) {
            img.setPixelColor(x, y, Qt::transparent);
        } else {
            img.setPixelColor(x, y, m_currentColor);
        }
    } else if (m_currentTool == Eraser) {
        img.setPixelColor(x, y, Qt::transparent);
    }
    
    layer->setImage(img);
    update();
    emit pixelChanged();
    emit layerChanged();
}

void PixelCanvas::fillArea(int x, int y, const QColor &targetColor, const QColor &fillColor)
{
    if (x < 0 || x >= m_canvasWidth || y < 0 || y >= m_canvasHeight) {
        return;
    }
    
    if (m_activeLayerIndex < 0 || m_activeLayerIndex >= m_layers.size()) {
        return;
    }
    
    Layer *layer = m_layers[m_activeLayerIndex];
    QImage img = layer->getImage();
    
    if (img.pixelColor(x, y) == fillColor) {
        return;
    }
    
    if (img.pixelColor(x, y) != targetColor) {
        return;
    }
    
    QStack<QPoint> stack;
    stack.push(QPoint(x, y));
    
    while (!stack.isEmpty()) {
        QPoint p = stack.pop();
        int px = p.x();
        int py = p.y();

        if (px < 0 || px >= m_canvasWidth || py < 0 || py >= m_canvasHeight) {
            continue;
        }

        if (img.pixelColor(px, py) != targetColor) {
            continue;
        }

        img.setPixelColor(px, py, fillColor);

        // Only push neighbors if they still match the target color
        if (px + 1 < m_canvasWidth && img.pixelColor(px + 1, py) == targetColor) {
            stack.push(QPoint(px + 1, py));
        }
        if (px - 1 >= 0 && img.pixelColor(px - 1, py) == targetColor) {
            stack.push(QPoint(px - 1, py));
        }
        if (py + 1 < m_canvasHeight && img.pixelColor(px, py + 1) == targetColor) {
            stack.push(QPoint(px, py + 1));
        }
        if (py - 1 >= 0 && img.pixelColor(px, py - 1) == targetColor) {
            stack.push(QPoint(px, py - 1));
        }
    }
    
    layer->setImage(img);
    update();
    emit pixelChanged();
    emit layerChanged();
}

void PixelCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QPoint pixel = pixelFromPoint(event->pos());
        if (pixel.x() >= 0 && pixel.y() >= 0) {
            m_isDrawing = true;
            m_lastPixel = pixel;
            
            if (m_currentTool == FillBucket) {
                if (m_activeLayerIndex >= 0 && m_activeLayerIndex < m_layers.size()) {
                    QImage img = m_layers[m_activeLayerIndex]->getImage();
                    QColor targetColor = img.pixelColor(pixel.x(), pixel.y());
                    QColor fillColor = m_useTransparent ? Qt::transparent : m_currentColor;
                    fillArea(pixel.x(), pixel.y(), targetColor, fillColor);
                }
            } else {
                drawPixel(pixel.x(), pixel.y());
            }
        }
    }
}

void PixelCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isDrawing && (event->buttons() & Qt::LeftButton)) {
        QPoint pixel = pixelFromPoint(event->pos());
        if (pixel.x() >= 0 && pixel.y() >= 0 && pixel != m_lastPixel) {
            m_lastPixel = pixel;
            if (m_currentTool != FillBucket) {
                drawPixel(pixel.x(), pixel.y());
            }
        }
    }
}

void PixelCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_isDrawing = false;
    }
}
