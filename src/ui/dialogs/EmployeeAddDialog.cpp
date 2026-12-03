#include "EmployeeAddDialog.h"
#include "Theme.h"
#include "Common.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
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

EmployeeAddDialog::EmployeeAddDialog(QWidget* parent)
    : QDialog(parent)
{
    setModal(true);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
    setFixedSize(380, 340);
    setWindowTitle(QStringLiteral("添加员工"));
    setStyleSheet(QStringLiteral("QDialog { background: #101828; }"));

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题栏 40 =====
    QWidget* titleBar = new QWidget(this);
    titleBar->setFixedHeight(40);
    titleBar->setObjectName(QStringLiteral("empAddTitle"));
    titleBar->setStyleSheet(QStringLiteral("#empAddTitle { background: #101828; }"));
    QHBoxLayout* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(14, 0, 6, 0);
    tl->setSpacing(0);
    QLabel* icon = new QLabel(titleBar);
    icon->setFixedSize(16, 16);
    icon->setPixmap(QPixmap(Theme::img("icon_plus.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    tl->addWidget(icon);
    tl->addSpacing(6);
    m_titleLabel = Theme::label(titleBar, QStringLiteral("添加员工"), 3, QStringLiteral("#E4EAF4"));
    tl->addWidget(m_titleLabel);
    tl->addStretch(1);
    QPushButton* closeBtn = closeButton(titleBar);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    tl->addWidget(closeBtn);
    root->addWidget(titleBar);

    root->addSpacing(10);

    // ===== 表单：5 行 36 + 间隔 4 =====
    struct FieldDef { const char* label; QLineEdit** out; };
    const FieldDef fields[] = {
        { "工号", &m_empNo },
        { "姓名", &m_name },
        { "部门", &m_dept },
        { "岗位", &m_position },
        { "手机号", &m_phone },
    };
    for (int i = 0; i < 5; ++i) {
        QWidget* row = new QWidget(this);
        row->setFixedHeight(36);
        QHBoxLayout* rl = new QHBoxLayout(row);
        rl->setContentsMargins(16, 0, 16, 0);
        rl->setSpacing(0);
        QLabel* name = Theme::label(row, QString::fromUtf8(fields[i].label), 1,
                                    QStringLiteral("#A0AEC0"));
        name->setFixedWidth(56);
        rl->addWidget(name);
        QLineEdit* edit = new QLineEdit(row);
        edit->setFixedHeight(36);
        Theme::applyEdit(edit);
        rl->addWidget(edit, 1);
        *fields[i].out = edit;
        root->addWidget(row);
        if (i < 4) root->addSpacing(4);
    }

    root->addSpacing(8);
    m_tip = Theme::label(this, QString(), 1, QStringLiteral("#24BE78"), Qt::AlignCenter);
    m_tip->setFixedHeight(18);
    root->addWidget(m_tip);
    root->addSpacing(6);

    // ===== 底部按钮 46 =====
    QWidget* btnRow = new QWidget(this);
    btnRow->setFixedHeight(46);
    QHBoxLayout* bl = new QHBoxLayout(btnRow);
    bl->setContentsMargins(0, 0, 0, 0);
    bl->setSpacing(0);
    bl->addStretch(1);
    QPushButton* okBtn = Theme::button(btnRow, QStringLiteral("确认添加"), QStringLiteral("primary"),
                                       155, 46, QStringLiteral("#06202A"), 0);
    bl->addWidget(okBtn);
    bl->addSpacing(10);
    QPushButton* cancelBtn = Theme::button(btnRow, QStringLiteral("取消"), QStringLiteral("secondary"),
                                           148, 46, QStringLiteral("#C9D4E4"), 0);
    bl->addWidget(cancelBtn);
    bl->addStretch(1);
    root->addWidget(btnRow);
    root->addSpacing(12);
    root->addStretch(1);

    connect(okBtn, &QPushButton::clicked, this, &EmployeeAddDialog::onOk);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void EmployeeAddDialog::setEmployee(const Employee& emp)
{
    m_emp = emp;
    m_editMode = true;
    m_empNo->setText(QString::fromStdWString(emp.emp_no));
    m_name->setText(QString::fromStdWString(emp.name));
    m_dept->setText(QString::fromStdWString(emp.dept));
    m_position->setText(QString::fromStdWString(emp.position));
    m_phone->setText(QString::fromStdWString(emp.phone));
    m_empNo->setReadOnly(true);   // 工号是主键，编辑时只读
    m_titleLabel->setText(QStringLiteral("编辑员工"));
    setWindowTitle(QStringLiteral("编辑员工"));
}

void EmployeeAddDialog::SetTip(const QString& text, const QString& color)
{
    m_tip->setText(text);
    setLabelColor(m_tip, color);
}

void EmployeeAddDialog::onOk()
{
    const QString empNo = m_empNo->text().trimmed();
    const QString name = m_name->text().trimmed();
    if (empNo.isEmpty()) { SetTip(QStringLiteral("请输入工号"), QStringLiteral("#FF4D4D")); return; }
    if (name.isEmpty())  { SetTip(QStringLiteral("请输入姓名"), QStringLiteral("#FF4D4D")); return; }

    if (!m_editMode) {
        m_emp = Employee();
        m_emp.emp_no = empNo.toStdWString();
        m_emp.create_time = Util::NowString();
    }
    m_emp.name = name.toStdWString();
    m_emp.dept = m_dept->text().trimmed().toStdWString();
    m_emp.position = m_position->text().trimmed().toStdWString();
    m_emp.phone = m_phone->text().trimmed().toStdWString();
    m_confirmed = true;
    accept();
}

void EmployeeAddDialog::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && event->pos().y() < 40) {
        m_dragging = true;
        m_dragPos = event->globalPos() - frameGeometry().topLeft();
    }
    QDialog::mousePressEvent(event);
}

void EmployeeAddDialog::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging) move(event->globalPos() - m_dragPos);
    QDialog::mouseMoveEvent(event);
}

void EmployeeAddDialog::mouseReleaseEvent(QMouseEvent* event)
{
    m_dragging = false;
    QDialog::mouseReleaseEvent(event);
}
