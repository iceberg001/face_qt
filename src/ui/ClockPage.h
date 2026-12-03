#pragma once
#include "NodeBase.h"
#include "Models.h"
#include <QTimer>
#include <QElapsedTimer>

class QLabel;
class QVBoxLayout;
class QCheckBox;
class QPushButton;
class QListWidget;
class VideoWidget;

// 人脸打卡 node：摄像头预览 + 手动/自动打卡 + 统计 + 今日打卡/未打卡人员列表
class ClockPage : public NodeBase
{
    Q_OBJECT
public:
    explicit ClockPage(QWidget* parent = nullptr);
    ~ClockPage() override;

    void onActivate() override;
    void onDeactivate() override;

private slots:
    void onCompareTimer();
    void onAutoToggled(bool checked);
    void onPunchClicked();

private:
    void TryCompare();
    bool DoMatchAndRecord();
    void ManualPunch();
    void UpdateModeUI();
    void RefreshStats();
    void RefreshRecords();
    void FillCheckedList(const std::vector<Attendance>& recs);
    void FillAbsentList(const std::vector<Employee>& emps);
    void SetTip(const QString& text, const char* color);
    QLabel* createStatCard(QVBoxLayout* layout, const char* icon,
                           const QString& title, const char* valueColor);

private:
    VideoWidget*  m_video = nullptr;
    QLabel*       m_tip = nullptr;
    QLabel*       m_userInfo = nullptr;
    QListWidget*  m_checkedList = nullptr;
    QListWidget*  m_absentList = nullptr;
    QCheckBox*    m_autoCheck = nullptr;
    QPushButton*  m_punchBtn = nullptr;
    QLabel*       m_statChecked = nullptr;
    QLabel*       m_statLate = nullptr;
    QLabel*       m_statAbsent = nullptr;

    QTimer        m_compareTimer;
    QElapsedTimer m_lastTick;      // 手动防抖 / 成功防重复
    QElapsedTimer m_successTick;   // 成功特效计时（VideoWidget 负责绘制）
    bool          m_autoMode = false;
    bool          m_lastMatched = false;
    bool          m_lastNoFace = false;
    std::wstring  m_lastEmpNo;
};
