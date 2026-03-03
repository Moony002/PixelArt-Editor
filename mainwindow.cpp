#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QToolButton>
#include <QButtonGroup>
#include <QSplitter>
#include <QScrollArea>
#include "gifexporter.h"
#include <QDebug>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_isAnimation(false)
    , m_fps(10)
    , m_canvasWidth(32)
    , m_canvasHeight(32)
    , m_backgroundColor(Qt::white)
    , m_workspaceType(WorkspaceSelectionDialog::StaticImage)
    , m_playTimer(nullptr)
    , m_playFrameIndex(0)
    , m_isPlaying(false)
{
    ui->setupUi(this);
    setWindowTitle("Pixel Art Editor");
    
    // Show workspace selection dialog
    WorkspaceSelectionDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        m_workspaceType = dialog.getSelectedWorkspace();
        m_isAnimation = (m_workspaceType == WorkspaceSelectionDialog::Animation);
        initializeWorkspace();
        setupUI();
    } else {
        close();
    }
}

MainWindow::~MainWindow()
{
    if (m_playTimer) {
        if (m_playTimer->isActive()) {
            m_playTimer->stop();
        }
        delete m_playTimer;
        m_playTimer = nullptr;
    }
    delete ui;
}

void MainWindow::initializeWorkspace()
{
    WorkspaceSettingsDialog settingsDialog(m_isAnimation, this);
    if (settingsDialog.exec() == QDialog::Accepted) {
        m_canvasWidth = settingsDialog.getWidth();
        m_canvasHeight = settingsDialog.getHeight();
        m_backgroundColor = settingsDialog.getBackgroundColor();
        m_fps = settingsDialog.getFPS();
    } else {
        close();
        return;
    }
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    
    // Left panel for tools and controls
    QWidget *leftPanel = new QWidget();
    leftPanel->setMaximumWidth(280);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(5, 5, 5, 5);
    
    // Workspace info
    QGroupBox *workspaceGroup = new QGroupBox("Workspace");
    QVBoxLayout *workspaceLayout = new QVBoxLayout(workspaceGroup);
    QLabel *workspaceLabel = new QLabel(m_isAnimation ? "Animation (.GIF)" : "Static Image (.PNG)");
    workspaceLayout->addWidget(workspaceLabel);
    QPushButton *newWorkspaceBtn = new QPushButton("New Workspace");
    connect(newWorkspaceBtn, &QPushButton::clicked, this, &MainWindow::onNewWorkspaceClicked);
    workspaceLayout->addWidget(newWorkspaceBtn);
    QPushButton *settingsBtn = new QPushButton("Settings");
    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::onSettingsClicked);
    workspaceLayout->addWidget(settingsBtn);
    leftLayout->addWidget(workspaceGroup);
    
    // Color Palette (will be placed on the right side of the canvas)
    QGroupBox *paletteGroup = new QGroupBox("Color Palette (256 colors + Transparent)");
    QVBoxLayout *paletteLayout = new QVBoxLayout(paletteGroup);
    paletteLayout->setContentsMargins(5, 5, 5, 5);
    paletteLayout->setSpacing(5);
    
    m_colorPalette = new ColorPalette();
    connect(m_colorPalette, &ColorPalette::colorSelected, this, &MainWindow::onColorSelected);
    connect(m_colorPalette, &ColorPalette::transparentSelected, this, &MainWindow::onTransparentSelected);
    
    // Wrap palette in scroll area for scrolling
    QScrollArea *paletteScrollArea = new QScrollArea();
    paletteScrollArea->setWidget(m_colorPalette);
    paletteScrollArea->setWidgetResizable(false); // Important: false so widget keeps its size
    paletteScrollArea->setMaximumHeight(400);
    paletteScrollArea->setMinimumHeight(200);
    paletteScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    paletteScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    paletteScrollArea->setFrameShape(QFrame::NoFrame);
    paletteScrollArea->setFrameShadow(QFrame::Plain);
    paletteScrollArea->setBackgroundRole(QPalette::Base);
    paletteScrollArea->viewport()->setBackgroundRole(QPalette::Base);
    paletteScrollArea->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    paletteLayout->addWidget(paletteScrollArea);
    
    // Current color display
    QGroupBox *currentColorGroup = new QGroupBox("Current Color");
    QVBoxLayout *currentColorLayout = new QVBoxLayout(currentColorGroup);
    m_colorButton = new QPushButton();
    m_colorButton->setMinimumHeight(40);
    m_colorButton->setText("Black");
    QString style = QString("background-color: black; border: 2px solid black; color: white;");
    m_colorButton->setStyleSheet(style);
    currentColorLayout->addWidget(m_colorButton);
    leftLayout->addWidget(currentColorGroup);
    
    // Tools
    QGroupBox *toolsGroup = new QGroupBox("Tools");
    QVBoxLayout *toolsLayout = new QVBoxLayout(toolsGroup);
    QButtonGroup *toolGroup = new QButtonGroup(this);
    
    QPushButton *pencilBtn = new QPushButton("Pencil");
    pencilBtn->setCheckable(true);
    pencilBtn->setChecked(true);
    toolGroup->addButton(pencilBtn, 0);
    connect(pencilBtn, &QPushButton::clicked, this, &MainWindow::onPencilToolClicked);
    toolsLayout->addWidget(pencilBtn);
    
    QPushButton *eraserBtn = new QPushButton("Eraser");
    eraserBtn->setCheckable(true);
    toolGroup->addButton(eraserBtn, 1);
    connect(eraserBtn, &QPushButton::clicked, this, &MainWindow::onEraserToolClicked);
    toolsLayout->addWidget(eraserBtn);
    
    QPushButton *fillBtn = new QPushButton("Fill Bucket");
    fillBtn->setCheckable(true);
    toolGroup->addButton(fillBtn, 2);
    connect(fillBtn, &QPushButton::clicked, this, &MainWindow::onFillBucketToolClicked);
    toolsLayout->addWidget(fillBtn);
    
    leftLayout->addWidget(toolsGroup);
    
    // Layers
    QGroupBox *layersGroup = new QGroupBox("Layers");
    QVBoxLayout *layersLayout = new QVBoxLayout(layersGroup);
    m_layerList = new QListWidget();
    m_layerList->setMaximumHeight(150);
    connect(m_layerList, &QListWidget::currentRowChanged, this, &MainWindow::onLayerSelectionChanged);
    layersLayout->addWidget(m_layerList);
    
    QHBoxLayout *layerButtonsLayout = new QHBoxLayout();
    QPushButton *addLayerBtn = new QPushButton("+");
    connect(addLayerBtn, &QPushButton::clicked, this, &MainWindow::onAddLayerClicked);
    layerButtonsLayout->addWidget(addLayerBtn);
    
    QPushButton *removeLayerBtn = new QPushButton("-");
    connect(removeLayerBtn, &QPushButton::clicked, this, &MainWindow::onRemoveLayerClicked);
    layerButtonsLayout->addWidget(removeLayerBtn);
    layersLayout->addLayout(layerButtonsLayout);
    
    leftLayout->addWidget(layersGroup);
    
    // View options
    QGroupBox *viewGroup = new QGroupBox("View");
    QVBoxLayout *viewLayout = new QVBoxLayout(viewGroup);
    
    QCheckBox *gridCheckBox = new QCheckBox("Show Grid");
    gridCheckBox->setChecked(true);
    connect(gridCheckBox, &QCheckBox::toggled, this, &MainWindow::onShowGridToggled);
    viewLayout->addWidget(gridCheckBox);
    
    QPushButton *zoomInBtn = new QPushButton("Zoom In");
    connect(zoomInBtn, &QPushButton::clicked, this, &MainWindow::onZoomInClicked);
    viewLayout->addWidget(zoomInBtn);
    
    QPushButton *zoomOutBtn = new QPushButton("Zoom Out");
    connect(zoomOutBtn, &QPushButton::clicked, this, &MainWindow::onZoomOutClicked);
    viewLayout->addWidget(zoomOutBtn);
    
    QPushButton *resetZoomBtn = new QPushButton("Reset Zoom");
    connect(resetZoomBtn, &QPushButton::clicked, this, &MainWindow::onResetZoomClicked);
    viewLayout->addWidget(resetZoomBtn);
    
    leftLayout->addWidget(viewGroup);
    
    // Actions
    QGroupBox *actionsGroup = new QGroupBox("Actions");
    QVBoxLayout *actionsLayout = new QVBoxLayout(actionsGroup);
    
    QPushButton *clearBtn = new QPushButton("Clear Canvas");
    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::onClearCanvasClicked);
    actionsLayout->addWidget(clearBtn);
    
    QPushButton *saveBtn = new QPushButton("Save");
    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    actionsLayout->addWidget(saveBtn);
    
    QPushButton *loadBtn = new QPushButton("Load");
    connect(loadBtn, &QPushButton::clicked, this, &MainWindow::onLoadClicked);
    actionsLayout->addWidget(loadBtn);
    
    leftLayout->addWidget(actionsGroup);
    
    leftLayout->addStretch();
    
    // Canvas
    m_canvas = new PixelCanvas(this);
    // Set the correct canvas size (this will resize the default layer)
    m_canvas->setCanvasSize(m_canvasWidth, m_canvasHeight);
    m_canvas->setBackgroundColor(m_backgroundColor);
    m_canvas->setCurrentColor(QColor(0, 0, 0));

    // Center panel: canvas in the center, palette on the right (used in both modes)
    QWidget *centerPanel = new QWidget();
    QHBoxLayout *centerLayout = new QHBoxLayout(centerPanel);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(8);
    centerLayout->addWidget(m_canvas, 1);
    centerLayout->addWidget(paletteGroup);
    
    // Animation timeline (only for animation workspace)
    if (m_isAnimation) {
        QVBoxLayout *rightLayout = new QVBoxLayout();
        rightLayout->setContentsMargins(0, 0, 0, 0);
        rightLayout->setSpacing(8);
        rightLayout->addWidget(centerPanel, 1);
        
        QGroupBox *timelineGroup = new QGroupBox("Animation Timeline");
        QVBoxLayout *timelineLayout = new QVBoxLayout(timelineGroup);
        m_timeline = new AnimationTimeline();
        connect(m_timeline, &AnimationTimeline::frameSelected, this, &MainWindow::onFrameSelected);
        timelineLayout->addWidget(m_timeline);
        
        QHBoxLayout *frameButtonsLayout = new QHBoxLayout();
        QPushButton *addFrameBtn = new QPushButton("Add Frame");
        connect(addFrameBtn, &QPushButton::clicked, this, &MainWindow::onAddFrameClicked);
        frameButtonsLayout->addWidget(addFrameBtn);
        
        QPushButton *removeFrameBtn = new QPushButton("Remove Frame");
        connect(removeFrameBtn, &QPushButton::clicked, this, &MainWindow::onRemoveFrameClicked);
        frameButtonsLayout->addWidget(removeFrameBtn);
        
        QPushButton *playBtn = new QPushButton("Play");
        connect(playBtn, &QPushButton::clicked, this, &MainWindow::onPlayAnimationClicked);
        frameButtonsLayout->addWidget(playBtn);
        
        timelineLayout->addLayout(frameButtonsLayout);
        rightLayout->addWidget(timelineGroup);
        
        QWidget *rightWidget = new QWidget();
        rightWidget->setLayout(rightLayout);
        mainLayout->addWidget(leftPanel);
        mainLayout->addWidget(rightWidget, 1);
        
        // Initialize with first frame (after everything is set up)
        // Use QTimer to defer this until after the UI is fully constructed
        QTimer::singleShot(0, this, [this]() {
            if (m_isAnimation && m_timeline && m_canvas) {
                onAddFrameClicked();
            }
        });
    } else {
        // Static image workspace: canvas in the center, palette on the right
        mainLayout->addWidget(leftPanel);
        mainLayout->addWidget(centerPanel, 1);
        m_timeline = nullptr;
    }
    
    updateLayerList();
}

