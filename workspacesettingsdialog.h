#ifndef WORKSPACESETTINGSDIALOG_H
#define WORKSPACESETTINGSDIALOG_H

#include <QDialog>
#include <QSpinBox>
#include <QColorDialog>
#include <QPushButton>
#include <QColor>

class WorkspaceSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WorkspaceSettingsDialog(bool isAnimation, QWidget *parent = nullptr);
    
    int getWidth() const;
    int getHeight() const;
    QColor getBackgroundColor() const;
    int getFPS() const;

private:
    QSpinBox *m_widthSpinBox;
    QSpinBox *m_heightSpinBox;
    QPushButton *m_bgColorButton;
    QColor m_backgroundColor;
    QSpinBox *m_fpsSpinBox;
    bool m_isAnimation;
};

#endif // WORKSPACESETTINGSDIALOG_H
