#include "workspacesettingsdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>
#include <QGroupBox>

WorkspaceSettingsDialog::WorkspaceSettingsDialog(bool isAnimation, QWidget *parent)
    : QDialog(parent)
    , m_backgroundColor(Qt::white)
    , m_isAnimation(isAnimation)
{
    setWindowTitle(isAnimation ? "Animation Settings" : "Image Settings");
    setModal(true);
    resize(350, isAnimation ? 250 : 200);

    QVBoxLayout *layout = new QVBoxLayout(this);

    // Canvas size
    QGroupBox *sizeGroup = new QGroupBox("Canvas Size");
    QVBoxLayout *sizeLayout = new QVBoxLayout(sizeGroup);
    
    QHBoxLayout *widthLayout = new QHBoxLayout();
    widthLayout->addWidget(new QLabel("Width:"));
    m_widthSpinBox = new QSpinBox();
    m_widthSpinBox->setRange(8, 512);
    m_widthSpinBox->setValue(32);
    widthLayout->addWidget(m_widthSpinBox);
    sizeLayout->addLayout(widthLayout);
    
    QHBoxLayout *heightLayout = new QHBoxLayout();
    heightLayout->addWidget(new QLabel("Height:"));
    m_heightSpinBox = new QSpinBox();
    m_heightSpinBox->setRange(8, 512);
    m_heightSpinBox->setValue(32);
    heightLayout->addWidget(m_heightSpinBox);
    sizeLayout->addLayout(heightLayout);
    
    layout->addWidget(sizeGroup);

    // Background color
    QGroupBox *bgGroup = new QGroupBox("Background Color");
    QVBoxLayout *bgLayout = new QVBoxLayout(bgGroup);
    
    m_bgColorButton = new QPushButton();
    m_bgColorButton->setMinimumHeight(40);
    QString style = QString("background-color: %1; border: 2px solid black;").arg(m_backgroundColor.name());
    m_bgColorButton->setStyleSheet(style);
    connect(m_bgColorButton, &QPushButton::clicked, [this]() {
        QColor newColor = QColorDialog::getColor(m_backgroundColor, this, "Select Background Color");
        if (newColor.isValid()) {
            m_backgroundColor = newColor;
            QString style = QString("background-color: %1; border: 2px solid black;").arg(m_backgroundColor.name());
            m_bgColorButton->setStyleSheet(style);
        }
    });
    bgLayout->addWidget(m_bgColorButton);
    
    layout->addWidget(bgGroup);

    // FPS (only for animation)
    if (m_isAnimation) {
        QGroupBox *fpsGroup = new QGroupBox("Animation Settings");
        QVBoxLayout *fpsLayout = new QVBoxLayout(fpsGroup);
        
        QHBoxLayout *fpsRowLayout = new QHBoxLayout();
        fpsRowLayout->addWidget(new QLabel("FPS:"));
        m_fpsSpinBox = new QSpinBox();
        m_fpsSpinBox->setRange(1, 60);
        m_fpsSpinBox->setValue(10);
        fpsRowLayout->addWidget(m_fpsSpinBox);
        fpsLayout->addLayout(fpsRowLayout);
        
        layout->addWidget(fpsGroup);
    } else {
        m_fpsSpinBox = nullptr;
    }

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttonBox);
}

int WorkspaceSettingsDialog::getWidth() const
{
    return m_widthSpinBox->value();
}

int WorkspaceSettingsDialog::getHeight() const
{
    return m_heightSpinBox->value();
}

QColor WorkspaceSettingsDialog::getBackgroundColor() const
{
    return m_backgroundColor;
}

int WorkspaceSettingsDialog::getFPS() const
{
    return m_isAnimation && m_fpsSpinBox ? m_fpsSpinBox->value() : 10;
}
