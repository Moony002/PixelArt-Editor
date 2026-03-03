#include "colorpalette.h"
#include <QPainter>
#include <QMouseEvent>
#include <cmath>
#include <algorithm>
#include <climits>

ColorPalette::ColorPalette(QWidget *parent)
    : QWidget(parent)
    , m_selectedIndex(0)
    , m_colorsPerRow(16)
    , m_colorSize(20)
    , m_showTransparent(true)
{
    createDefaultPalette();
    // Set size policy - allow horizontal expansion but keep vertical fixed
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    // Calculate size directly (same as sizeHint)
    int rows = (256 + m_colorsPerRow - 1) / m_colorsPerRow;
    int height = rows * m_colorSize;
    if (m_showTransparent) {
        height += m_colorSize + 5; // Add space for transparent color
    }
    int width = m_colorsPerRow * m_colorSize;
    QSize widgetSize(width, height);
    setMinimumSize(widgetSize);
    setMaximumSize(widgetSize);
    resize(widgetSize);
    
    // Set background to match parent
    setAutoFillBackground(true);
}

void ColorPalette::createDefaultPalette()
{
    m_palette.clear();
    m_palette.reserve(256);
    
    // Create a standard 256-color palette
    // Start with basic colors
    m_palette.append(QColor(0, 0, 0));       // Black
    m_palette.append(QColor(255, 255, 255)); // White
    
    // Grayscale
    for (int i = 1; i < 16; ++i) {
        int gray = (i * 255) / 15;
        m_palette.append(QColor(gray, gray, gray));
    }
    
    // RGB cube (6x6x6 = 216 colors)
    for (int r = 0; r < 6; ++r) {
        for (int g = 0; g < 6; ++g) {
            for (int b = 0; b < 6; ++b) {
                int red = (r * 255) / 5;
                int green = (g * 255) / 5;
                int blue = (b * 255) / 5;
                m_palette.append(QColor(red, green, blue));
            }
        }
    }
    
    // Fill remaining slots with variations
    while (m_palette.size() < 256) {
        int r = (m_palette.size() * 37) % 256;
        int g = (m_palette.size() * 73) % 256;
        int b = (m_palette.size() * 101) % 256;
        m_palette.append(QColor(r, g, b));
    }
    
    // Ensure exactly 256 colors
    m_palette.resize(256);
}

void ColorPalette::initializeDefaultPalette()
{
    createDefaultPalette();
    update();
}

void ColorPalette::setCustomPalette(const QVector<QColor> &colors)
{
    m_palette = colors;
    if (m_palette.size() < 256) {
        m_palette.resize(256);
    }
    update();
}

QColor ColorPalette::getColor(int index) const
{
    if (index >= 0 && index < 256) {
        return m_palette[index];
    }
    return QColor(0, 0, 0);
}

int ColorPalette::getColorIndex(const QColor &color) const
{
    if (!color.isValid() || color.alpha() == 0) {
        return 256; // Transparent
    }
    
    // Find closest color in palette using squared distance (avoid sqrt/pow)
    int closestIndex = 0;
    unsigned long long minDistSq = ULLONG_MAX;

    for (int i = 0; i < m_palette.size(); ++i) {
        QColor palColor = m_palette[i];
        long dr = color.red() - palColor.red();
        long dg = color.green() - palColor.green();
        long db = color.blue() - palColor.blue();
        unsigned long long distSq = static_cast<unsigned long long>(dr * dr + dg * dg + db * db);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestIndex = i;
        }
    }

    return closestIndex;
}

void ColorPalette::setSelectedIndex(int index)
{
    if (index >= 0 && index <= 256) {
        m_selectedIndex = index;
        update();
    }
}

QPoint ColorPalette::indexToPosition(int index) const
{
    if (index == 256) {
        // Transparent color position (below palette)
        int row = (256 + m_colorsPerRow - 1) / m_colorsPerRow;
        return QPoint(0, row * m_colorSize + 5);
    }
    
    int row = index / m_colorsPerRow;
    int col = index % m_colorsPerRow;
    return QPoint(col * m_colorSize, row * m_colorSize);
}

int ColorPalette::positionToIndex(const QPoint &pos) const
{
    int col = pos.x() / m_colorSize;
    int row = pos.y() / m_colorSize;
    int index = row * m_colorsPerRow + col;
    
    // Check if clicking on transparent area (must check before regular index check)
    if (m_showTransparent) {
        int transparentRow = (256 + m_colorsPerRow - 1) / m_colorsPerRow;
        // Check if click is in the transparent color area (first 2 columns of transparent row)
        if (row == transparentRow && col >= 0 && col < 2) {
            return 256;
        }
    }
    
    if (index >= 0 && index < 256) {
        return index;
    }
    
    return -1;
}

void ColorPalette::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    
    // Fill background
    painter.fillRect(rect(), palette().color(QPalette::Base));
    
    // Draw palette colors
    for (int i = 0; i < 256; ++i) {
        QPoint pos = indexToPosition(i);
        QRect rect(pos.x(), pos.y(), m_colorSize - 1, m_colorSize - 1);
        
        // Only draw if visible
        if (rect.intersects(event->rect())) {
            painter.fillRect(rect, m_palette[i]);
            
            // Draw selection border
            if (i == m_selectedIndex) {
                painter.setPen(QPen(Qt::black, 2));
                painter.drawRect(rect.adjusted(-1, -1, 1, 1));
            } else {
                painter.setPen(QPen(Qt::gray, 1));
                painter.drawRect(rect);
            }
        }
    }
    
    // Draw transparent color
    if (m_showTransparent) {
        QPoint pos = indexToPosition(256);
        QRect rect(pos.x(), pos.y(), m_colorSize * 2, m_colorSize - 1);
        
        // Only draw if visible
        if (rect.intersects(event->rect())) {
            // Draw checkerboard pattern for transparency
            painter.fillRect(rect, Qt::white);
            painter.setPen(Qt::NoPen);
            int checkSize = 4;
            for (int y = 0; y < rect.height(); y += checkSize) {
                for (int x = 0; x < rect.width(); x += checkSize) {
                    if ((x / checkSize + y / checkSize) % 2 == 0) {
                        painter.fillRect(rect.x() + x, rect.y() + y, checkSize, checkSize, Qt::lightGray);
                    }
                }
            }
            
            painter.setPen(QPen(Qt::black, 2));
            painter.drawText(rect, Qt::AlignCenter, "T");
            
            if (m_selectedIndex == 256) {
                painter.setPen(QPen(Qt::red, 3));
                painter.drawRect(rect.adjusted(-1, -1, 1, 1));
            }
        }
    }
}

QSize ColorPalette::sizeHint() const
{
    int rows = (256 + m_colorsPerRow - 1) / m_colorsPerRow;
    int height = rows * m_colorSize;
    if (m_showTransparent) {
        height += m_colorSize + 5; // Add space for transparent color
    }
    int width = m_colorsPerRow * m_colorSize;
    return QSize(width, height);
}

void ColorPalette::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        int index = positionToIndex(event->pos());
        if (index >= 0 && index <= 256) {
            m_selectedIndex = index;
            update();
            
            if (index == 256) {
                emit transparentSelected();
            } else {
                emit colorSelected(index, m_palette[index]);
            }
        }
    }
}
