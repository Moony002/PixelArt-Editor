#ifndef ANIMATIONTIMELINE_H
#define ANIMATIONTIMELINE_H

#include <QWidget>
#include <QVector>
#include <QImage>
#include <QMouseEvent>
#include <QPaintEvent>

class AnimationTimeline : public QWidget
{
    Q_OBJECT

public:
    explicit AnimationTimeline(QWidget *parent = nullptr);
    
    void addFrame(const QImage &image);
    void removeFrame(int index);
    void setFrame(int index, const QImage &image);
    QImage getFrame(int index) const;
    int getFrameCount() const { return m_frames.size(); }
    void setCurrentFrame(int index);
    int getCurrentFrame() const { return m_currentFrame; }
    void clear();

signals:
    void frameSelected(int index);
    void frameAdded();
    void frameRemoved(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QVector<QImage> m_frames;
    int m_currentFrame;
    int m_frameThumbnailSize;
    QVector<QImage> m_thumbnails;
};

#endif // ANIMATIONTIMELINE_H
