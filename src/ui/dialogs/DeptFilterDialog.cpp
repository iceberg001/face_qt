#include "DeptFilterDialog.h"
#include "Theme.h"
#include "Common.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QPixmap>
#include <QPalette>
#include <QColor>
#include <QMouseEvent>

namespace {

void setLabelColor(QLabel* label, const QString& color)
{
    QPalette p = label->palette();
    p.setColor(QPalette::WindowText, QColor(color));
    label->setPalette(p);
}

QPushButton* closeButton(QWidget* parent)
{
    QPushButton* b = new QPushButton(parent);
    b->setFixedSize(32, 24);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(QStringLiteral(
        "QPushButton { border: 0px; border-image: url(\"%1\"); }"
        "QPushButton:hover { border-image: url(\"%2\"); }"
        "QPushButton:pressed { border-image: url(\"%2\"); }")
        .arg(Theme::img("winbtn_close.png"), Theme::img("winbtn_close_hover.png")));
    return b;
}

} // namespace

DeptFilterDialog::DeptFilterDialog(QWidget* parent)
    : QDialog(parent)
{
    setModal(true);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
    setFixedSize(320, 180);
    setWindowTitle(QStringLiteral("部门筛选"));
    setStyleSheet(QStringLiteral("QDialog { background: #101828; }"));

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题栏 40 =====
    QWidget* titleBar = new QWidget(this);
    titleBar->setFixedHeight(40);
    titleBar->setObjectName(QStringLiteral("deptFilterTitle"));
    titleBar->setStyleSheet(QStringLiteral("#deptFilterTitle { background: #101828; }"));
    QHBoxLayout* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(14, 0, 6, 0);
    tl->setSpacing(0);
    QLabel* icon = new QLabel(titleBar);
    icon->setFixedSize(16, 16);
    icon->setPixmap(QPixmap(Theme::img("icon_filter.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    tl->addWidget(icon);
    tl->addSpacing(6);
    tl->addWidget(Theme::label(titleBar, QStringLiteral("部门筛选"), 3, QStringLiteral("#E4EAF4")));
    tl->addStretch(1);
    QPushButton* closeBtn = closeButton(titleBar);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    tl->addWidget(closeBtn);
    root->addWidget(titleBar);

    root->addSpacing(12);

    // ===== 部门选择 26 =====
    QWidget* comboRow = new QWidget(this);
    comboRow->setFixedHeight(26);
    QHBoxLayout* cl = new QHBoxLayout(comboRow);
    cl->setContentsMargins(16, 0, 16, 0);
    cl->setSpacing(0);
    QLabel* name = Theme::label(comboRow, QStringLiteral("部门"), 1, QStringLiteral("#A0AEC0"));
    name->setFixedWidth(46);
    cl->addWidget(name);
    m_combo = new QComboBox(comboRow);
    m_combo->setFixedHeight(26);
    Theme::applyCombo(m_combo);
    m_combo->addItem(QStringLiteral("全部部门"));
    cl->addWidget(m_combo, 1);
    root->addWidget(comboRow);

    root->addSpacing(10);
    m_tip = Theme::label(this, QString(), 1, QStringLiteral("#24BE78"), Qt::AlignCenter);
    m_tip->setFixedHeight(18);
    root->addWidget(m_tip);

    // ===== 按钮 36 =====
    QWidget* btnRow = new QWidget(this);
    btnRow->setFixedHeight(36);
    QHBoxLayout* bl = new QHBoxLayout(btnRow);
    bl->setContentsMargins(0, 0, 0, 0);
    bl->setSpacing(0);
    bl->addStretch(1);
    QPushButton* okBtn = Theme::button(btnRow, QStringLiteral("确认"), QStringLiteral("primary"),
                                       110, 36, QStringLiteral("#06202A"), 0);
    bl->addWidget(okBtn);
    bl->addSpacing(10);
    QPushButton* cancelBtn = Theme::button(btnRow, QStringLiteral("取消"), QStringLiteral("secondary"),
                                           110, 36, QStringLiteral("#C9D4E4"), 0);
    bl->addWidget(cancelBtn);
    bl->addStretch(1);
    root->addWidget(btnRow);
    root->addSpacing(12);
    root->addStretch(1);

    connect(okBtn, &QPushButton::clicked, this, &DeptFilterDialog::onOk);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void DeptFilterDialog::setDeptList(const std::vector<std::wstring>& depts, const std::wstring& current)
{
    m_depts = depts;
    m_current = current;
    m_combo->clear();
    m_combo->addItem(QStringLiteral("全部部门"));
    int sel = 0;
    for (size_t i = 0; i < m_depts.size(); ++i) {
        m_combo->addItem(QString::fromStdWString(m_depts[i]));
        if (m_depts[i] == m_current) sel = (int)i + 1;
    }
    m_combo->setCurrentIndex(sel);
}

void DeptFilterDialog::SetTip(const QString& text, const QString& color)
{
    m_tip->setText(text);
    setLabelColor(m_tip, color);
}

void DeptFilterDialog::onOk()
{
    if (m_combo->currentIndex() < 0) {
        SetTip(QStringLiteral("请选择部门"), QStringLiteral("#FF4D4D"));
        return;
    }
    m_dept = m_combo->currentText().toStdWString();
    m_confirmed = true;
    accept();
}

void DeptFilterDialog::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && event->pos().y() < 40) {
        m_dragging = true;
        m_dragPos = event->globalPos() - frameGeometry().topLeft();
    }
    QDialog::mousePressEvent(event);
}

void DeptFilterDialog::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging) move(event->globalPos() - m_dragPos);
    QDialog::mouseMoveEvent(event);
}

void DeptFilterDialog::mouseReleaseEvent(QMouseEvent* event)
{
    m_dragging = false;
    QDialog::mouseReleaseEvent(event);
}
