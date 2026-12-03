#include "ReportPage.h"
#include "Theme.h"
#include "ChartWidget.h"
#include "AttendanceDetailDialog.h"
#include "Common.h"
#include "Database.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QBrush>
#include <QColor>
#include <QPixmap>
#include <algorithm>

namespace {

// NODE_* 在 UNICODE 下是 wchar_t*，非 UNICODE 下是 char*，两种都兼容
QString toQString(const wchar_t* s) { return s ? QString::fromWCharArray(s) : QString(); }
QString toQString(const char* s) { return s ? QString::fromLatin1(s) : QString(); }

// 用 objectName 限定样式作用域，避免 Theme::panel 的 "QWidget" 选择器影响子控件
void panelBg(QWidget* widget, const char* objectName, const char* imageFile)
{
    widget->setObjectName(QString::fromLatin1(objectName));
    widget->setStyleSheet(QStringLiteral("#%1 { border-image: url(\"%2\") 0 0 0 0 stretch stretch; }")
                              .arg(QString::fromLatin1(objectName), Theme::img(imageFile)));
}

QTableWidgetItem* makeCell(const QString& text, const QString& color)
{
    QTableWidgetItem* item = new QTableWidgetItem(text);
    item->setTextAlignment(Qt::AlignCenter);
    item->setFont(Theme::font(0));
    item->setForeground(QBrush(QColor(color)));
    return item;
}

bool isStatus(const std::wstring& status, const char* utf8)
{
    return QString::fromStdWString(status) == QString::fromUtf8(utf8);
}

// 单员工当日统计：出勤/迟到/早退（同原 NodeReport.cpp 的 CalcEmpStat）
void calcEmpStat(const Employee& e, const std::vector<Attendance>& recs,
                 int& present, int& late, int& early)
{
    present = 0; late = 0; early = 0;
    for (const auto& r : recs) {
        if (r.emp_no != e.emp_no) continue;
        present++;
        if (isStatus(r.status, "迟到")) late++;
        if (isStatus(r.status, "早退")) early++;
    }
}

QString percent(double value)
{
    return QStringLiteral("%1%").arg(value, 0, 'f', 1);
}

} // namespace