void MainWindow::updateLayerList()
{
    if (!m_layerList || !m_canvas) {
        return;
    }
    
    // Block signals to prevent infinite recursion
    m_layerList->blockSignals(true);
    
    m_layerList->clear();
    for (int i = 0; i < m_canvas->getLayerCount(); ++i) {
        Layer *layer = m_canvas->getLayer(i);
        if (layer) {
            QString text = layer->getName();
            if (i == m_canvas->getActiveLayerIndex()) {
                text += " [Active]";
            }
            m_layerList->addItem(text);
        }
    }
    int activeIndex = m_canvas->getActiveLayerIndex();
    if (activeIndex >= 0 && activeIndex < m_layerList->count()) {
        m_layerList->setCurrentRow(activeIndex);
    }
    
    // Re-enable signals
    m_layerList->blockSignals(false);
}

void MainWindow::onColorSelected(int index, const QColor &color)
{
    m_canvas->setCurrentColor(color);
    m_canvas->setTransparentMode(false);
    QString style = QString("background-color: %1; border: 2px solid black;").arg(color.name());
    m_colorButton->setStyleSheet(style);
    m_colorButton->setText(color.name());
}

void MainWindow::onTransparentSelected()
{
    m_canvas->setTransparentMode(true);
    m_colorButton->setText("Transparent");
    m_colorButton->setStyleSheet("background-color: lightgray; border: 2px solid black;");
}

