#include "gifexporter.h"
#include <QColor>
#include <QDebug>
#include <QMessageBox>
#include <QImage>
#include <QtGlobal>
#include <gif_lib.h>

// Helper: build a global color palette (up to 256 colors) from all frames.
// Returns a ColorMapObject* and fills backgroundIndex with the index closest to backgroundColor.
static ColorMapObject *buildGlobalColorMap(const QVector<QImage> &frames,
                                           const QColor &backgroundColor,
                                           int &backgroundIndex)
{
    struct ColorEntry {
        int r, g, b;
    };

    QVector<ColorEntry> colors;
    colors.reserve(256);

    auto addColor = [&](int r, int g, int b) {
        for (const auto &c : colors) {
            if (c.r == r && c.g == g && c.b == b)
                return;
        }
        if (colors.size() < 256) {
            colors.push_back({r, g, b});
        }
    };

    // Collect unique colors from frames (clamped to 256)
    for (const QImage &img : frames) {
        QImage frame = img.convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < frame.height(); ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(frame.constScanLine(y));
            for (int x = 0; x < frame.width(); ++x) {
                QRgb p = line[x];
                int a = qAlpha(p);
                if (a == 0) {
                    // Treat fully transparent as background color
                    addColor(backgroundColor.red(), backgroundColor.green(), backgroundColor.blue());
                } else {
                    addColor(qRed(p), qGreen(p), qBlue(p));
                }
                if (colors.size() >= 256)
                    break;
            }
            if (colors.size() >= 256)
                break;
        }
        if (colors.size() >= 256)
            break;
    }

    if (colors.isEmpty()) {
        colors.push_back({backgroundColor.red(), backgroundColor.green(), backgroundColor.blue()});
    }

    // Ensure color count is a power of two between 2 and 256
    int colorCount = 1;
    while (colorCount < colors.size() && colorCount < 256) {
        colorCount <<= 1;
    }
    if (colorCount < 2)
        colorCount = 2;
    if (colorCount > 256)
        colorCount = 256;

    ColorMapObject *colorMap = GifMakeMapObject(colorCount, nullptr);
    if (!colorMap) {
        return nullptr;
    }

    // Fill color map
    for (int i = 0; i < colorCount; ++i) {
        GifColorType &c = colorMap->Colors[i];
        if (i < colors.size()) {
            c.Red   = static_cast<GifByteType>(colors[i].r);
            c.Green = static_cast<GifByteType>(colors[i].g);
            c.Blue  = static_cast<GifByteType>(colors[i].b);
        } else {
            c.Red = c.Green = c.Blue = 0;
        }
    }

    // Find background index (closest color)
    double bestDist = 1e12;
    backgroundIndex = 0;
    for (int i = 0; i < colorCount; ++i) {
        int dr = int(colorMap->Colors[i].Red)   - backgroundColor.red();
        int dg = int(colorMap->Colors[i].Green) - backgroundColor.green();
        int db = int(colorMap->Colors[i].Blue)  - backgroundColor.blue();
        double dist = double(dr * dr + dg * dg + db * db);
        if (dist < bestDist) {
            bestDist = dist;
            backgroundIndex = i;
        }
    }

    return colorMap;
}

// Map an RGB color to the nearest palette index
static GifByteType mapColorToIndex(const ColorMapObject *colorMap, int r, int g, int b)
{
    int colorCount = colorMap->ColorCount;
    int bestIndex = 0;
    int bestDist = INT_MAX;

    for (int i = 0; i < colorCount; ++i) {
        int dr = int(colorMap->Colors[i].Red)   - r;
        int dg = int(colorMap->Colors[i].Green) - g;
        int db = int(colorMap->Colors[i].Blue)  - b;
        int dist = dr * dr + dg * dg + db * db;
        if (dist < bestDist) {
            bestDist = dist;
            bestIndex = i;
        }
    }
    return static_cast<GifByteType>(bestIndex);
}

