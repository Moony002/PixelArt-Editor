#ifndef GIFEXPORTER_H
#define GIFEXPORTER_H

#include <QString>
#include <QVector>
#include <QImage>

class GifExporter
{
public:
    static bool exportGif(const QString &fileName, const QVector<QImage> &frames, 
                         int fps, const QColor &backgroundColor = Qt::white);
    
private:
    static int calculateDelay(int fps);
};

#endif // GIFEXPORTER_H
