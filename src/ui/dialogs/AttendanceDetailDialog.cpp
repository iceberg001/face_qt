#include "AttendanceDetailDialog.h"
#include "Theme.h"
#include "ChartWidget.h"
#include "Common.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QMouseEvent>
#include <QBrush>
#include <QColor>
#include <QPixmap>
#include <algorithm>

AttendanceDetailDialog::AttendanceDetailDialog(QWidget* parent)
    : QDialog(parent)
{
    setModal(true);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
    setFixedSize(560, 580);
    setWindowTitle(QStringLiteral("考勤明细 · 近一个月走势"));
    setStyleSheet(QStringLiteral("QDialog { background: #101828; }"));

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 自绘标题栏 40 =====
    QWidget* titleBar = new QWidget(this);
    titleBar->setObjectName(QStringLiteral("attTitleBar"));
    titleBar->setFixedHeight(40);
    titleBar->setStyleSheet(QStringLiteral("#attTitleBar { background: #101828; }"));
    QHBoxLayout* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(14, 0, 6, 0);
    tl->setSpacing(0);
    QLabel* icon = new QLabel(titleBar);
    icon->setFixedSize(16, 16);
    icon->setPixmap(QPixmap(Theme::img("icon_list.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    tl->addWidget(icon);
    tl->addSpacing(6);
    tl->addWidget(Theme::label(titleBar, QStringLiteral("考勤明细 · 近一个月走势"), 3, QStringLiteral("#E4EAF4")));
    tl->addStretch(1);
    QPushButton* closeBtn = new QPushButton(titleBar);
    closeBtn->setFixedSize(32, 24);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setStyleSheet(QStringLiteral(
        "QPushButton { border: 0px; border-image: url(\"%1\"); }"
        "QPushButton:hover { border-image: url(\"%2\"); }"
        "QPushButton:pressed { border-image: url(\"%2\"); }")
        .arg(Theme::img("winbtn_close.png"), Theme::img("winbtn_close_hover.png")));
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    tl->addWidget(closeBtn);
    root->addWidget(titleBar);

    root->addSpacing(8);

    // ===== 员工信息行 24 =====
    QWidget* infoRow = new QWidget(this);
    infoRow->setFixedHeight(24);
    QHBoxLayout* il = new QHBoxLayout(infoRow);
    il->setContentsMargins(16, 0, 16, 0);
    il->setSpacing(0);
    struct InfoDef { const char* key; QLabel** out; const char* color; };
    const InfoDef defs[] = {
        { "姓名", &m_nameLabel, "#E4EAF4" },
        { "工号", &m_noLabel,   "#E4EAF4" },
        { "部门", &m_deptLabel, "#E4EAF4" },
        { "人脸", &m_faceLabel, "#10B981" },
    };
    for (int i = 0; i < 4; ++i) {
        QLabel* key = Theme::label(infoRow, QString::fromUtf8(defs[i].key), 1, QStringLiteral("#A0AEC0"));
        key->setFixedWidth(46);
        il->addWidget(key);
        QLabel* value = Theme::label(infoRow, QStringLiteral("-"), 0,
                                     QString::fromLatin1(defs[i].color));
        il->addWidget(value);
        *defs[i].out = value;
        il->addSpacing(24);
    }
    il->addStretch(1);
    root->addWidget(infoRow);

    root->addSpacing(8);

    // ===== 走势图标题 + 汇总 20 =====
    QWidget* chartHead = new QWidget(this);
    chartHead->setFixedHeight(20);
    QHBoxLayout* ch = new QHBoxLayout(chartHead);
    ch->setContentsMargins(16, 0, 16, 0);
    ch->setSpacing(0);
    QLabel* chartIcon = new QLabel(chartHead);
    chartIcon->setFixedSize(16, 16);
    chartIcon->setPixmap(QPixmap(Theme::img("icon_chart.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ch->addWidget(chartIcon);
    ch->addSpacing(6);
    ch->addWidget(Theme::label(chartHead, QStringLiteral("近 30 天考勤走势"), 3, QStringLiteral("#2DDCF0")));
    ch->addStretch(1);
    m_summaryLabel = Theme::label(chartHead, QString(), 1, QStringLiteral("#6EEAF5"),
                                  Qt::AlignRight | Qt::AlignVCenter);
    ch->addWidget(m_summaryLabel);
    root->addWidget(chartHead);
    root->addSpacing(4);

    // ===== 近 30 天状态走势图 200 =====
    QWidget* chartWrap = new QWidget(this);
    chartWrap->setFixedHeight(200);
    QHBoxLayout* cw = new QHBoxLayout(chartWrap);
    cw->setContentsMargins(16, 0, 16, 0);
    cw->setSpacing(0);
    m_chart = new ChartWidget(chartWrap);
    m_chart->setType(ChartWidget::Status);
    cw->addWidget(m_chart);
    root->addWidget(chartWrap);

    root->addSpacing(8);

    // ===== 记录条数 18 =====
    QWidget* countRow = new QWidget(this);
    countRow->setFixedHeight(18);
    QHBoxLayout* cn = new QHBoxLayout(countRow);
    cn->setContentsMargins(16, 0, 16, 0);
    cn->setSpacing(0);
    m_countLabel = Theme::label(countRow, QStringLiteral("近 30 天记录共 0 条"), 1, QStringLiteral("#6B7A94"));
    cn->addWidget(m_countLabel);
    cn->addStretch(1);
    root->addWidget(countRow);
    root->addSpacing(4);

    // ===== 记录列表（填充剩余空间）=====
    QWidget* tableWrap = new QWidget(this);
    QHBoxLayout* tw = new QHBoxLayout(tableWrap);
    tw->setContentsMargins(16, 0, 16, 0);
    tw->setSpacing(0);
    m_table = new QTableWidget(0, 3, tableWrap);
    m_table->verticalHeader()->hide();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->horizontalHeader()->setFixedHeight(30);
    m_table->horizontalHeader()->setFont(Theme::font(3));
    m_table->verticalHeader()->setDefaultSectionSize(32);
    QStringList headers;
    headers << QStringLiteral("日期") << QStringLiteral("时间") << QStringLiteral("状态");
    m_table->setHorizontalHeaderLabels(headers);
    const int widths[] = { 150, 130, 100 };
    for (int i = 0; i < 3; ++i) m_table->setColumnWidth(i, widths[i]);
    m_table->horizontalHeader()->setStretchLastSection(true);
    Theme::applyList(m_table);
    m_table->horizontalHeader()->setStyleSheet(QStringLiteral(
        "QHeaderView { background: #0E2438; }"
        "QHeaderView::section { background: #0E2438; color: #00E5FF; border: 0px; }"));
    tw->addWidget(m_table);
    root->addWidget(tableWrap, 1);

    root->addSpacing(10);

    // ===== 底部关闭按钮 36 =====
    QWidget* btnRow = new QWidget(this);
    btnRow->setFixedHeight(36);
    QHBoxLayout* bl = new QHBoxLayout(btnRow);
    bl->setContentsMargins(0, 0, 0, 0);
    bl->setSpacing(0);
    bl->addStretch(1);
    QPushButton* okBtn = Theme::button(btnRow, QStringLiteral("关闭"), QStringLiteral("secondary"),
                                       110, 36, QStringLiteral("#C9D4E4"), 0);
    bl->addWidget(okBtn);
    bl->addStretch(1);
    root->addWidget(btnRow);
    root->addSpacing(12);

    connect(okBtn, &QPushButton::clicked, this, &QDialog::reject);
}

AttendanceDetailDialog::~AttendanceDetailDialog() {}

void AttendanceDetailDialog::setData(const Employee& emp, const std::vector<Attendance>& records)
{
    m_emp = emp;
    m_records = records;
    populate();
}

void AttendanceDetailDialog::populate()
{
    // 员工信息
    m_nameLabel->setText(m_emp.name.empty() ? QStringLiteral("-") : QString::fromStdWString(m_emp.name));
    m_noLabel->setText(m_emp.emp_no.empty() ? QStringLiteral("-") : QString::fromStdWString(m_emp.emp_no));
    m_deptLabel->setText(m_emp.dept.empty() ? QStringLiteral("-") : QString::fromStdWString(m_emp.dept));
    m_faceLabel->setText(m_emp.face_registered ? QStringLiteral("已录入") : QStringLiteral("未录入"));

    // 近 30 天：日期升序，按日期索引状态，记录倒序（同原 Dialogs.cpp）
    m_days.clear();
    m_statusByDate.clear();
    m_monthRecords.clear();
    for (int i = 29; i >= 0; --i) {
        m_days << QString::fromStdWString(Util::DateByOffset(i));
    }
    const QString dayStart = m_days.first();
    const QString dayEnd = m_days.last();
    for (const auto& r : m_records) {
        QString date = QString::fromStdWString(r.date);
        if (date < dayStart || date > dayEnd) continue;
        m_statusByDate.insert(date, QString::fromStdWString(r.status));
        m_monthRecords.push_back(r);
    }
    std::reverse(m_monthRecords.begin(), m_monthRecords.end());

    // 汇总：打卡天数 / 迟到早退次数 / 未打卡天数
    int present = 0, late = 0, absent = 0;
    for (const QString& day : m_days) {
        auto it = m_statusByDate.constFind(day);
        if (it == m_statusByDate.constEnd()) { absent++; continue; }
        present++;
        if (*it == QStringLiteral("迟到") || *it == QStringLiteral("早退")) late++;
    }
    m_summaryLabel->setText(QStringLiteral("打卡 %1 天 · 迟到/早退 %2 次 · 未打卡 %3 天")
                                .arg(present).arg(late).arg(absent));
    m_chart->setStatusData(m_days, m_statusByDate);
    m_countLabel->setText(QStringLiteral("近 30 天记录共 %1 条").arg((int)m_monthRecords.size()));

    // 记录表（状态着色：正常 / 迟到早退 / 其他）
    m_table->setRowCount(0);
    for (const auto& r : m_monthRecords) {
        int row = m_table->rowCount();
        m_table->insertRow(row);
        m_table->setRowHeight(row, 32);
        QString status = QString::fromStdWString(r.status);
        QString statusColor = status == QStringLiteral("正常") ? QStringLiteral("#10B981")
                            : (status == QStringLiteral("迟到") || status == QStringLiteral("早退"))
                                ? QStringLiteral("#FF9F43") : QStringLiteral("#FF4D4D");
        const QString vals[] = {
            QString::fromStdWString(r.date),
            QString::fromStdWString(r.time),
            status,
        };
        for (int c = 0; c < 3; ++c) {
            QTableWidgetItem* item = new QTableWidgetItem(vals[c]);
            item->setTextAlignment(Qt::AlignCenter);
            item->setFont(Theme::font(0));
            item->setForeground(QBrush(QColor(c == 2 ? statusColor : QStringLiteral("#E5E7EB"))));
            m_table->setItem(row, c, item);
        }
    }
}

void AttendanceDetailDialog::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && event->pos().y() < 40) {
        m_dragging = true;
        m_dragPos = event->globalPos() - frameGeometry().topLeft();
    }
    QDialog::mousePressEvent(event);
}

void AttendanceDetailDialog::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging) move(event->globalPos() - m_dragPos);
    QDialog::mouseMoveEvent(event);
}

void AttendanceDetailDialog::mouseReleaseEvent(QMouseEvent* event)
{
    m_dragging = false;
    QDialog::mouseReleaseEvent(event);
}
