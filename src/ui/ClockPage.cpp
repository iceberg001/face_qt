#include "ClockPage.h"
#include "Theme.h"
#include "VideoWidget.h"
#include "Common.h"
#include "AppManager.h"
#include "Database.h"
#include "FaceEngine.h"
#include "CameraCapture.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QCheckBox>
#include <QPushButton>
#include <QListWidget>
#include <QListWidgetItem>
#include <QAbstractItemView>
#include <QPixmap>

namespace {

// NODE_* 在 UNICODE 构建下是 wchar_t*，非 UNICODE 下是 char*，两种都兼容
QString toNodeName(const wchar_t* s) { return QString::fromWCharArray(s); }
QString toNodeName(const char* s) { return QString::fromLatin1(s); }

// Theme::panel 的样式表选择器会应用到子控件，这里把背景限定在面板自身
void scopedPanel(QWidget* widget, const char* objectName, const char* imageFile)
{
    widget->setObjectName(QString::fromLatin1(objectName));
    Theme::panel(widget, imageFile);
    widget->setStyleSheet(QStringLiteral("#%1 { border-image: url(\"%2\") 0 0 0 0 stretch stretch; }")
                              .arg(QString::fromLatin1(objectName), Theme::img(imageFile)));
}

void setAvatar(QLabel* label, int size)
{
    label->setFixedSize(size, size);
    QPixmap pix(Theme::img("avatar_placeholder.png"));
    label->setPixmap(pix.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

} // namespace

ClockPage::ClockPage(QWidget* parent)
    : NodeBase(parent)
{
    setNodeName(toNodeName(NODE_CLOCK));

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题（原 XML height=40）=====
    QWidget* titleBar = new QWidget(this);
    titleBar->setFixedHeight(40);
    QVBoxLayout* titleL = new QVBoxLayout(titleBar);
    titleL->setContentsMargins(0, 0, 0, 0);
    titleL->setSpacing(0);
    titleL->addStretch(1);
    QLabel* title = Theme::label(titleBar, QStringLiteral("人脸打卡"), 4, QStringLiteral("#E4EAF4"), Qt::AlignCenter);
    title->setFixedHeight(28);
    titleL->addWidget(title);
    titleL->addStretch(1);
    root->addWidget(titleBar);

    // ===== 内容区（inset 10，左右间距 14）=====
    QWidget* content = new QWidget(this);
    QHBoxLayout* contentL = new QHBoxLayout(content);
    contentL->setContentsMargins(10, 10, 10, 10);
    contentL->setSpacing(14);
    root->addWidget(content, 1);

    // ---------- 左：摄像头 + 打卡操作 + 统计卡 ----------
    QWidget* left = new QWidget(content);
    left->setFixedWidth(300);
    scopedPanel(left, "clockLeftPanel", "panel_form.png");
    QVBoxLayout* leftL = new QVBoxLayout(left);
    leftL->setContentsMargins(20, 4, 20, 8);
    leftL->setSpacing(0);

    QWidget* videoRow = new QWidget(left);
    videoRow->setFixedHeight(260);
    QHBoxLayout* videoL = new QHBoxLayout(videoRow);
    videoL->setContentsMargins(0, 0, 0, 0);
    videoL->setSpacing(0);
    videoL->addStretch(1);
    m_video = new VideoWidget(videoRow);
    m_video->setFixedSize(260, 260);
    m_video->setMirror(true);
    m_video->setShowFrame(true);
    m_video->setScanEnabled(true);
    m_video->setSample(Theme::img("face_sample_male.png"));
    videoL->addWidget(m_video);
    videoL->addStretch(1);
    leftL->addWidget(videoRow);

    leftL->addSpacing(6);
    m_tip = Theme::label(left, QStringLiteral("请将面部对准摄像头，保持光线充足"), 1,
                         QStringLiteral("#94A3B8"), Qt::AlignCenter);
    m_tip->setFixedHeight(24);
    leftL->addWidget(m_tip);

    leftL->addSpacing(8);
    QWidget* modeRow = new QWidget(left);
    modeRow->setFixedHeight(34);
    QHBoxLayout* modeL = new QHBoxLayout(modeRow);
    modeL->setContentsMargins(0, 0, 0, 0);
    modeL->setSpacing(0);
    modeL->addStretch(1);
    m_autoCheck = new QCheckBox(QStringLiteral("自动打卡"), modeRow);
    m_autoCheck->setFixedSize(70, 24);
    Theme::applyCheckBox(m_autoCheck);
    modeL->addWidget(m_autoCheck);
    modeL->addSpacing(10);
    m_punchBtn = Theme::button(modeRow, QStringLiteral("打卡"), QStringLiteral("primary"),
                               110, 30, QStringLiteral("#C9D4E4"), 3);
    modeL->addWidget(m_punchBtn);
    modeL->addStretch(1);
    leftL->addWidget(modeRow);

    leftL->addSpacing(10);
    m_statChecked = createStatCard(leftL, "icon_stat_clock.png", QStringLiteral("今日已打卡"), "#2DDCF0");
    leftL->addSpacing(8);
    m_statLate = createStatCard(leftL, "icon_stat_warning.png", QStringLiteral("迟到"), "#FF9C3C");
    leftL->addSpacing(8);
    m_statAbsent = createStatCard(leftL, "icon_stat_users.png", QStringLiteral("未打卡"), "#F05674");
    leftL->addStretch(1);
    contentL->addWidget(left);

    // ---------- 右：今日已打卡 / 未打卡人员列表 ----------
    QWidget* right = new QWidget(content);
    scopedPanel(right, "clockRightPanel", "panel_records.png");
    QVBoxLayout* rightL = new QVBoxLayout(right);
    rightL->setContentsMargins(0, 12, 0, 12);
    rightL->setSpacing(0);

    QLabel* checkedTitle = Theme::label(right, QStringLiteral("今日已打卡"), 3, QStringLiteral("#E4EAF4"));
    checkedTitle->setFixedHeight(20);
    QHBoxLayout* checkedTitleL = new QHBoxLayout;
    checkedTitleL->setContentsMargins(16, 0, 0, 0);
    checkedTitleL->setSpacing(6);
    QLabel* checkedIcon = new QLabel(right);
    checkedIcon->setFixedSize(16, 16);
    checkedIcon->setPixmap(QPixmap(Theme::img("icon_stat_clock.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    checkedTitleL->addWidget(checkedIcon);
    checkedTitleL->addWidget(checkedTitle);
    checkedTitleL->addStretch(1);
    rightL->addLayout(checkedTitleL);

    rightL->addSpacing(6);
    m_checkedList = new QListWidget(right);
    m_checkedList->setFixedHeight(160);
    m_checkedList->setSelectionMode(QAbstractItemView::NoSelection);
    m_checkedList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    Theme::applyList(m_checkedList);
    rightL->addWidget(m_checkedList);

    rightL->addSpacing(8);
    QLabel* absentTitle = Theme::label(right, QStringLiteral("未打卡人员"), 3, QStringLiteral("#E4EAF4"));
    absentTitle->setFixedHeight(20);
    QHBoxLayout* absentTitleL = new QHBoxLayout;
    absentTitleL->setContentsMargins(16, 0, 0, 0);
    absentTitleL->setSpacing(6);
    QLabel* absentIcon = new QLabel(right);
    absentIcon->setFixedSize(16, 16);
    absentIcon->setPixmap(QPixmap(Theme::img("icon_stat_users.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    absentTitleL->addWidget(absentIcon);
    absentTitleL->addWidget(absentTitle);
    absentTitleL->addStretch(1);
    rightL->addLayout(absentTitleL);

    rightL->addSpacing(6);
    m_absentList = new QListWidget(right);
    m_absentList->setFixedHeight(160);
    m_absentList->setSelectionMode(QAbstractItemView::NoSelection);
    m_absentList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    Theme::applyList(m_absentList);
    rightL->addWidget(m_absentList);

    rightL->addSpacing(8);
    QFrame* infoBar = new QFrame(right);
    infoBar->setObjectName(QStringLiteral("clockInfoBar"));
    infoBar->setFixedHeight(30);
    infoBar->setStyleSheet(QStringLiteral(
        "#clockInfoBar { background: #123040; border: 1px solid #1D4A5C; border-radius: 4px; }"));
    QHBoxLayout* infoL = new QHBoxLayout(infoBar);
    infoL->setContentsMargins(10, 0, 0, 0);
    infoL->setSpacing(6);
    QLabel* checkIcon = new QLabel(infoBar);
    checkIcon->setFixedSize(16, 16);
    checkIcon->setPixmap(QPixmap(Theme::img("icon_check_circle.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    infoL->addWidget(checkIcon);
    m_userInfo = Theme::label(infoBar, QString(), 1, QStringLiteral("#6EEAF5"));
    infoL->addWidget(m_userInfo);
    infoL->addStretch(1);
    rightL->addWidget(infoBar);
    rightL->addStretch(1);
    contentL->addWidget(right, 1);

    m_compareTimer.setInterval(800);
    connect(&m_compareTimer, &QTimer::timeout, this, &ClockPage::onCompareTimer);
    connect(m_autoCheck, &QCheckBox::toggled, this, &ClockPage::onAutoToggled);
    connect(m_punchBtn, &QPushButton::clicked, this, &ClockPage::onPunchClicked);
}

ClockPage::~ClockPage() {}

QLabel* ClockPage::createStatCard(QVBoxLayout* layout, const char* icon,
                                  const QString& title, const char* valueColor)
{
    QWidget* card = new QWidget(this);
    card->setObjectName(QStringLiteral("clockStatCard"));
    card->setFixedHeight(48);
    card->setStyleSheet(QStringLiteral("#clockStatCard { border-image: url(\"%1\") 0 0 0 0 stretch stretch; }")
                            .arg(Theme::img("panel_card.png")));
    QHBoxLayout* hl = new QHBoxLayout(card);
    hl->setContentsMargins(16, 0, 10, 0);
    hl->setSpacing(0);
    QLabel* iconLabel = new QLabel(card);
    iconLabel->setFixedSize(16, 16);
    iconLabel->setPixmap(QPixmap(Theme::img(icon)).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    hl->addWidget(iconLabel);
    hl->addSpacing(6);
    hl->addWidget(Theme::label(card, title, 1, QStringLiteral("#94A3B8")));
    hl->addStretch(1);
    QLabel* value = Theme::label(card, QStringLiteral("0"), 5, QString::fromLatin1(valueColor), Qt::AlignCenter);
    value->setFixedWidth(40);
    hl->addWidget(value);
    layout->addWidget(card);
    return value;
}

void ClockPage::onActivate()
{
    setActive(true);
    RefreshStats();
    RefreshRecords();
    UpdateModeUI();
    SetTip(m_autoMode ? QStringLiteral("自动打卡已开启") : QStringLiteral("请点击打卡按钮进行手动打卡"), "#9CA3AF");

    m_video->setLive(true);
    m_video->setScanEnabled(true);
    if (!CameraCapture::Instance().IsRunning()) {
        CameraCapture::Instance().Start();
        SetTip(QStringLiteral("正在启动摄像头，请稍候..."), "#FF9F43");
    }
    m_compareTimer.start();
}

void ClockPage::onDeactivate()
{
    setActive(false);
    m_compareTimer.stop();          // 切走页面停止识别
    m_video->setLive(false);
    m_video->setScanEnabled(false);
    m_lastMatched = false;
}

void ClockPage::onCompareTimer()
{
    if (m_autoMode) TryCompare();
}

void ClockPage::onAutoToggled(bool checked)
{
    m_autoMode = checked;
    UpdateModeUI();
    SetTip(checked ? QStringLiteral("自动打卡已开启") : QStringLiteral("请点击打卡按钮进行手动打卡"), "#9CA3AF");
}

void ClockPage::onPunchClicked()
{
    ManualPunch();
}

void ClockPage::UpdateModeUI()
{
    m_punchBtn->setEnabled(!m_autoMode);
}

void ClockPage::SetTip(const QString& text, const char* color)
{
    if (!m_tip) return;
    m_tip->setText(text);
    m_tip->setStyleSheet(QStringLiteral("QLabel { color: %1; }").arg(QString::fromLatin1(color)));
}

// 手动打卡：拍一张当前摄像头画面与录入照片匹配
void ClockPage::ManualPunch()
{
    if (!CameraCapture::Instance().IsRunning()) {
        SetTip(QStringLiteral("摄像头未就绪，请稍候"), "#FF9F43");
        return;
    }
    // 点击防抖：1 秒内不重复提交
    if (m_lastTick.isValid() && m_lastTick.elapsed() < 1000) return;
    m_lastTick.restart();

    SetTip(QStringLiteral("正在比对，请保持正对摄像头..."), "#6EEAF5");
    if (!DoMatchAndRecord()) {
        if (m_lastNoFace) SetTip(QStringLiteral("未检测到人脸，请正对摄像头并保证光线充足"), "#FF9F43");
        else SetTip(QStringLiteral("人脸与录入照片不匹配，请调整角度和光线后重试"), "#FF9F43");
        m_lastMatched = false;
    }
}

// 自动模式下的循环识别（800ms）
void ClockPage::TryCompare()
{
    if (!CameraCapture::Instance().IsRunning()) return;
    // 防抖：3 秒内同一人只记录一次
    if (m_lastMatched && m_lastTick.isValid() && m_lastTick.elapsed() < 3000) return;

    if (!DoMatchAndRecord()) {
        if (!m_lastMatched) SetTip(QStringLiteral("正在识别中，请正对摄像头"), "#9CA3AF");
        m_lastMatched = false;
    }
}

// 抓当前帧 → 人脸匹配 → 写考勤记录；匹配成功返回 true
bool ClockPage::DoMatchAndRecord()
{
    vector<unsigned char> rgb;
    int w = 0, h = 0;
    if (!CameraCapture::Instance().GetFrame(rgb, w, h)) return false;

    float threshold = AppManager::Instance().faceThreshold() / 100.0f;
    FaceEngine::MatchResult r = FaceEngine::Instance().MatchFrame(rgb.data(), w, h, threshold);
    m_lastNoFace = r.noFace;
    if (!r.matched) return false;

    std::wstring date = Util::TodayString();
    if (Database::Instance().HasCheckedToday(r.empNo, date)) {
        SetTip(QStringLiteral("今日已打卡，请勿重复"), "#FF9F43");
        m_lastMatched = true;
        m_lastTick.restart();
        return true;
    }

    Attendance a;
    a.emp_no = r.empNo;
    a.name = r.name;
    Employee e;
    if (Database::Instance().GetEmployee(r.empNo, e)) a.dept = e.dept;
    a.date = date;
    a.time = Util::TimeString();
    QString time = QString::fromStdWString(a.time);
    int hh = time.left(2).toInt();
    int mm = time.mid(3, 2).toInt();
    a.status = (hh > 9 || (hh == 9 && mm > 0) ? QStringLiteral("迟到") : QStringLiteral("正常")).toStdWString();
    Database::Instance().InsertAttendance(a);

    m_userInfo->setText(QStringLiteral("%1  编号: %2  部门: %3")
                            .arg(QString::fromStdWString(r.name),
                                 QString::fromStdWString(r.empNo),
                                 QString::fromStdWString(a.dept)));
    SetTip(QStringLiteral("识别成功，打卡通过"), "#10B981");
    m_video->triggerSuccess();
    RefreshStats();
    RefreshRecords();

    m_lastMatched = true;
    m_lastTick.restart();
    m_successTick.restart();
    m_lastEmpNo = r.empNo;
    return true;
}

void ClockPage::RefreshStats()
{
    std::wstring date = Util::TodayString();
    m_statChecked->setText(QString::number(Database::Instance().GetCheckedCountToday(date)));
    m_statLate->setText(QString::number(Database::Instance().GetLateCountToday(date)));
    m_statAbsent->setText(QString::number(Database::Instance().GetAbsentCountToday(date)));
}

void ClockPage::RefreshRecords()
{
    std::wstring date = Util::TodayString();
    std::vector<Attendance> records = Database::Instance().GetAttendanceByDate(date);
    std::vector<Employee> emps = Database::Instance().GetAllEmployees();

    std::map<std::wstring, const Attendance*> byNo;
    for (const Attendance& a : records) byNo[a.emp_no] = &a;

    std::vector<Attendance> checked;
    std::vector<Employee> absent;
    for (const Employee& e : emps) {
        std::map<std::wstring, const Attendance*>::const_iterator it = byNo.find(e.emp_no);
        if (it != byNo.end()) checked.push_back(*it->second);
        else absent.push_back(e);
    }
    FillCheckedList(checked);
    FillAbsentList(absent);
}

// 列表行统一使用的列宽（右栏实际可用约 346px，需留出边距，避免徽章被裁切）
namespace {
const int kListRowHeight = 36;
const int kAvatarCol     = 28;
const int kNameCol       = 68;
const int kNoCol         = 96;
const int kTimeCol       = 56;
const int kBadgeCol      = 60;   // 徽章图片原始宽度 60x25

// 用样式表显式设色：QListWidget 的样式表会覆盖 QPalette，必须走 stylesheet
QLabel* listText(QWidget* parent, const QString& text, int fontId,
                 const QString& color, int width)
{
    QLabel* l = Theme::label(parent, text, fontId, color);
    l->setFixedWidth(width);
    l->setStyleSheet(QStringLiteral("QLabel { color: %1; background: transparent; }").arg(color));
    return l;
}

// 状态徽章：PNG 已包含文字，直接用 border-image 显示，不再叠加 QLabel 文字
QLabel* listBadge(QWidget* parent, const char* imageFile)
{
    QLabel* l = new QLabel(parent);
    l->setFixedSize(kBadgeCol, 25);
    l->setStyleSheet(QStringLiteral("QLabel { border-image: url(\"%1\") 0 0 0 0 stretch stretch; }")
                         .arg(Theme::img(imageFile)));
    return l;
}
} // namespace

void ClockPage::FillCheckedList(const std::vector<Attendance>& recs)
{
    m_checkedList->clear();
    for (const Attendance& a : recs) {
        QWidget* row = new QWidget;
        row->setFixedHeight(kListRowHeight);
        QHBoxLayout* hl = new QHBoxLayout(row);
        hl->setContentsMargins(4, 0, 4, 0);
        hl->setSpacing(2);

        QLabel* avatar = new QLabel(row);
        setAvatar(avatar, kAvatarCol);
        hl->addWidget(avatar);

        hl->addWidget(listText(row, QString::fromStdWString(a.name), 3, QStringLiteral("#E4EAF4"), kNameCol));
        hl->addWidget(listText(row, QString::fromStdWString(a.emp_no), 0, QStringLiteral("#9CA3AF"), kNoCol));
        hl->addWidget(listText(row, QString::fromStdWString(a.time), 0, QStringLiteral("#9CA3AF"), kTimeCol));

        bool normal = (a.status == L"正常");
        hl->addWidget(listBadge(row, normal ? "badge_normal.png" : "badge_late.png"));

        QListWidgetItem* item = new QListWidgetItem;
        item->setSizeHint(QSize(kAvatarCol + kNameCol + kNoCol + kTimeCol + kBadgeCol + 16, kListRowHeight));
        m_checkedList->addItem(item);
        m_checkedList->setItemWidget(item, row);
    }
}

void ClockPage::FillAbsentList(const std::vector<Employee>& emps)
{
    m_absentList->clear();
    for (const Employee& e : emps) {
        QWidget* row = new QWidget;
        row->setFixedHeight(kListRowHeight);
        QHBoxLayout* hl = new QHBoxLayout(row);
        hl->setContentsMargins(4, 0, 4, 0);
        hl->setSpacing(2);

        QLabel* avatar = new QLabel(row);
        setAvatar(avatar, kAvatarCol);
        hl->addWidget(avatar);

        hl->addWidget(listText(row, QString::fromStdWString(e.name), 3, QStringLiteral("#E4EAF4"), kNameCol));
        hl->addWidget(listText(row, QString::fromStdWString(e.emp_no), 0, QStringLiteral("#9CA3AF"), kNoCol));
        hl->addStretch(1);
        hl->addWidget(listBadge(row, "badge_absent.png"));

        QListWidgetItem* item = new QListWidgetItem;
        item->setSizeHint(QSize(kAvatarCol + kNameCol + kNoCol + kBadgeCol + 40, kListRowHeight));
        m_absentList->addItem(item);
        m_absentList->setItemWidget(item, row);
    }
}