bool GifExporter::exportGif(const QString &fileName, const QVector<QImage> &frames, 
                            int fps, const QColor &backgroundColor)
{
    if (frames.isEmpty()) {
        return false;
    }

    const int width  = frames[0].width();
    const int height = frames[0].height();
    if (width <= 0 || height <= 0) {
        return false;
    }

    // Ensure all frames are the same size
    for (const QImage &img : frames) {
        if (img.width() != width || img.height() != height) {
            QMessageBox::warning(nullptr, "GIF Export",
                                 "All frames must have the same size to export as GIF.");
            return false;
        }
    }

    int bgIndex = 0;
    ColorMapObject *colorMap = buildGlobalColorMap(frames, backgroundColor, bgIndex);
    if (!colorMap) {
        QMessageBox::warning(nullptr, "GIF Export",
                             "Failed to create GIF color map (out of memory).");
        return false;
    }

    int errorCode = GIF_OK;
    QByteArray fileNameBytes = fileName.toLocal8Bit();
    GifFileType *gif = EGifOpenFileName(fileNameBytes.constData(), false, &errorCode);
    if (!gif) {
        GifFreeMapObject(colorMap);
        QMessageBox::warning(nullptr, "GIF Export",
                             QString("Failed to open GIF file for writing.\nError code: %1").arg(errorCode));
        return false;
    }

    // Use GIF89a for animation support
    EGifSetGifVersion(gif, true);

    // Logical Screen Descriptor
    int colorRes = GifBitSize(colorMap->ColorCount);
    if (EGifPutScreenDesc(gif, width, height, colorRes, bgIndex, colorMap) == GIF_ERROR) {
        EGifCloseFile(gif, &errorCode);
        GifFreeMapObject(colorMap);
        QMessageBox::warning(nullptr, "GIF Export", "Failed to write GIF screen descriptor.");
        return false;
    }

    // Application extension for looping (NETSCAPE2.0)
    {
        char appId[12] = "NETSCAPE2.0";
        unsigned char appData[3] = {1, 0, 0}; // 0 = infinite loop
        if (EGifPutExtensionLeader(gif, APPLICATION_EXT_FUNC_CODE) == GIF_ERROR ||
            EGifPutExtensionBlock(gif, 11, appId) == GIF_ERROR ||
            EGifPutExtensionBlock(gif, 3, appData) == GIF_ERROR ||
            EGifPutExtensionTrailer(gif) == GIF_ERROR) {
            EGifCloseFile(gif, &errorCode);
            GifFreeMapObject(colorMap);
            QMessageBox::warning(nullptr, "GIF Export", "Failed to write GIF loop extension.");
            return false;
        }
    }

    // Delay in hundredths of a second
    int delayCs = calculateDelay(fps) / 10;
    if (delayCs <= 0) delayCs = 1;

    // Encode each frame
    for (int fi = 0; fi < frames.size(); ++fi) {
        QImage frame = frames[fi].convertToFormat(QImage::Format_ARGB32);

        // Graphics Control Extension for this frame
        GraphicsControlBlock gcb;
        gcb.DisposalMode = DISPOSE_DO_NOT;
        gcb.UserInputFlag = false;
        gcb.DelayTime = delayCs;
        gcb.TransparentColor = NO_TRANSPARENT_COLOR; // We treat transparent pixels as background

        GifByteType gce[4];
        size_t gceSize = EGifGCBToExtension(&gcb, gce);
        if (EGifPutExtension(gif, GRAPHICS_EXT_FUNC_CODE, int(gceSize), gce) == GIF_ERROR) {
            EGifCloseFile(gif, &errorCode);
            GifFreeMapObject(colorMap);
            QMessageBox::warning(nullptr, "GIF Export", "Failed to write graphics control extension.");
            return false;
        }

        // Image Descriptor
        if (EGifPutImageDesc(gif, 0, 0, width, height, false, nullptr) == GIF_ERROR) {
            EGifCloseFile(gif, &errorCode);
            GifFreeMapObject(colorMap);
            QMessageBox::warning(nullptr, "GIF Export", "Failed to write GIF image descriptor.");
            return false;
        }

        // Convert frame to indexed color using the palette
        QVector<GifByteType> lineBuffer(width);
        for (int y = 0; y < height; ++y) {
            const QRgb *srcLine = reinterpret_cast<const QRgb *>(frame.constScanLine(y));
            for (int x = 0; x < width; ++x) {
                QRgb p = srcLine[x];
                int a = qAlpha(p);
                int r, g, b;
                if (a == 0) {
                    r = backgroundColor.red();
                    g = backgroundColor.green();
                    b = backgroundColor.blue();
                } else {
                    r = qRed(p);
                    g = qGreen(p);
                    b = qBlue(p);
                }
                lineBuffer[x] = mapColorToIndex(colorMap, r, g, b);
            }
            if (EGifPutLine(gif, lineBuffer.data(), width) == GIF_ERROR) {
                EGifCloseFile(gif, &errorCode);
                GifFreeMapObject(colorMap);
                QMessageBox::warning(nullptr, "GIF Export", "Failed to write GIF image data.");
                return false;
            }
        }
    }

    if (EGifCloseFile(gif, &errorCode) == GIF_ERROR) {
        GifFreeMapObject(colorMap);
        QMessageBox::warning(nullptr, "GIF Export",
                             QString("Failed to finalize GIF file.\nError code: %1").arg(errorCode));
        return false;
    }

    GifFreeMapObject(colorMap);

    QMessageBox::information(nullptr, "GIF Export", "Animation saved successfully as GIF.");
    return true;
}

int GifExporter::calculateDelay(int fps)
{
    if (fps <= 0) fps = 10;
    return 1000 / fps; // Delay in milliseconds
}
