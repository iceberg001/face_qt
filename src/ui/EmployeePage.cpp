#include "EmployeePage.h"
#include "dialogs/EmployeeAddDialog.h"
#include "Theme.h"
#include "Common.h"
#include "Database.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QStringList>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QPixmap>
#include <QPalette>
#include <QBrush>
#include <QColor>

namespace {

// NODE_* 在 UNICODE 下是 wchar_t*，非 UNICODE 下是 char*，两种都兼容
QString toQString(const wchar_t* s) { return s ? QString::fromWCharArray(s) : QString(); }
QString toQString(const char* s) { return s ? QString::fromLatin1(s) : QString(); }

// 用 objectName 限定样式作用域，避免 Theme::panel 的 QWidget 选择器影响子控件
void panelBg(QWidget* widget, const char* objectName, const char* imageFile)
{
    widget->setObjectName(QString::fromLatin1(objectName));
    widget->setStyleSheet(QStringLiteral("#%1 { border-image: url(\"%2\") 0 0 0 0 stretch stretch; }")
                              .arg(QString::fromLatin1(objectName), Theme::img(imageFile)));
}

void setLabelColor(QLabel* label, const QString& color)
{
    QPalette p = label->palette();
    p.setColor(QPalette::WindowText, QColor(color));
    label->setPalette(p);
}

QTableWidgetItem* makeCell(const QString& text, const QString& color)
{
    QTableWidgetItem* item = new QTableWidgetItem(text);
    item->setTextAlignment(Qt::AlignCenter);
    item->setFont(Theme::font(0));
    item->setForeground(QBrush(QColor(color)));
    return item;
}

} // namespace

