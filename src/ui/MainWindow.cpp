#include "MainWindow.h"
#include "Theme.h"
#include "NavButton.h"
#include "ClockPage.h"
#include "EnrollPage.h"
#include "ReportPage.h"
#include "EmployeePage.h"
#include "SettingPage.h"
#include "NodeBase.h"
#include "NodeManager.h"
#include "AppManager.h"
#include "Common.h"
#include "Database.h"
#include "Models.h"
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QCloseEvent>
#include <QIcon>
#include <QApplication>
#include <QDir>

// 弹窗
#include "dialogs/EmployeeAddDialog.h"
#include "dialogs/DateFilterDialog.h"
#include "dialogs/DeptFilterDialog.h"
#include "dialogs/AttendanceDetailDialog.h"

namespace {
// NODE_* 在 UNICODE 构建下是 wchar_t*，非 UNICODE 下是 char*
inline QString toNodeName(const wchar_t* s) { return s ? QString::fromWCharArray(s) : QString(); }
inline QString toNodeName(const char* s) { return s ? QString::fromLatin1(s) : QString(); }
} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint);
    setAttribute(Qt::WA_TranslucentBackground, false);
    setFixedSize(800, 600);
    setWindowTitle(QStringLiteral("智慧人脸考勤系统"));
    QIcon icon(QDir(QApplication::applicationDirPath()).filePath("app.ico"));
    if (!icon.isNull()) setWindowIcon(icon);

    QWidget* central = new QWidget(this);
    central->setObjectName("central");
    central->setStyleSheet(QStringLiteral(
        "#central { border-image: url(\"%1\") 0 0 0 0 stretch stretch; border-radius: 6px; }"
    ).arg(Theme::img("bg_main.png")));
    setCentralWidget(central);

    QVBoxLayout* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题栏 =====
    m_titleBar = new QWidget(central);
    m_titleBar->setObjectName("titleBar");
    m_titleBar->setFixedHeight(36);
    m_titleBar->setStyleSheet(QStringLiteral(
        "#titleBar { border-image: url(\"%1\") 0 0 0 0 stretch stretch; }"
    ).arg(Theme::img("bg_titlebar.png")));
    m_titleBar->installEventFilter(this);

    QHBoxLayout* title = new QHBoxLayout(m_titleBar);
    title->setContentsMargins(10, 0, 6, 0);
    title->setSpacing(0);

    m_clockLabel = Theme::label(m_titleBar, QString::fromStdWString(Util::NowString()), 3, "#FFFFFF");
    m_clockLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    title->addWidget(m_clockLabel);

    title->addStretch(1);
    m_pageTitle = Theme::label(m_titleBar, QStringLiteral("人脸识别考勤系统  -  人脸打卡"), 3, "#FFFFFF", Qt::AlignCenter);
    m_pageTitle->setFixedWidth(520);
    title->addWidget(m_pageTitle);
    title->addStretch(1);

    QPushButton* minBtn = new QPushButton(m_titleBar);
    minBtn->setFixedSize(32, 24);
    minBtn->setCursor(Qt::PointingHandCursor);
    minBtn->setStyleSheet(QStringLiteral("QPushButton { border-image: url(\"%1\"); border: 0px; }")
                              .arg(Theme::img("winbtn_min.png")));
    connect(minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);
    title->addWidget(minBtn);

    QPushButton* closeBtn = new QPushButton(m_titleBar);
    closeBtn->setFixedSize(32, 24);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setStyleSheet(QStringLiteral(
        "QPushButton { border-image: url(\"%1\"); border: 0px; }"
        "QPushButton:hover { border-image: url(\"%2\"); }"
    ).arg(Theme::img("winbtn_close.png"), Theme::img("winbtn_close_hover.png")));
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);
    title->addWidget(closeBtn);
    root->addWidget(m_titleBar);

    // ===== 主体 =====
    QWidget* body = new QWidget(central);
    QHBoxLayout* bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);

    // 左侧导航
    QWidget* sidebar = new QWidget(body);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(120);
    sidebar->setStyleSheet(QStringLiteral(
        "#sidebar { border-image: url(\"%1\") 0 0 0 0 stretch stretch; }"
    ).arg(Theme::img("bg_sidebar.png")));
    QVBoxLayout* nav = new QVBoxLayout(sidebar);
    nav->setContentsMargins(0, 0, 0, 0);
    nav->setSpacing(0);

    nav->addSpacing(14);
    QWidget* logoRow = new QWidget(sidebar);
    QHBoxLayout* logoLayout = new QHBoxLayout(logoRow);
    logoLayout->setContentsMargins(10, 0, 0, 0);
    logoLayout->setSpacing(0);
    QLabel* logo = new QLabel(logoRow);
    QPixmap logoPix(Theme::img("logo.png"));
    logo->setPixmap(logoPix.scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setFixedSize(36, 36);
    logoLayout->addWidget(logo);
    logoLayout->addSpacing(8);
    QWidget* brand = new QWidget(logoRow);
    QVBoxLayout* brandLayout = new QVBoxLayout(brand);
    brandLayout->setContentsMargins(0, 0, 0, 0);
    brandLayout->setSpacing(0);
    brandLayout->addWidget(Theme::label(brand, QStringLiteral("智慧人脸考勤"), 3, "#E4EAF4"));
    brandLayout->addWidget(Theme::label(brand, QStringLiteral("INTELLIGENT ATTENDANCE"), 1, "#6B7A94"));
    logoLayout->addWidget(brand);
    logoLayout->addStretch(1);
    logoRow->setFixedHeight(44);
    nav->addWidget(logoRow);
    nav->addSpacing(12);

    struct TabDef { const char* icon; const char* title; };
    static const TabDef tabs[] = {
        { "icon_nav_clock.png",    "人脸打卡" },
        { "icon_nav_face.png",     "人脸录入" },
        { "icon_nav_chart.png",    "统计报表" },
        { "icon_nav_users.png",    "人员管理" },
        { "icon_nav_settings.png", "系统设置" },
    };
    for (int i = 0; i < 5; ++i) {
        NavButton* b = new NavButton(QString::fromLatin1(tabs[i].icon),
                                     QString::fromUtf8(tabs[i].title), sidebar);
        b->setChecked(i == 0);
        connect(b, &QPushButton::clicked, this, [this, i]() { switchTab(i); });
        m_navButtons.append(b);
        nav->addWidget(b);
    }

    nav->addStretch(1);
    QWidget* adminRow = new QWidget(sidebar);
    adminRow->setFixedHeight(44);
    adminRow->setStyleSheet("QWidget { background: #121A2A; }");
    QVBoxLayout* adminLayout = new QVBoxLayout(adminRow);
    adminLayout->setContentsMargins(0, 0, 0, 0);
    adminLayout->setSpacing(0);
    adminLayout->addWidget(Theme::label(adminRow, QStringLiteral("管理员"), 3, "#E4EAF4", Qt::AlignCenter), 1);
    adminLayout->addWidget(Theme::label(adminRow, QStringLiteral("administrator"), 3, "#6B7A94", Qt::AlignCenter), 1);
    nav->addWidget(adminRow);
    bodyLayout->addWidget(sidebar);

    // 右侧页面
    m_stack = new QStackedWidget(body);
    m_stack->setStyleSheet("QStackedWidget { background: #0D1626; }");
    m_clockPage = new ClockPage(m_stack);
    m_enrollPage = new EnrollPage(m_stack);
    m_reportPage = new ReportPage(m_stack);
    m_employeePage = new EmployeePage(m_stack);
    m_settingPage = new SettingPage(m_stack);
    m_stack->addWidget(m_clockPage);
    m_stack->addWidget(m_enrollPage);
    m_stack->addWidget(m_reportPage);
    m_stack->addWidget(m_employeePage);
    m_stack->addWidget(m_settingPage);

    // 与 Duilib 版本一致：一个 tab 对应一个 node，注册到 NodeManager 统一切换
    NodeManager& nm = NodeManager::Instance();
    nm.Register(toNodeName(NODE_CLOCK), m_clockPage);
    nm.Register(toNodeName(NODE_ENROLL), m_enrollPage);
    nm.Register(toNodeName(NODE_REPORT), m_reportPage);
    nm.Register(toNodeName(NODE_EMPLOYEE), m_employeePage);
    nm.Register(toNodeName(NODE_SETTING), m_settingPage);

    // 统计报表页的筛选弹窗接入（与 Duilib 版本一致）
    connect(m_reportPage, &ReportPage::requestDateFilter, this, [this]() {
        DateFilterDialog dlg(this);
        dlg.setDate(QString::fromStdWString(Util::TodayString()).toStdWString());
        if (dlg.exec() == QDialog::Accepted && dlg.isConfirmed()) {
            m_reportPage->setFilterDate(QString::fromStdWString(dlg.date()));
        }
    });
    connect(m_reportPage, &ReportPage::requestDeptFilter, this, [this]() {
        DeptFilterDialog dlg(this);
        // 从数据库取全部部门列表
        std::vector<std::wstring> depts;
        std::vector<Employee> emps = Database::Instance().GetAllEmployees();
        for (size_t i = 0; i < emps.size(); ++i) {
            if (std::find(depts.begin(), depts.end(), emps[i].dept) == depts.end()) {
                depts.push_back(emps[i].dept);
            }
        }
        dlg.setDeptList(depts, std::wstring());
        if (dlg.exec() == QDialog::Accepted && dlg.isConfirmed()) {
            m_reportPage->setFilterDept(QString::fromStdWString(dlg.dept()));
        }
    });

    bodyLayout->addWidget(m_stack);
    root->addWidget(body, 1);

    connect(&m_clockTimer, &QTimer::timeout, this, &MainWindow::updateClock);
    m_clockTimer.start(1000);
    switchTab(0);
}

