#include "animationtimeline.h"
#include <QPainter>
#include <QMouseEvent>

AnimationTimeline::AnimationTimeline(QWidget *parent)
    : QWidget(parent)
    , m_currentFrame(0)
    , m_frameThumbnailSize(60)
{
    setMinimumHeight(100);
    setMaximumHeight(120);
}

void AnimationTimeline::addFrame(const QImage &image)
{
    m_frames.append(image);
    // Maintain thumbnail cache
    m_thumbnails.append(image.scaled(m_frameThumbnailSize, m_frameThumbnailSize,
                                     Qt::KeepAspectRatio, Qt::FastTransformation));
    if (m_currentFrame < 0) {
        m_currentFrame = 0;
    }
    update();
    emit frameAdded();
}

void AnimationTimeline::removeFrame(int index)
{
    if (index >= 0 && index < m_frames.size() && m_frames.size() > 1) {
        m_frames.removeAt(index);
        if (index >= 0 && index < m_thumbnails.size()) {
            m_thumbnails.removeAt(index);
        }
        if (m_currentFrame >= m_frames.size()) {
            m_currentFrame = m_frames.size() - 1;
        }
        update();
        emit frameRemoved(index);
    }
}

void AnimationTimeline::setFrame(int index, const QImage &image)
{
    if (index >= 0 && index < m_frames.size()) {
        m_frames[index] = image;
        if (index >= 0 && index < m_thumbnails.size()) {
            m_thumbnails[index] = image.scaled(m_frameThumbnailSize, m_frameThumbnailSize,
                                               Qt::KeepAspectRatio, Qt::FastTransformation);
        }
        update();
    }
}

QImage AnimationTimeline::getFrame(int index) const
{
    if (index >= 0 && index < m_frames.size()) {
        return m_frames[index];
    }
    return QImage();
}

void AnimationTimeline::setCurrentFrame(int index)
{
    if (index >= 0 && index < m_frames.size()) {
        m_currentFrame = index;
        update();
        emit frameSelected(index);
    }
}

void AnimationTimeline::clear()
{
    m_frames.clear();
    m_currentFrame = 0;
    m_thumbnails.clear();
    update();
}

void AnimationTimeline::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    
    int x = 5;
    int y = 5;
    
    for (int i = 0; i < m_frames.size(); ++i) {
        QRect frameRect(x, y, m_frameThumbnailSize, m_frameThumbnailSize);
        
        // Draw frame thumbnail (use cached scaled image if available)
        if (i >= 0 && i < m_thumbnails.size() && !m_thumbnails[i].isNull()) {
            painter.drawImage(frameRect.topLeft(), m_thumbnails[i]);
        } else {
            QImage thumbnail = m_frames[i].scaled(m_frameThumbnailSize, m_frameThumbnailSize,
                                                 Qt::KeepAspectRatio, Qt::FastTransformation);
            if (i >= m_thumbnails.size()) {
                m_thumbnails.resize(i + 1);
            }
            m_thumbnails[i] = thumbnail;
            painter.drawImage(frameRect.topLeft(), thumbnail);
        }
        
        // Draw frame number
        painter.setPen(Qt::black);
        painter.drawText(frameRect.adjusted(2, 2, -2, -2), Qt::AlignTop | Qt::AlignLeft, 
                        QString::number(i + 1));
        
        // Draw selection border
        if (i == m_currentFrame) {
            painter.setPen(QPen(Qt::red, 3));
            painter.drawRect(frameRect.adjusted(-1, -1, 1, 1));
        } else {
            painter.setPen(QPen(Qt::gray, 1));
            painter.drawRect(frameRect);
        }
        
        x += m_frameThumbnailSize + 10;
        if (x + m_frameThumbnailSize > width()) {
            x = 5;
            y += m_frameThumbnailSize + 10;
        }
    }
}

void AnimationTimeline::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        int x = 5;
        int y = 5;
        
        for (int i = 0; i < m_frames.size(); ++i) {
            QRect frameRect(x, y, m_frameThumbnailSize, m_frameThumbnailSize);
            if (frameRect.contains(event->pos())) {
                setCurrentFrame(i);
                return;
            }
            
            x += m_frameThumbnailSize + 10;
            if (x + m_frameThumbnailSize > width()) {
                x = 5;
                y += m_frameThumbnailSize + 10;
            }
        }
    }
}
