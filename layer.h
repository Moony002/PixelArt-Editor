#ifndef LAYER_H
#define LAYER_H

#include <QImage>
#include <QString>

class Layer
{
public:
    Layer(int width, int height, const QString &name = "Layer");
    Layer(const QImage &image, const QString &name = "Layer");
    
    QImage getImage() const { return m_image; }
    void setImage(const QImage &image);
    QString getName() const { return m_name; }
    void setName(const QString &name) { m_name = name; }
    bool isVisible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }
    float getOpacity() const { return m_opacity; }
    void setOpacity(float opacity) { m_opacity = qBound(0.0f, opacity, 1.0f); }
    
    void resize(int width, int height);

private:
    QImage m_image;
    QString m_name;
    bool m_visible;
    float m_opacity;
};

#endif // LAYER_H