void MainWindow::onPencilToolClicked()
{
    m_canvas->setCurrentTool(PixelCanvas::Pencil);
}

void MainWindow::onEraserToolClicked()
{
    m_canvas->setCurrentTool(PixelCanvas::Eraser);
}

void MainWindow::onFillBucketToolClicked()
{
    m_canvas->setCurrentTool(PixelCanvas::FillBucket);
}

void MainWindow::onClearCanvasClicked()
{
    int ret = QMessageBox::question(this, "Clear Canvas", "Are you sure you want to clear the current layer?",
                                     QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        m_canvas->clearCanvas();
        if (m_isAnimation) {
            saveCurrentFrame();
        }
    }
}

void MainWindow::onShowGridToggled(bool checked)
{
    m_canvas->setShowGrid(checked);
}

void MainWindow::onZoomInClicked()
{
    m_canvas->zoomIn();
}

void MainWindow::onZoomOutClicked()
{
    m_canvas->zoomOut();
}

void MainWindow::onResetZoomClicked()
{
    m_canvas->resetZoom();
}

void MainWindow::onSaveClicked()
{
    if (m_isAnimation) {
        if (!m_timeline) return;
        QString fileName = QFileDialog::getSaveFileName(this, "Save Animation", "",
                                                        "GIF Images (*.gif);;All Files (*)");
        if (!fileName.isEmpty()) {
            saveCurrentFrame();
            QVector<QImage> frames;
            for (int i = 0; i < m_timeline->getFrameCount(); ++i) {
                frames.append(m_timeline->getFrame(i));
            }
            if (!GifExporter::exportGif(fileName, frames, m_fps, m_backgroundColor)) {
                // GifExporter already shows a detailed error message
            }
        }
    } else {
        QString fileName = QFileDialog::getSaveFileName(this, "Save Pixel Art", "",
                                                        "PNG Images (*.png);;All Files (*)");
        if (!fileName.isEmpty()) {
            QImage image = m_canvas->getImage();
            qDebug() << "Static save: image is null?" << image.isNull() << "size:" << image.size();
            qDebug() << "Static save: fileName=" << fileName;
            if (!fileName.endsWith(".png", Qt::CaseInsensitive)) {
                fileName += ".png";
                qDebug() << "Added .png extension, new name:" << fileName;
            }
            if (image.save(fileName)) {
                QMessageBox::information(this, "Success", "Image saved successfully!");
            } else {
                qDebug() << "image.save() failed for" << fileName;
                QMessageBox::warning(this, "Error", "Failed to save image to " + fileName);
            }
        }
    }
}