ReportPage::ReportPage(QWidget* parent)
    : NodeBase(parent)
{
    setNodeName(toQString(NODE_REPORT));
    m_filterDate = QString::fromStdWString(Util::TodayString());
    m_filterDept = QStringLiteral("全部部门");

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题 46 =====
    QWidget* titleBar = new QWidget(this);
    titleBar->setFixedHeight(46);
    QHBoxLayout* titleL = new QHBoxLayout(titleBar);
    titleL->setContentsMargins(0, 0, 0, 0);
    titleL->addStretch(1);
    QLabel* title = Theme::label(titleBar, QStringLiteral("统计报表"), 4, QStringLiteral("#E4EAF4"));
    title->setFixedHeight(28);
    titleL->addWidget(title);
    titleL->addStretch(1);
    root->addWidget(titleBar);

    QWidget* content = new QWidget(this);
    QVBoxLayout* cl = new QVBoxLayout(content);
    cl->setContentsMargins(10, 10, 10, 10);
    cl->setSpacing(0);
    root->addWidget(content, 1);

    // ===== 筛选行 46 =====
    QWidget* filterRow = new QWidget(content);
    filterRow->setFixedHeight(46);
    panelBg(filterRow, "reportFilterRow", "panel_chart.png");
    QHBoxLayout* fl = new QHBoxLayout(filterRow);
    fl->setContentsMargins(14, 6, 14, 6);
    fl->setSpacing(10);
    m_dateFilterBtn = Theme::button(filterRow, m_filterDate, QStringLiteral("secondary"),
                                    140, 26, QStringLiteral("#C9D4E4"), 0);
    m_deptFilterBtn = Theme::button(filterRow, m_filterDept, QStringLiteral("secondary"),
                                    140, 26, QStringLiteral("#C9D4E4"), 0);
    QPushButton* excelBtn = Theme::button(filterRow, QStringLiteral("导出 Excel"), QStringLiteral("secondary"),
                                          140, 26, QStringLiteral("#C9D4E4"), 0);
    QPushButton* reportBtn = Theme::button(filterRow, QStringLiteral("导出报表"), QStringLiteral("secondary"),
                                           140, 26, QStringLiteral("#C9D4E4"), 0);
    fl->addWidget(m_dateFilterBtn);
    fl->addWidget(m_deptFilterBtn);
    fl->addWidget(excelBtn);
    fl->addWidget(reportBtn);
    fl->addStretch(1);
    cl->addWidget(filterRow);

    cl->addSpacing(6);

    // ===== 4 个统计卡 56 =====
    QWidget* cards = new QWidget(content);
    cards->setFixedHeight(56);
    panelBg(cards, "reportCards", "panel_chart.png");
    QHBoxLayout* cardsL = new QHBoxLayout(cards);
    cardsL->setContentsMargins(14, 0, 14, 0);
    cardsL->setSpacing(10);

    struct CardDef { const char* icon; const char* name; const char* color; QLabel** out; };
    const CardDef defs[] = {
        { "icon_stat_users.png",     "应出勤人数", "#E4EAF4", &m_totalLabel },
        { "icon_check_circle.png",   "实出勤人数", "#24BE78", &m_presentLabel },
        { "icon_stat_chart.png",     "出勤率",     "#2DDCF0", &m_rateLabel },
        { "icon_stat_warning.png",   "异常人次",   "#FA9C3C", &m_abnormalLabel },
    };
    for (int i = 0; i < 4; ++i) {
        QWidget* card = new QWidget(cards);
        panelBg(card, i == 0 ? "rpCard0" : i == 1 ? "rpCard1" : i == 2 ? "rpCard2" : "rpCard3",
                "panel_card.png");
        QHBoxLayout* hl = new QHBoxLayout(card);
        hl->setContentsMargins(16, 0, 10, 0);
        hl->setSpacing(6);
        QLabel* icon = new QLabel(card);
        icon->setFixedSize(16, 16);
        icon->setPixmap(QPixmap(Theme::img(defs[i].icon)).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        hl->addWidget(icon);
        QLabel* name = Theme::label(card, QString::fromUtf8(defs[i].name), 1, QStringLiteral("#A0AEC0"));
        hl->addWidget(name);
        hl->addStretch(1);
        QLabel* value = Theme::label(card, QStringLiteral("0"), 3,
                                     QString::fromLatin1(defs[i].color),
                                     Qt::AlignRight | Qt::AlignVCenter);
        value->setFixedWidth(50);
        hl->addWidget(value);
        *defs[i].out = value;
        cardsL->addWidget(card, 1);
    }
    cl->addWidget(cards);

    cl->addSpacing(6);
    cl->addSpacing(6); // 原 XML 图表区前有两个 Control height=6

    // ===== 两个图表 130 =====
    QWidget* charts = new QWidget(content);
    charts->setFixedHeight(130);
    panelBg(charts, "reportCharts", "panel_chart.png");
    QHBoxLayout* chL = new QHBoxLayout(charts);
    chL->setContentsMargins(14, 0, 14, 0);
    chL->setSpacing(10);
    struct ChartDef { const char* title; ChartWidget::Type type; ChartWidget** out; };
    const ChartDef chartDefs[] = {
        { "近 7 日出勤趋势", ChartWidget::Line, &m_trendChart },
        { "各部门出勤对比", ChartWidget::Bar,  &m_deptChart },
    };
    for (int i = 0; i < 2; ++i) {
        QWidget* box = new QWidget(charts);
        QVBoxLayout* bl = new QVBoxLayout(box);
        bl->setContentsMargins(0, 6, 0, 0);
        bl->setSpacing(0);
        QWidget* head = new QWidget(box);
        head->setFixedHeight(16);
        QHBoxLayout* hl = new QHBoxLayout(head);
        hl->setContentsMargins(10, 0, 0, 0);
        hl->setSpacing(0);
        hl->addWidget(Theme::label(head, QString::fromUtf8(chartDefs[i].title), 1, QStringLiteral("#E4EAF4")));
        hl->addStretch(1);
        bl->addWidget(head);
        ChartWidget* chart = new ChartWidget(box);
        chart->setType(chartDefs[i].type);
        chart->setFixedHeight(104);
        bl->addWidget(chart);
        *chartDefs[i].out = chart;
        chL->addWidget(box, 1);
    }
    cl->addWidget(charts);

    cl->addSpacing(6);

    // ===== 考勤明细表（填充剩余空间）=====
    QWidget* tablePanel = new QWidget(content);
    panelBg(tablePanel, "reportTablePanel", "panel_table.png");
    QVBoxLayout* tp = new QVBoxLayout(tablePanel);
    tp->setContentsMargins(12, 6, 12, 6);
    tp->setSpacing(0);

    QWidget* tableHead = new QWidget(tablePanel);
    tableHead->setFixedHeight(18);
    QHBoxLayout* th = new QHBoxLayout(tableHead);
    th->setContentsMargins(0, 0, 0, 0);
    th->addWidget(Theme::label(tableHead, QStringLiteral("考勤明细"), 3, QStringLiteral("#E4EAF4")));
    th->addStretch(1);
    tp->addWidget(tableHead);

    m_table = new QTableWidget(0, 10, tablePanel);
    m_table->verticalHeader()->hide();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(false);
    m_table->horizontalHeader()->setFixedHeight(34);
    m_table->horizontalHeader()->setFont(Theme::font(3));
    m_table->verticalHeader()->setDefaultSectionSize(34);
    QStringList headers;
    headers << QStringLiteral("工号") << QStringLiteral("姓名") << QStringLiteral("部门")
            << QStringLiteral("应出勤") << QStringLiteral("实出勤") << QStringLiteral("迟到")
            << QStringLiteral("早退") << QStringLiteral("缺勤") << QStringLiteral("出勤率")
            << QStringLiteral("操作");
    m_table->setHorizontalHeaderLabels(headers);
    const int widths[] = { 80, 70, 70, 45, 45, 45, 45, 45, 45, 70 };
    for (int i = 0; i < 10; ++i) m_table->setColumnWidth(i, widths[i]);
    m_table->horizontalHeader()->setStretchLastSection(true);
    Theme::applyList(m_table);
    m_table->horizontalHeader()->setStyleSheet(QStringLiteral(
        "QHeaderView { background: #0E2438; }"
        "QHeaderView::section { background: #0E2438; color: #00E5FF; border: 0px; }"));
    tp->addWidget(m_table, 1);

    QWidget* pageRow = new QWidget(tablePanel);
    pageRow->setFixedHeight(30);
    QHBoxLayout* pr = new QHBoxLayout(pageRow);
    pr->setContentsMargins(0, 0, 0, 0);
    pr->setSpacing(10);
    m_pageInfo = Theme::label(pageRow, QStringLiteral("第 1 / 1 页 共 0 条"), 1, QStringLiteral("#6B7A94"));
    pr->addWidget(m_pageInfo);
    pr->addStretch(1);
    m_prevBtn = Theme::button(pageRow, QStringLiteral("上一页"), QStringLiteral("secondary"),
                              60, 25, QStringLiteral("#C9D4E4"), 0);
    m_nextBtn = Theme::button(pageRow, QStringLiteral("下一页"), QStringLiteral("secondary"),
                              60, 25, QStringLiteral("#C9D4E4"), 0);
    pr->addWidget(m_prevBtn);
    pr->addWidget(m_nextBtn);
    tp->addWidget(pageRow);
    cl->addWidget(tablePanel, 1);

    connect(m_dateFilterBtn, &QPushButton::clicked, this, &ReportPage::onDateFilterClicked);
    connect(m_deptFilterBtn, &QPushButton::clicked, this, &ReportPage::onDeptFilterClicked);
    connect(excelBtn, &QPushButton::clicked, this, &ReportPage::onExportExcel);
    connect(reportBtn, &QPushButton::clicked, this, &ReportPage::onExportReport);
    connect(m_prevBtn, &QPushButton::clicked, this, &ReportPage::onPrevPage);
    connect(m_nextBtn, &QPushButton::clicked, this, &ReportPage::onNextPage);
}

ReportPage::~ReportPage() {}

void ReportPage::onActivate()
{
    setActive(true);
    Refresh();
}

void ReportPage::setFilterDate(const QString& date)
{
    m_filterDate = date;
    m_pageNo = 1;
    Refresh();
}

void ReportPage::setFilterDept(const QString& dept)
{
    m_filterDept = dept;
    m_pageNo = 1;
    Refresh();
}

void ReportPage::onDateFilterClicked()
{
    if (receivers(SIGNAL(requestDateFilter())) > 0) {
        emit requestDateFilter();
        return;
    }
    // 暂无外部筛选窗口时，临时用 QInputDialog 保证可用
    bool ok = false;
    QString date = QInputDialog::getText(this, QStringLiteral("日期筛选"),
                                         QStringLiteral("日期（yyyy-MM-dd，留空恢复今天）"),
                                         QLineEdit::Normal, m_filterDate, &ok);
    if (ok) setFilterDate(date);
}

void ReportPage::onDeptFilterClicked()
{
    if (receivers(SIGNAL(requestDeptFilter())) > 0) {
        emit requestDeptFilter();
        return;
    }
    // 暂无外部筛选窗口时，临时用 QInputDialog 保证可用
    QStringList depts;
    depts << QStringLiteral("全部部门");
    for (const auto& d : Database::Instance().GetDeptStats(Util::TodayString())) {
        QString name = QString::fromStdWString(d.dept);
        if (!depts.contains(name)) depts << name;
    }
    bool ok = false;
    QString dept = QInputDialog::getItem(this, QStringLiteral("部门筛选"),
                                         QStringLiteral("选择部门"), depts,
                                         std::max(0, depts.indexOf(m_filterDept)), false, &ok);
    if (ok) setFilterDept(dept);
}

void ReportPage::Refresh()
{
    // 筛选条件显示在按钮上
    m_dateFilterBtn->setText(m_filterDate.isEmpty() ? QStringLiteral("日期筛选") : m_filterDate);
    m_deptFilterBtn->setText(m_filterDept.isEmpty() ? QStringLiteral("全部部门") : m_filterDept);

    Database& db = Database::Instance();
    const std::wstring dateW = m_filterDate.isEmpty() ? Util::TodayString() : m_filterDate.toStdWString();

    // 4 个统计卡
    int total = db.GetEmployeeCount();
    int present = db.GetCheckedCountToday(dateW);
    double rate = total > 0 ? (double)present / total * 100.0 : 0.0;
    int abnormal = db.GetLateCountToday(dateW);
    m_totalLabel->setText(QString::number(total));
    m_presentLabel->setText(QString::number(present));
    m_rateLabel->setText(percent(rate));
    m_abnormalLabel->setText(QString::number(abnormal));

    // 部门对比柱状图（GetDeptStats）
    QVector<double> a, b;
    QStringList labels;
    for (const auto& d : db.GetDeptStats(dateW)) {
        a << d.total;
        b << d.present;
        labels << QString::fromStdWString(d.dept);
    }
    m_deptChart->setData(a, b, labels);

    // 近 7 日趋势折线图（今天往前推，逐日统计记录数与迟到数）
    QVector<double> tA, tB;
    QStringList dayLabels;
    auto records = db.GetAllAttendance();
    for (int i = 6; i >= 0; --i) {
        std::wstring dw = Util::DateByOffset(i);
        QString dq = QString::fromStdWString(dw);
        dayLabels << dq.mid(5, 2) + QLatin1String("/") + dq.mid(8, 2);
        int cnt = 0, late = 0;
        for (const auto& r : records) {
            if (r.date == dw) { cnt++; if (isStatus(r.status, "迟到")) late++; }
        }
        tA << cnt;
        tB << late;
    }
    m_trendChart->setData(tA, tB, dayLabels);

    // 明细表（按部门筛选 + 分页）
    m_filteredEmps.clear();
    auto emps = db.GetAllEmployees();
    for (const auto& e : emps) {
        if (m_filterDept.isEmpty() || m_filterDept == QStringLiteral("全部部门") ||
            QString::fromStdWString(e.dept) == m_filterDept) {
            m_filteredEmps.push_back(e);
        }
    }
    m_totalRows = (int)m_filteredEmps.size();
    UpdatePageInfo();

    int startIdx = (m_pageNo - 1) * m_pageSize;
    int endIdx = std::min(startIdx + m_pageSize, m_totalRows);
    m_table->setRowCount(0);
    auto attRecords = db.GetAttendanceByDate(dateW);
    for (int idx = startIdx; idx < endIdx; ++idx) {
        const Employee& e = m_filteredEmps[idx];
        int presentDays = 0, lateDays = 0, earlyDays = 0;
        calcEmpStat(e, attRecords, presentDays, lateDays, earlyDays);
        const int shouldDays = 22;
        int absentDays = std::max(0, shouldDays - presentDays);
        double empRate = shouldDays > 0 ? (double)presentDays / shouldDays * 100.0 : 0.0;

        int row = m_table->rowCount();
        m_table->insertRow(row);
        m_table->setRowHeight(row, 34);
        const QString vals[] = {
            QString::fromStdWString(e.emp_no),
            QString::fromStdWString(e.name),
            QString::fromStdWString(e.dept),
            QStringLiteral("22"),
            QString::number(presentDays),
            QString::number(lateDays),
            QString::number(earlyDays),
            QString::number(absentDays),
            percent(empRate),
        };
        for (int c = 0; c < 9; ++c) {
            m_table->setItem(row, c, makeCell(vals[c],
                (c == 8 && empRate < 90) ? QStringLiteral("#FF9F43") : QStringLiteral("#E5E7EB")));
        }
        QPushButton* viewBtn = Theme::button(m_table, QStringLiteral("查看"), QStringLiteral("small"),
                                              56, 24, QStringLiteral("#00E5FF"), 0);
        m_table->setCellWidget(row, 9, viewBtn);
        connect(viewBtn, &QPushButton::clicked, this, [this, e]() { OnViewDetail(e); });
    }
}

void ReportPage::UpdatePageInfo()
{
    int totalPages = (m_totalRows + m_pageSize - 1) / m_pageSize;
    if (totalPages < 1) totalPages = 1;
    m_pageNo = std::max(1, std::min(m_pageNo, totalPages));
    m_pageInfo->setText(QStringLiteral("第 %1 / %2 页 共 %3 条")
                            .arg(m_pageNo).arg(totalPages).arg(m_totalRows));
}

void ReportPage::onPrevPage()
{
    if (m_pageNo > 1) { m_pageNo--; Refresh(); }
}

void ReportPage::onNextPage()
{
    int totalPages = (m_totalRows + m_pageSize - 1) / m_pageSize;
    if (m_pageNo < totalPages) { m_pageNo++; Refresh(); }
}

void ReportPage::OnViewDetail(const Employee& emp)
{
    std::vector<Attendance> recs;
    for (const auto& r : Database::Instance().GetAllAttendance()) {
        if (r.emp_no == emp.emp_no) recs.push_back(r);
    }
    AttendanceDetailDialog dlg(this);
    dlg.setData(emp, recs);
    dlg.exec();
}

void ReportPage::onExportReport()
{
    std::wstring path = Util::GetExeDir() + L"\\考勤报表_" + Util::TodayString() + L".csv";
    QFile file(QString::fromStdWString(path));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out.setGenerateByteOrderMark(true);
    out << QStringLiteral("工号,姓名,部门,日期,时间,状态\n");
    for (const auto& a : Database::Instance().GetAllAttendance()) {
        out << QString::fromStdWString(a.emp_no) << ','
            << QString::fromStdWString(a.name) << ','
            << QString::fromStdWString(a.dept) << ','
            << QString::fromStdWString(a.date) << ','
            << QString::fromStdWString(a.time) << ','
            << QString::fromStdWString(a.status) << '\n';
    }
    file.close();
    QMessageBox::information(this, QStringLiteral("导出成功"),
                             QStringLiteral("报表已导出到：") + QString::fromStdWString(path));
}

void ReportPage::onExportExcel()
{
    // 按当前筛选条件的员工出勤汇总（同原 ExportExcel）
    std::wstring dateW = m_filterDate.isEmpty() ? Util::TodayString() : m_filterDate.toStdWString();
    std::wstring path = Util::GetExeDir() + L"\\考勤汇总_" + Util::TodayString() + L".csv";
    QFile file(QString::fromStdWString(path));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out.setGenerateByteOrderMark(true);
    out << QStringLiteral("工号,姓名,部门,应出勤,实出勤,迟到,早退,缺勤,出勤率\n");
    auto attRecords = Database::Instance().GetAttendanceByDate(dateW);
    for (const auto& e : Database::Instance().GetAllEmployees()) {
        if (!m_filterDept.isEmpty() && m_filterDept != QStringLiteral("全部部门") &&
            QString::fromStdWString(e.dept) != m_filterDept) continue;
        int present = 0, late = 0, early = 0;
        calcEmpStat(e, attRecords, present, late, early);
        const int shouldDays = 22;
        int absent = std::max(0, shouldDays - present);
        double rate = shouldDays > 0 ? (double)present / shouldDays * 100.0 : 0.0;
        out << QString::fromStdWString(e.emp_no) << ','
            << QString::fromStdWString(e.name) << ','
            << QString::fromStdWString(e.dept) << ','
            << shouldDays << ',' << present << ',' << late << ',' << early << ','
            << absent << ',' << percent(rate) << '\n';
    }
    file.close();
    QMessageBox::information(this, QStringLiteral("导出成功"),
                             QStringLiteral("汇总表已导出到：") + QString::fromStdWString(path));
}
