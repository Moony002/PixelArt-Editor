#include "workspaceselectiondialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>

WorkspaceSelectionDialog::WorkspaceSelectionDialog(QWidget *parent)
    : QDialog(parent)
    , m_selectedWorkspace(StaticImage)
{
    setWindowTitle("Select Workspace");
    setModal(true);
    resize(400, 200);

    QVBoxLayout *layout = new QVBoxLayout(this);

    QLabel *label = new QLabel("Choose workspace type:");
    layout->addWidget(label);

    m_staticImageBtn = new QPushButton("Create Static Image (.PNG)");
    m_staticImageBtn->setMinimumHeight(50);
    connect(m_staticImageBtn, &QPushButton::clicked, this, &WorkspaceSelectionDialog::onStaticImageClicked);
    layout->addWidget(m_staticImageBtn);

    m_animationBtn = new QPushButton("Create Animation (.GIF)");
    m_animationBtn->setMinimumHeight(50);
    connect(m_animationBtn, &QPushButton::clicked, this, &WorkspaceSelectionDialog::onAnimationClicked);
    layout->addWidget(m_animationBtn);

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttonBox);
}

void WorkspaceSelectionDialog::onStaticImageClicked()
{
    m_selectedWorkspace = StaticImage;
    accept();
}

void WorkspaceSelectionDialog::onAnimationClicked()
{
    m_selectedWorkspace = Animation;
    accept();
}