void MainWindow::onLoadClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Load Pixel Art", "",
                                                    "PNG Images (*.png);;GIF Images (*.gif);;All Files (*)");
    if (!fileName.isEmpty()) {
        QImage image(fileName);
        if (!image.isNull()) {
            if (image.width() > 512 || image.height() > 512) {
                int width = image.width() / 16;
                int height = image.height() / 16;
                image = image.scaled(width, height, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            }
            m_canvas->setImage(image);
            if (m_isAnimation && m_timeline && m_timeline->getFrameCount() > 0) {
                m_timeline->setFrame(0, image);
            }
        } else {
            QMessageBox::warning(this, "Error", "Failed to load image.");
        }
    }
}

void MainWindow::onNewWorkspaceClicked()
{
    int ret = QMessageBox::question(this, "New Workspace", "Create a new workspace? Current work will be lost.",
                                     QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        close();
        MainWindow *newWindow = new MainWindow();
        newWindow->show();
    }
}

void MainWindow::onAddLayerClicked()
{
    m_canvas->addLayer(QString("Layer %1").arg(m_canvas->getLayerCount() + 1));
    updateLayerList();
}

void MainWindow::onRemoveLayerClicked()
{
    int currentRow = m_layerList->currentRow();
    if (currentRow >= 0) {
        m_canvas->removeLayer(currentRow);
        updateLayerList();
    }
}

