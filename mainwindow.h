#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QColorDialog>
#include <QSpinBox>
#include <QPushButton>
#include <QListWidget>
#include <QTimer>
#include "pixelcanvas.h"
#include "workspaceselectiondialog.h"
#include "colorpalette.h"
#include "animationtimeline.h"
#include "workspacesettingsdialog.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onColorSelected(int index, const QColor &color);
    void onTransparentSelected();
    void onPencilToolClicked();
    void onEraserToolClicked();
    void onFillBucketToolClicked();
    void onClearCanvasClicked();
    void onShowGridToggled(bool checked);
    void onZoomInClicked();
    void onZoomOutClicked();
    void onResetZoomClicked();
    void onSaveClicked();
    void onLoadClicked();
    void onNewWorkspaceClicked();
    void onAddLayerClicked();
    void onRemoveLayerClicked();
    void onLayerSelectionChanged();
    void onFrameSelected(int index);
    // display a frame without saving the current canvas state (used during playback)
    void displayFrame(int index);
    void onAddFrameClicked();
    void onRemoveFrameClicked();
    void onPlayAnimationClicked();
    void onSettingsClicked();

private:
    void setupUI();
    void initializeWorkspace();
    void updateLayerList();
    void updateCanvasFromFrame();
    void saveCurrentFrame();
    bool m_isAnimation;
    int m_fps;
    int m_canvasWidth;
    int m_canvasHeight;
    QColor m_backgroundColor;
    
    Ui::MainWindow *ui;
    PixelCanvas *m_canvas;
    ColorPalette *m_colorPalette;
    AnimationTimeline *m_timeline;
    QListWidget *m_layerList;
    QPushButton *m_colorButton;
    WorkspaceSelectionDialog::WorkspaceType m_workspaceType;
    QTimer *m_playTimer;
    int m_playFrameIndex;
    bool m_isPlaying;
};

#endif // MAINWINDOW_H