EmployeePage::EmployeePage(QWidget* parent)
    : NodeBase(parent)
{
    setNodeName(toQString(NODE_EMPLOYEE));

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题行 40：标题居中偏左 + 右侧员工计数 =====
    QWidget* titleBar = new QWidget(this);
    titleBar->setFixedHeight(40);
    QHBoxLayout* titleL = new QHBoxLayout(titleBar);
    titleL->setContentsMargins(0, 0, 0, 0);
    titleL->setSpacing(0);
    titleL->addStretch(1);
    QWidget* titleBox = new QWidget(titleBar);
    titleBox->setFixedWidth(120);
    QHBoxLayout* tb = new QHBoxLayout(titleBox);
    tb->setContentsMargins(0, 0, 0, 0);
    tb->addWidget(Theme::label(titleBox, QStringLiteral("人员管理"), 4, QStringLiteral("#E4EAF4")));
    titleL->addWidget(titleBox);
    titleL->addStretch(1);
    m_countPrefix = Theme::label(titleBar, QStringLiteral("共 "), 1, QStringLiteral("#6B7A94"));
    titleL->addWidget(m_countPrefix);
    m_count = Theme::label(titleBar, QStringLiteral("0"), 1, QStringLiteral("#2DDCF0"));
    titleL->addWidget(m_count);
    m_countSuffix = Theme::label(titleBar, QStringLiteral(" 名员工"), 1, QStringLiteral("#6B7A94"));
    titleL->addWidget(m_countSuffix);
    titleL->addSpacing(14);
    root->addWidget(titleBar);

    // ===== 内容区（原 XML inset 10 + Control 14）=====
    QWidget* content = new QWidget(this);
    QHBoxLayout* contentL = new QHBoxLayout(content);
    contentL->setContentsMargins(24, 10, 24, 18);
    contentL->setSpacing(0);

    QWidget* panel = new QWidget(content);
    panelBg(panel, "empPanel", "panel_panel.png");
    QVBoxLayout* pl = new QVBoxLayout(panel);
    pl->setContentsMargins(0, 0, 0, 0);
    pl->setSpacing(0);

    pl->addSpacing(10);

    // 列表标题 20 + tip
    QWidget* head = new QWidget(panel);
    head->setFixedHeight(20);
    QHBoxLayout* hl = new QHBoxLayout(head);
    hl->setContentsMargins(14, 0, 0, 0);
    hl->setSpacing(0);
    QLabel* icon = new QLabel(head);
    icon->setFixedSize(16, 16);
    icon->setPixmap(QPixmap(Theme::img("icon_list.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    hl->addWidget(icon);
    hl->addSpacing(6);
    hl->addWidget(Theme::label(head, QStringLiteral("员工列表"), 3, QStringLiteral("#E4EAF4")));
    m_tip = Theme::label(head, QString(), 1, QStringLiteral("#24BE78"));
    hl->addSpacing(10);
    hl->addWidget(m_tip);
    hl->addStretch(1);
    pl->addWidget(head);

    pl->addSpacing(8);

    // 搜索行 46
    QWidget* searchRow = new QWidget(panel);
    searchRow->setFixedHeight(46);
    QHBoxLayout* sl = new QHBoxLayout(searchRow);
    sl->setContentsMargins(14, 0, 14, 0);
    sl->setSpacing(0);
    m_searchEdit = new QLineEdit(searchRow);
    m_searchEdit->setFixedHeight(36);
    Theme::applyEdit(m_searchEdit);
    m_searchEdit->setPlaceholderText(QStringLiteral("姓名 / 工号 / 部门"));
    sl->addWidget(m_searchEdit, 1);
    sl->addSpacing(6);
    QPushButton* searchBtn = Theme::button(searchRow, QStringLiteral("搜索"), QStringLiteral("secondary"),
                                           94, 46, QStringLiteral("#C9D4E4"), 0);
    sl->addWidget(searchBtn);
    sl->addStretch(1);
    QPushButton* addBtn = Theme::button(searchRow, QStringLiteral("添加员工"), QStringLiteral("primary"),
                                        155, 46, QStringLiteral("#06202A"), 0);
    sl->addWidget(addBtn);
    pl->addWidget(searchRow);

    pl->addSpacing(8);

    // 员工表
    m_table = new QTableWidget(0, 7, panel);
    m_table->verticalHeader()->hide();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->horizontalHeader()->setFixedHeight(34);
    m_table->horizontalHeader()->setFont(Theme::font(3));
    m_table->verticalHeader()->setDefaultSectionSize(38);
    QStringList headers;
    headers << QStringLiteral("工号") << QStringLiteral("姓名") << QStringLiteral("部门")
            << QStringLiteral("岗位") << QStringLiteral("手机号") << QStringLiteral("人脸状态")
            << QStringLiteral("操作");
    m_table->setHorizontalHeaderLabels(headers);
    const int widths[] = { 90, 70, 80, 90, 100, 60, 80 };
    for (int i = 0; i < 7; ++i) m_table->setColumnWidth(i, widths[i]);
    m_table->horizontalHeader()->setStyleSheet(QStringLiteral(
        "QHeaderView { background: #0E2438; }"
        "QHeaderView::section { background: #0E2438; color: #00E5FF; border: 0px; }"));
    Theme::applyList(m_table);
    pl->addWidget(m_table, 1);

    pl->addSpacing(10);

    contentL->addWidget(panel);
    root->addWidget(content, 1);
    root->addSpacing(8);

    connect(searchBtn, &QPushButton::clicked, this, &EmployeePage::onSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &EmployeePage::onSearch);
    connect(addBtn, &QPushButton::clicked, this, &EmployeePage::onAdd);
}

EmployeePage::~EmployeePage() {}

void EmployeePage::onActivate()
{
    Refresh();
}

void EmployeePage::SetTip(const QString& text, const QString& color)
{
    m_tip->setText(text);
    setLabelColor(m_tip, color);
}

void EmployeePage::UpdateCount(int total, int filtered)
{
    if (m_searchKeyword.isEmpty()) {
        m_countPrefix->setText(QStringLiteral("共 "));
        m_count->setText(QString::number(total));
        m_countSuffix->setText(QStringLiteral(" 名员工"));
    } else {
        m_countPrefix->setText(QStringLiteral("搜索结果: "));
        m_count->setText(QString::number(filtered));
        m_countSuffix->setText(QStringLiteral(" 名员工（共 %1 名）").arg(total));
    }
}

void EmployeePage::Refresh()
{
    std::vector<Employee> emps = Database::Instance().GetAllEmployees();
    m_filteredEmps.clear();

    for (const Employee& e : emps) {
        if (!m_searchKeyword.isEmpty()) {
            const QString kw = m_searchKeyword;
            if (!QString::fromStdWString(e.name).contains(kw) &&
                !QString::fromStdWString(e.emp_no).contains(kw) &&
                !QString::fromStdWString(e.dept).contains(kw)) {
                continue;
            }
        }
        m_filteredEmps.push_back(e);
    }

    m_table->setRowCount(0);
    int row = 0;
    for (const Employee& e : m_filteredEmps) {
        m_table->insertRow(row);
        m_table->setRowHeight(row, 38);
        const QString vals[] = {
            QString::fromStdWString(e.emp_no),
            QString::fromStdWString(e.name),
            QString::fromStdWString(e.dept),
            QString::fromStdWString(e.position),
            QString::fromStdWString(e.phone),
            e.face_registered ? QStringLiteral("已录入") : QStringLiteral("未录入"),
        };
        for (int c = 0; c < 6; ++c) {
            QString color = (c == 5) ? (e.face_registered ? QStringLiteral("#10B981")
                                                          : QStringLiteral("#FF9F43"))
                                     : QStringLiteral("#E5E7EB");
            m_table->setItem(row, c, makeCell(vals[c], color));
        }

        // 操作列：编辑（青）/ 删除（红）
        QWidget* ops = new QWidget(m_table);
        QHBoxLayout* ol = new QHBoxLayout(ops);
        ol->setContentsMargins(0, 0, 0, 0);
        ol->setSpacing(0);
        const struct { const char* text; const char* color; } defs[] = {
            { "编辑", "#00E5FF" }, { "删除", "#FF4D4D" },
        };
        for (int i = 0; i < 2; ++i) {
            QPushButton* b = new QPushButton(QString::fromUtf8(defs[i].text), ops);
            b->setFixedWidth(i == 0 ? 40 : 40);
            b->setFont(Theme::font(0));
            b->setFlat(true);
            b->setCursor(Qt::PointingHandCursor);
            b->setStyleSheet(QStringLiteral("QPushButton { border: 0px; background: transparent; color: %1; }")
                                 .arg(QString::fromLatin1(defs[i].color)));
            ol->addWidget(b);
            if (i == 0) connect(b, &QPushButton::clicked, this, [this, row]() { onEditRow(row); });
            else        connect(b, &QPushButton::clicked, this, [this, row]() { onDeleteRow(row); });
        }
        m_table->setCellWidget(row, 6, ops);
        ++row;
    }

    UpdateCount((int)emps.size(), (int)m_filteredEmps.size());
}

void EmployeePage::onSearch()
{
    m_searchKeyword = m_searchEdit->text().trimmed();
    Refresh();
}

void EmployeePage::onAdd()
{
    EmployeeAddDialog dlg(this);
    dlg.exec();
    if (!dlg.isConfirmed()) return;

    Employee e = dlg.employee();
    if (Database::Instance().InsertEmployee(e)) {
        SetTip(QStringLiteral("添加成功：") + QString::fromStdWString(e.name), QStringLiteral("#10B981"));
        Refresh();
    } else {
        SetTip(QStringLiteral("添加失败，工号可能重复"), QStringLiteral("#FF4D4D"));
    }
}

void EmployeePage::onEditRow(int row)
{
    if (row < 0 || row >= (int)m_filteredEmps.size()) return;
    Employee e = m_filteredEmps[row];

    EmployeeAddDialog dlg(this);
    dlg.setEmployee(e);
    dlg.exec();
    if (!dlg.isConfirmed()) return;

    if (Database::Instance().UpdateEmployee(dlg.employee())) {
        SetTip(QStringLiteral("已保存：") + QString::fromStdWString(dlg.employee().name),
               QStringLiteral("#10B981"));
        Refresh();
    } else {
        SetTip(QStringLiteral("保存失败"), QStringLiteral("#FF4D4D"));
    }
}

void EmployeePage::onDeleteRow(int row)
{
    if (row < 0 || row >= (int)m_filteredEmps.size()) return;
    const Employee& e = m_filteredEmps[row];
    if (Database::Instance().DeleteEmployee(e.emp_no)) {
        SetTip(QStringLiteral("已删除：") + QString::fromStdWString(e.name), QStringLiteral("#10B981"));
        Refresh();
    } else {
        SetTip(QStringLiteral("删除失败"), QStringLiteral("#FF4D4D"));
    }
}