void MainWindow::onLayerSelectionChanged()
{
    if (!m_layerList || !m_canvas) {
        return;
    }
    int currentRow = m_layerList->currentRow();
    if (currentRow >= 0 && currentRow < m_canvas->getLayerCount()) {
        // Only update if the active layer is actually different
        if (currentRow != m_canvas->getActiveLayerIndex()) {
            m_canvas->setActiveLayer(currentRow);
            // Update the list to reflect the active layer change, but block signals to prevent recursion
            m_layerList->blockSignals(true);
            // Update the text to show [Active] marker
            for (int i = 0; i < m_layerList->count(); ++i) {
                QListWidgetItem *item = m_layerList->item(i);
                if (item && i < m_canvas->getLayerCount()) {
                    Layer *layer = m_canvas->getLayer(i);
                    if (layer) {
                        QString text = layer->getName();
                        if (i == currentRow) {
                            text += " [Active]";
                        }
                        item->setText(text);
                    }
                }
            }
            m_layerList->blockSignals(false);
        }
    }
}

void MainWindow::onFrameSelected(int index)
{
    if (m_isAnimation && m_timeline) {
        if (m_isPlaying) {
            // during playback we simply update the canvas without saving the
            // current image; otherwise the timer would inadvertently overwrite
            // timeline frames with whatever was visible.
            displayFrame(index);
        } else {
            // normal user-driven frame switch saves the existing canvas state
            saveCurrentFrame();
            displayFrame(index);
        }
    }
}

// Helper used during playback to show a frame without implicitly saving the
// contents of whatever was previously visible.  This avoids overwriting frames
// in the timeline when the timer is cycling through them.
void MainWindow::displayFrame(int index)
{
    if (m_isAnimation && m_timeline) {
        QImage frame = m_timeline->getFrame(index);
        if (!frame.isNull()) {
            m_canvas->setImage(frame);
        }
    }
}

void MainWindow::onAddFrameClicked()
{
    if (m_isAnimation && m_timeline) {
        saveCurrentFrame();
        QImage newFrame = m_canvas->getCompositeImage();
        m_timeline->addFrame(newFrame);
        m_timeline->setCurrentFrame(m_timeline->getFrameCount() - 1);
    }
}

void MainWindow::onRemoveFrameClicked()
{
    if (m_isAnimation && m_timeline) {
        int currentFrame = m_timeline->getCurrentFrame();
        if (m_timeline->getFrameCount() > 1) {
            m_timeline->removeFrame(currentFrame);
            if (currentFrame < m_timeline->getFrameCount()) {
                onFrameSelected(currentFrame);
            } else if (m_timeline->getFrameCount() > 0) {
                onFrameSelected(m_timeline->getFrameCount() - 1);
            }
        }
    }
}

void MainWindow::onPlayAnimationClicked()
{
    if (m_isAnimation && m_timeline && m_timeline->getFrameCount() > 0) {
        saveCurrentFrame();
        // Simple animation preview - cycle through frames
        if (m_playTimer && m_playTimer->isActive()) {
            m_playTimer->stop();
            delete m_playTimer;
            m_playTimer = nullptr;
            m_playFrameIndex = 0;
            m_isPlaying = false;
            return;
        }

        // start playback from the beginning of the timeline
        m_playFrameIndex = 0;
        m_isPlaying = true;
        m_playTimer = new QTimer(this);
        connect(m_playTimer, &QTimer::timeout, [this]() {
            if (!m_timeline) return;
            int frameCount = m_timeline->getFrameCount();
            if (frameCount > 0) {
                // advance frame; the slot will update the canvas without saving
                // when m_isPlaying is true
                m_timeline->setCurrentFrame(m_playFrameIndex);
                m_playFrameIndex = (m_playFrameIndex + 1) % frameCount;
            }
        });
        m_playTimer->start(1000 / m_fps);
    }
}

void MainWindow::onSettingsClicked()
{
    WorkspaceSettingsDialog settingsDialog(m_isAnimation, this);
    if (settingsDialog.exec() == QDialog::Accepted) {
        int width = settingsDialog.getWidth();
        int height = settingsDialog.getHeight();
        m_backgroundColor = settingsDialog.getBackgroundColor();
        m_fps = settingsDialog.getFPS();
        m_canvas->setCanvasSize(width, height);
        m_canvas->setBackgroundColor(m_backgroundColor);
    }
}

void MainWindow::updateCanvasFromFrame()
{
    // Called when switching frames
}

void MainWindow::saveCurrentFrame()
{
    if (m_isAnimation && m_timeline && m_canvas) {
        int currentFrame = m_timeline->getCurrentFrame();
        qDebug() << "saveCurrentFrame: frame" << currentFrame << "isPlaying=" << m_isPlaying;
        if (currentFrame >= 0 && currentFrame < m_timeline->getFrameCount()) {
            QImage frame = m_canvas->getCompositeImage();
            if (!frame.isNull()) {
                m_timeline->setFrame(currentFrame, frame);
            }
        }
    }
}
