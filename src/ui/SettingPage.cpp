#include "SettingPage.h"
#include "Theme.h"
#include "SwitchButton.h"
#include "Common.h"
#include "AppManager.h"
#include "FaceEngine.h"
#include "CameraCapture.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QPushButton>
#include <QPixmap>
#include <QPalette>
#include <QColor>

namespace {

QString toQString(const wchar_t* s) { return s ? QString::fromWCharArray(s) : QString(); }
QString toQString(const char* s) { return s ? QString::fromLatin1(s) : QString(); }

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

// 原 XML 中每组标题：icon + 16px + 标题
void addSection(QVBoxLayout* pl, QWidget* parent, const char* iconFile,
                const QString& title)
{
    QWidget* head = new QWidget(parent);
    head->setFixedHeight(22);
    QHBoxLayout* hl = new QHBoxLayout(head);
    hl->setContentsMargins(16, 0, 0, 0);
    hl->setSpacing(0);
    QLabel* icon = new QLabel(head);
    icon->setFixedSize(16, 16);
    icon->setPixmap(QPixmap(Theme::img(iconFile)).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    hl->addWidget(icon);
    hl->addSpacing(6);
    hl->addWidget(Theme::label(head, title, 3, QStringLiteral("#2DDCF0")));
    hl->addStretch(1);
    pl->addWidget(head);
}

} // namespace

SettingPage::SettingPage(QWidget* parent)
    : NodeBase(parent)
{
    setNodeName(toQString(NODE_SETTING));

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题行 40 =====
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
    tb->addWidget(Theme::label(titleBox, QStringLiteral("系统设置"), 4, QStringLiteral("#E4EAF4")));
    titleL->addWidget(titleBox);
    titleL->addStretch(1);
    root->addWidget(titleBar);

    // ===== 内容区（原 XML inset 10 + Control 14）=====
    QWidget* content = new QWidget(this);
    QHBoxLayout* contentL = new QHBoxLayout(content);
    contentL->setContentsMargins(24, 10, 24, 18);
    contentL->setSpacing(0);

    QWidget* panel = new QWidget(content);
    panelBg(panel, "settingPanel", "panel_panel.png");
    QVBoxLayout* pl = new QVBoxLayout(panel);
    pl->setContentsMargins(0, 0, 0, 0);
    pl->setSpacing(0);

    // ===== 人脸识别参数 =====
    addSection(pl, panel, "icon_nav_face.png", QStringLiteral("人脸识别参数"));
    pl->addSpacing(8);

    QWidget* thRow = new QWidget(panel);
    thRow->setFixedHeight(22);
    QHBoxLayout* thL = new QHBoxLayout(thRow);
    thL->setContentsMargins(16, 0, 0, 0);
    thL->setSpacing(0);
    thL->addWidget(Theme::label(thRow, QStringLiteral("匹配阈值"), 1, QStringLiteral("#E4EAF4"),
                                Qt::AlignLeft | Qt::AlignVCenter));
    thL->itemAt(0)->widget()->setFixedWidth(100);
    thL->addSpacing(16);
    m_thresholdVal = Theme::label(thRow, QStringLiteral("50%"), 1, QStringLiteral("#2DDCF0"),
                                  Qt::AlignRight | Qt::AlignVCenter);
    m_thresholdVal->setFixedWidth(50);
    thL->addWidget(m_thresholdVal);
    thL->addStretch(1);
    pl->addWidget(thRow);

    QWidget* sliderRow = new QWidget(panel);
    sliderRow->setFixedHeight(18);
    QHBoxLayout* sl = new QHBoxLayout(sliderRow);
    sl->setContentsMargins(16, 0, 16, 0);
    sl->setSpacing(0);
    m_threshold = new QSlider(Qt::Horizontal, sliderRow);
    m_threshold->setRange(20, 80);
    m_threshold->setFixedHeight(14);
    m_threshold->setStyleSheet(QStringLiteral(
        "QSlider::groove:horizontal { height: 6px; border-image: url(\"%1\") 0 0 0 0 stretch stretch; }"
        "QSlider::sub-page:horizontal { border-image: url(\"%2\") 0 0 0 0 stretch stretch; }"
        "QSlider::add-page:horizontal { background: transparent; }"
        "QSlider::handle:horizontal { width: 14px; margin: -4px 0; image: url(\"%3\"); }"
        "QSlider::handle:horizontal:hover { image: url(\"%4\"); }")
        .arg(Theme::img("slider_track.png"), Theme::img("slider_fill.png"),
             Theme::img("slider_thumb.png"), Theme::img("slider_thumb_hover.png")));
    sl->addWidget(m_threshold);
    pl->addWidget(sliderRow);

    QWidget* hintRow = new QWidget(panel);
    hintRow->setFixedHeight(16);
    QHBoxLayout* hintL = new QHBoxLayout(hintRow);
    hintL->setContentsMargins(16, 0, 0, 0);
    hintL->setSpacing(0);
    hintL->addWidget(Theme::label(hintRow, QStringLiteral("阈值越低越严格，建议 35% - 50%"), 1,
                                  QStringLiteral("#6B7A94")));
    hintL->addStretch(1);
    pl->addWidget(hintRow);
    pl->addSpacing(10);

    QWidget* antiRow = new QWidget(panel);
    antiRow->setFixedHeight(28);
    QHBoxLayout* antiL = new QHBoxLayout(antiRow);
    antiL->setContentsMargins(16, 0, 16, 0);
    antiL->setSpacing(0);
    antiL->addWidget(Theme::label(antiRow, QStringLiteral("活体检测（防照片攻击）"), 1,
                                  QStringLiteral("#E4EAF4")));
    antiL->addStretch(1);
    m_antiSpoof = new SwitchButton(antiRow);
    antiL->addWidget(m_antiSpoof);
    pl->addWidget(antiRow);
    pl->addSpacing(12);

    // ===== 摄像头参数 =====
    addSection(pl, panel, "icon_camera.png", QStringLiteral("摄像头参数"));
    pl->addSpacing(4);

    QWidget* rotateRow = new QWidget(panel);
    rotateRow->setFixedHeight(46);
    QHBoxLayout* rotL = new QHBoxLayout(rotateRow);
    rotL->setContentsMargins(16, 0, 16, 0);
    rotL->setSpacing(0);
    QLabel* rotName = Theme::label(rotateRow, QStringLiteral("画面旋转"), 1, QStringLiteral("#E4EAF4"));
    rotName->setFixedWidth(100);
    rotL->addWidget(rotName);
    m_rotateVal = Theme::label(rotateRow, QStringLiteral("0°"), 1, QStringLiteral("#2DDCF0"));
    m_rotateVal->setFixedWidth(70);
    rotL->addWidget(m_rotateVal);
    rotL->addSpacing(10);
    QPushButton* rotateBtn = Theme::button(rotateRow, QStringLiteral("旋转 90°"), QStringLiteral("secondary"),
                                           70, 30, QStringLiteral("#C9D4E4"), 0);
    rotL->addWidget(rotateBtn);
    rotL->addStretch(1);
    pl->addWidget(rotateRow);

    QWidget* modelRow = new QWidget(panel);
    modelRow->setFixedHeight(46);
    QHBoxLayout* mdlL = new QHBoxLayout(modelRow);
    mdlL->setContentsMargins(16, 0, 16, 0);
    mdlL->setSpacing(0);
    QLabel* mdlName = Theme::label(modelRow, QStringLiteral("识别模型"), 1, QStringLiteral("#E4EAF4"));
    mdlName->setFixedWidth(100);
    mdlL->addWidget(mdlName);
    m_modelName = Theme::label(modelRow, QStringLiteral("buffalo_l"), 1, QStringLiteral("#2DDCF0"));
    m_modelName->setFixedWidth(70);
    mdlL->addWidget(m_modelName);
    mdlL->addSpacing(10);
    QPushButton* modelBtn = Theme::button(modelRow, QStringLiteral("切换模型"), QStringLiteral("secondary"),
                                          70, 30, QStringLiteral("#C9D4E4"), 0);
    mdlL->addWidget(modelBtn);
    mdlL->addStretch(1);
    pl->addWidget(modelRow);
    pl->addSpacing(12);

    // ===== 设备信息 =====
    addSection(pl, panel, "icon_nav_settings.png", QStringLiteral("设备信息"));
    pl->addSpacing(4);

    QWidget* devRow = new QWidget(panel);
    devRow->setFixedHeight(22);
    QHBoxLayout* devL = new QHBoxLayout(devRow);
    devL->setContentsMargins(16, 0, 0, 0);
    devL->setSpacing(0);
    QLabel* devName = Theme::label(devRow, QStringLiteral("设备编号"), 1, QStringLiteral("#A0AEC0"));
    devName->setFixedWidth(100);
    devL->addWidget(devName);
    m_deviceNo = Theme::label(devRow, QStringLiteral("-"), 1, QStringLiteral("#E4EAF4"));
    devL->addWidget(m_deviceNo);
    devL->addStretch(1);
    pl->addWidget(devRow);

    QWidget* statusRow = new QWidget(panel);
    statusRow->setFixedHeight(22);
    QHBoxLayout* stL = new QHBoxLayout(statusRow);
    stL->setContentsMargins(16, 0, 0, 0);
    stL->setSpacing(0);
    QLabel* stName = Theme::label(statusRow, QStringLiteral("模型状态"), 1, QStringLiteral("#A0AEC0"));
    stName->setFixedWidth(100);
    stL->addWidget(stName);
    m_modelStatus = Theme::label(statusRow, QStringLiteral("未加载，请检查模型文件"), 1,
                                 QStringLiteral("#FF4D4D"));
    stL->addWidget(m_modelStatus);
    stL->addStretch(1);
    pl->addWidget(statusRow);

    pl->addStretch(1);

    m_tip = Theme::label(panel, QString(), 1, QStringLiteral("#24BE78"), Qt::AlignCenter);
    m_tip->setFixedHeight(16);
    pl->addWidget(m_tip);

    QWidget* saveRow = new QWidget(panel);
    saveRow->setFixedHeight(46);
    QHBoxLayout* saveL = new QHBoxLayout(saveRow);
    saveL->setContentsMargins(0, 0, 0, 0);
    saveL->setSpacing(0);
    saveL->addStretch(1);
    QPushButton* saveBtn = Theme::button(saveRow, QStringLiteral("保存设置"), QStringLiteral("primary"),
                                         155, 46, QStringLiteral("#06202A"), 0);
    saveL->addWidget(saveBtn);
    saveL->addStretch(1);
    pl->addWidget(saveRow);
    pl->addSpacing(12);

    contentL->addWidget(panel);
    root->addWidget(content, 1);
    root->addSpacing(8);

    connect(m_threshold, &QSlider::valueChanged, this, &SettingPage::onThresholdChanged);
    connect(rotateBtn, &QPushButton::clicked, this, &SettingPage::onRotate);
    connect(modelBtn, &QPushButton::clicked, this, &SettingPage::onSwitchModel);
    connect(saveBtn, &QPushButton::clicked, this, &SettingPage::onSave);
}

SettingPage::~SettingPage() {}

void SettingPage::onActivate()
{
    AppManager& am = AppManager::Instance();
    m_threshold->setValue(am.faceThreshold());
    m_thresholdVal->setText(QStringLiteral("%1%").arg(am.faceThreshold()));
    m_antiSpoof->setChecked(am.antiSpoof());
    m_rotateVal->setText(QStringLiteral("%1°").arg(am.cameraRotate()));
    m_deviceNo->setText(QString::fromStdWString(am.deviceNo()));
    m_modelName->setText(QString::fromStdWString(am.faceModel()));
    RefreshModelStatus();
}

void SettingPage::SetTip(const QString& text, const QString& color)
{
    m_tip->setText(text);
    setLabelColor(m_tip, color);
}

void SettingPage::RefreshModelStatus()
{
    bool ready = FaceEngine::Instance().IsReady();
    if (ready) {
        m_modelStatus->setText(QStringLiteral("已加载 (%1)")
                                   .arg(QString::fromStdWString(FaceEngine::Instance().LoadedModel())));
        setLabelColor(m_modelStatus, QStringLiteral("#10B981"));
    } else {
        m_modelStatus->setText(QStringLiteral("未加载，请检查模型文件"));
        setLabelColor(m_modelStatus, QStringLiteral("#FF4D4D"));
    }
}

void SettingPage::onThresholdChanged(int value)
{
    m_thresholdVal->setText(QStringLiteral("%1%").arg(value));
}

void SettingPage::onRotate()
{
    int r = (AppManager::Instance().cameraRotate() + 90) % 360;
    AppManager::Instance().setCameraRotate(r);
    CameraCapture::Instance().SetRotate(r);
    m_rotateVal->setText(QStringLiteral("%1°").arg(r));
}

void SettingPage::onSwitchModel()
{
    AppManager& am = AppManager::Instance();
    const wstring next = (am.faceModel() == L"buffalo_s") ? L"buffalo_l" : L"buffalo_s";
    am.setFaceModel(next);
    m_modelName->setText(QString::fromStdWString(next));
    SetTip(QStringLiteral("模型已选择，点击“保存设置”后生效"), QStringLiteral("#6EEAF5"));
}

void SettingPage::onSave()
{
    AppManager& am = AppManager::Instance();
    am.setFaceThreshold(m_threshold->value());
    am.setAntiSpoof(m_antiSpoof->isChecked());
    am.SaveConfig();

    // 模型变更时重新加载（旧模型继续比对到新模型就绪）
    if (FaceEngine::Instance().LoadedModel() != am.faceModel()) {
        if (FaceEngine::Instance().Reload(am.faceModel())) {
            m_modelStatus->setText(QStringLiteral("已加载 (%1)")
                                       .arg(QString::fromStdWString(am.faceModel())));
            setLabelColor(m_modelStatus, QStringLiteral("#10B981"));
            SetTip(QStringLiteral("设置已保存，模型已切换为 ") + QString::fromStdWString(am.faceModel()),
                   QStringLiteral("#10B981"));
        } else {
            SetTip(QStringLiteral("设置已保存，但模型加载失败，请检查模型文件"), QStringLiteral("#FF4D4D"));
        }
        return;
    }
    SetTip(QStringLiteral("设置已保存"), QStringLiteral("#10B981"));
}
