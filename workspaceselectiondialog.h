#ifndef WORKSPACESELECTIONDIALOG_H
#define WORKSPACESELECTIONDIALOG_H

#include <QDialog>
#include <QPushButton>

class WorkspaceSelectionDialog : public QDialog
{
    Q_OBJECT

public:
    enum WorkspaceType {
        StaticImage,
        Animation
    };

    explicit WorkspaceSelectionDialog(QWidget *parent = nullptr);
    WorkspaceType getSelectedWorkspace() const { return m_selectedWorkspace; }

private slots:
    void onStaticImageClicked();
    void onAnimationClicked();

private:
    WorkspaceType m_selectedWorkspace;
    QPushButton *m_staticImageBtn;
    QPushButton *m_animationBtn;
};

#endif // WORKSPACESELECTIONDIALOG_H
