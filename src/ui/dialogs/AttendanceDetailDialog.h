#pragma once
#include <QDialog>
#include <QString>
#include <QStringList>
#include <QMap>
#include <QPoint>
#include <vector>
#include "Models.h"

class QLabel;
class QPushButton;
class QTableWidget;
class QMouseEvent;
class ChartWidget;

// 员工考勤明细弹窗：对应原 Duilib 的 CAttendanceDetailWnd（AttendanceDetailWnd.xml）
class AttendanceDetailDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AttendanceDetailDialog(QWidget* parent = nullptr);
    ~AttendanceDetailDialog() override;

    void setData(const Employee& emp, const std::vector<Attendance>& records);

protected:
    // 无边框标题栏拖动
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void populate();

private:
    Employee                  m_emp;
    std::vector<Attendance>   m_records;
    QStringList               m_days;              // 近 30 天日期（升序）
    QMap<QString, QString>    m_statusByDate;      // 日期 -> 状态
    std::vector<Attendance>   m_monthRecords;      // 近 30 天记录（倒序）

    QLabel*       m_nameLabel = nullptr;
    QLabel*       m_noLabel = nullptr;
    QLabel*       m_deptLabel = nullptr;
    QLabel*       m_faceLabel = nullptr;
    QLabel*       m_summaryLabel = nullptr;
    QLabel*       m_countLabel = nullptr;
    ChartWidget*  m_chart = nullptr;
    QTableWidget* m_table = nullptr;

    bool   m_dragging = false;
    QPoint m_dragPos;
};
