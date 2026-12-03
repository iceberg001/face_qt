#pragma once
#include "NodeBase.h"
#include "Models.h"
#include <QString>
#include <vector>

class QLabel;
class QPushButton;
class QTableWidget;
class ChartWidget;

// 统计报表 node：对应原 Duilib 的 CNodeReport（NodeReport.xml）
class ReportPage : public NodeBase
{
    Q_OBJECT
public:
    explicit ReportPage(QWidget* parent = nullptr);
    ~ReportPage() override;

    void onActivate() override;

public slots:
    // 供日期/部门筛选弹窗后续接入；传空字符串表示恢复默认（今天 / 全部部门）
    void setFilterDate(const QString& date);
    void setFilterDept(const QString& dept);

signals:
    void requestDateFilter();
    void requestDeptFilter();

private slots:
    void onDateFilterClicked();
    void onDeptFilterClicked();
    void onExportReport();
    void onExportExcel();
    void onPrevPage();
    void onNextPage();

private:
    void Refresh();
    void UpdatePageInfo();
    void OnViewDetail(const Employee& emp);

private:
    QPushButton* m_dateFilterBtn = nullptr;
    QPushButton* m_deptFilterBtn = nullptr;
    QPushButton* m_prevBtn = nullptr;
    QPushButton* m_nextBtn = nullptr;

    QLabel*      m_totalLabel = nullptr;    // 应出勤人数
    QLabel*      m_presentLabel = nullptr;  // 实出勤人数
    QLabel*      m_rateLabel = nullptr;     // 出勤率
    QLabel*      m_abnormalLabel = nullptr; // 异常人次
    QLabel*      m_pageInfo = nullptr;

    ChartWidget* m_trendChart = nullptr;    // 近 7 日趋势（Line）
    ChartWidget* m_deptChart = nullptr;     // 部门对比（Bar）
    QTableWidget* m_table = nullptr;

    QString              m_filterDate;
    QString              m_filterDept;
    int                  m_pageNo = 1;
    int                  m_pageSize = 10;
    int                  m_totalRows = 0;
    std::vector<Employee> m_filteredEmps;
};
