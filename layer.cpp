#include "layer.h"
#include <QPainter>

Layer::Layer(int width, int height, const QString &name)
    : m_name(name)
    , m_visible(true)
    , m_opacity(1.0f)
{
    m_image = QImage(width, height, QImage::Format_ARGB32);
    m_image.fill(Qt::transparent);
}

Layer::Layer(const QImage &image, const QString &name)
    : m_image(image.copy())
    , m_name(name)
    , m_visible(true)
    , m_opacity(1.0f)
{
}

void Layer::setImage(const QImage &image)
{
    m_image = image.copy();
}

void Layer::resize(int width, int height)
{
    if (m_image.isNull()) {
        // If image is null, create a new one
        m_image = QImage(width, height, QImage::Format_ARGB32);
        m_image.fill(Qt::transparent);
        return;
    }

    // If sizes match, keep existing image (avoid clearing it)
    if (m_image.width() == width && m_image.height() == height) {
        return;
    }

    // Scale existing image
    m_image = m_image.scaled(width, height, Qt::IgnoreAspectRatio, Qt::FastTransformation);
}
