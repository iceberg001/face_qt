#pragma once
#include <QMainWindow>
#include <QStackedWidget>
#include <QTimer>
#include <QLabel>
#include <QPoint>
#include <QVector>
#include <QString>

class NavButton;
class NodeBase;
class ClockPage;
class EnrollPage;
class ReportPage;
class EmployeePage;
class SettingPage;

// 主窗口：无边框 800x600，自绘标题栏 + 左侧导航 + node 组件容器
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private slots:
    void switchTab(int index);
    void updateClock();

private:
    QWidget*        m_titleBar = nullptr;
    QLabel*         m_clockLabel = nullptr;
    QLabel*         m_pageTitle = nullptr;
    QStackedWidget* m_stack = nullptr;
    QTimer          m_clockTimer;
    QPoint          m_dragPos;
    bool            m_dragging = false;

    QVector<NavButton*> m_navButtons;
    ClockPage*      m_clockPage = nullptr;
    EnrollPage*     m_enrollPage = nullptr;
    ReportPage*     m_reportPage = nullptr;
    EmployeePage*   m_employeePage = nullptr;
    SettingPage*    m_settingPage = nullptr;
    int             m_currentTab = -1;
};