void MainWindow::switchTab(int index)
{
    if (index < 0 || index >= m_stack->count()) return;
    if (m_currentTab == index) return;

    static const wchar_t* nodeNames[] = {
        NODE_CLOCK, NODE_ENROLL, NODE_REPORT, NODE_EMPLOYEE, NODE_SETTING
    };
    static const char* titles[] = {
        "人脸识别考勤系统  -  人脸打卡",
        "人脸识别考勤系统  -  人脸录入",
        "人脸识别考勤系统  -  统计报表",
        "人脸识别考勤系统  -  人员管理",
        "人脸识别考勤系统  -  系统设置",
    };

    m_currentTab = index;
    for (int i = 0; i < m_navButtons.size(); ++i) {
        m_navButtons[i]->setChecked(i == index);
    }
    m_pageTitle->setText(QString::fromUtf8(titles[index]));

    NodeManager& nm = NodeManager::Instance();
    nm.SwitchTo(toNodeName(nodeNames[index]));
    if (NodeBase* node = nm.Get(toNodeName(nodeNames[index]))) {
        m_stack->setCurrentWidget(node);
    }
}

void MainWindow::updateClock()
{
    if (m_clockLabel) m_clockLabel->setText(QString::fromStdWString(Util::NowString()));
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_titleBar) {
        if (event->type() == QEvent::MouseButtonPress) {
            QMouseEvent* me = static_cast<QMouseEvent*>(event);
            if (me->button() == Qt::LeftButton) {
                m_dragging = true;
                m_dragPos = me->globalPos() - frameGeometry().topLeft();
                return true;
            }
        } else if (event->type() == QEvent::MouseMove && m_dragging) {
            QMouseEvent* me = static_cast<QMouseEvent*>(event);
            move(me->globalPos() - m_dragPos);
            return true;
        } else if (event->type() == QEvent::MouseButtonRelease) {
            m_dragging = false;
            return true;
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (NodeBase* node = NodeManager::Instance().Current()) node->onDeactivate();
    QMainWindow::closeEvent(event);
}
