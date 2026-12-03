#include "EnrollPage.h"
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
#include <QComboBox>
#include <QPushButton>
#include <QFileDialog>
#include <QImage>
#include <QPixmap>

namespace {

// NODE_* 在 UNICODE 构建下是 wchar_t*，非 UNICODE 下是 char*，两种都兼容
QString toNodeName(const wchar_t* s) { return QString::fromWCharArray(s); }
QString toNodeName(const char* s) { return QString::fromLatin1(s); }

void scopedPanel(QWidget* widget, const char* objectName, const char* imageFile)
{
    widget->setObjectName(QString::fromLatin1(objectName));
    Theme::panel(widget, imageFile);
    widget->setStyleSheet(QStringLiteral("#%1 { border-image: url(\"%2\") 0 0 0 0 stretch stretch; }")
                              .arg(QString::fromLatin1(objectName), Theme::img(imageFile)));
}

void setThumb(QLabel* label, const QString& path, int size)
{
    QPixmap pix(path);
    label->setPixmap(pix.isNull() ? QPixmap() : pix.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

} // namespace

EnrollPage::EnrollPage(QWidget* parent)
    : NodeBase(parent)
{
    setNodeName(toNodeName(NODE_ENROLL));

    m_tempDir = Util::GetExeDir() + L"\\temp";
    Util::EnsureDir(m_tempDir);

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
    QLabel* title = Theme::label(titleBar, QStringLiteral("人脸录入"), 4, QStringLiteral("#E4EAF4"), Qt::AlignCenter);
    title->setFixedHeight(28);
    titleL->addWidget(title);
    titleL->addStretch(1);
    root->addWidget(titleBar);

    QWidget* content = new QWidget(this);
    QHBoxLayout* contentL = new QHBoxLayout(content);
    contentL->setContentsMargins(10, 10, 10, 10);
    contentL->setSpacing(14);
    root->addWidget(content, 1);

    // ---------- 左：照片采集 ----------
    QWidget* left = new QWidget(content);
    left->setFixedWidth(300);
    scopedPanel(left, "enrollLeftPanel", "panel_form.png");
    QVBoxLayout* leftL = new QVBoxLayout(left);
    leftL->setContentsMargins(0, 6, 0, 8);
    leftL->setSpacing(0);

    QWidget* stageRow = new QWidget(left);
    stageRow->setFixedHeight(220);
    QHBoxLayout* stageL = new QHBoxLayout(stageRow);
    stageL->setContentsMargins(0, 0, 0, 0);
    stageL->setSpacing(0);
    stageL->addStretch(1);
    m_preview = new VideoWidget(stageRow);
    m_preview->setFixedSize(190, 220);
    m_preview->setMirror(true);
    m_preview->setShowFrame(true);
    m_preview->setScanEnabled(true);
    m_preview->setSample(Theme::img("face_sample_female.png"));
    stageL->addWidget(m_preview);
    stageL->addStretch(1);
    leftL->addWidget(stageRow);

    leftL->addSpacing(6);
    m_tip = Theme::label(left, QStringLiteral("正对摄像头，保持光线充足后点击拍照采集"), 3,
                         QStringLiteral("#FFFFFF"), Qt::AlignCenter);
    m_tip->setFixedHeight(20);
    leftL->addWidget(m_tip);

    leftL->addSpacing(6);
    QPushButton* captureBtn = Theme::button(left, QStringLiteral("拍照采集"), QStringLiteral("primary"),
                                            170, 46, QStringLiteral("#06202A"), 0);
    leftL->addWidget(captureBtn, 0, Qt::AlignCenter);
    leftL->addSpacing(8);
    QPushButton* retakeBtn = Theme::button(left, QStringLiteral("重新拍摄"), QStringLiteral("secondary"),
                                           170, 46, QStringLiteral("#C9D4E4"), 0);
    leftL->addWidget(retakeBtn, 0, Qt::AlignCenter);
    leftL->addSpacing(8);
    QPushButton* uploadBtn = Theme::button(left, QStringLiteral("上传照片"), QStringLiteral("secondary"),
                                           170, 46, QStringLiteral("#C9D4E4"), 0);
    leftL->addWidget(uploadBtn, 0, Qt::AlignCenter);

    leftL->addSpacing(8);
    m_sampleCount = Theme::label(left, QStringLiteral("当前员工已录入 0 张样本"), 1,
                                 QStringLiteral("#6B7A94"), Qt::AlignCenter);
    m_sampleCount->setFixedHeight(18);
    leftL->addWidget(m_sampleCount);
    leftL->addStretch(1);

    // ---------- 右：员工信息 ----------
    QWidget* right = new QWidget(content);
    scopedPanel(right, "enrollRightPanel", "panel_form.png");
    QVBoxLayout* rightL = new QVBoxLayout(right);
    rightL->setContentsMargins(0, 6, 0, 8);
    rightL->setSpacing(0);

    QLabel* header = Theme::label(right, QStringLiteral("选择员工并录入人脸"), 3, QStringLiteral("#E4EAF4"));
    header->setFixedHeight(20);
    QHBoxLayout* headerL = new QHBoxLayout;
    headerL->setContentsMargins(14, 0, 0, 0);
    headerL->setSpacing(6);
    QLabel* headerIcon = new QLabel(right);
    headerIcon->setFixedSize(16, 16);
    headerIcon->setPixmap(QPixmap(Theme::img("icon_user.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    headerL->addWidget(headerIcon);
    headerL->addWidget(header);
    headerL->addStretch(1);
    rightL->addLayout(headerL);

    rightL->addSpacing(6);
    QWidget* comboRow = new QWidget(right);
    comboRow->setFixedHeight(26);
    QHBoxLayout* comboL = new QHBoxLayout(comboRow);
    comboL->setContentsMargins(14, 0, 14, 0);
    comboL->setSpacing(0);
    QLabel* comboLabel = Theme::label(comboRow, QStringLiteral("员工"), 1, QStringLiteral("#A0AEC0"));
    comboLabel->setFixedWidth(34);
    comboL->addWidget(comboLabel);
    m_combo = new QComboBox(comboRow);
    m_combo->setFixedHeight(26);
    m_combo->addItem(QStringLiteral("请选择员工"));
    Theme::applyCombo(m_combo);
    comboL->addWidget(m_combo, 1);
    rightL->addWidget(comboRow);

    rightL->addSpacing(6);
    m_nameInfo = addInfoRow(rightL, QStringLiteral("姓名"), "enrollNameRow");
    rightL->addSpacing(4);
    m_deptInfo = addInfoRow(rightL, QStringLiteral("部门"), "enrollDeptRow");
    rightL->addSpacing(4);
    m_positionInfo = addInfoRow(rightL, QStringLiteral("岗位"), "enrollPositionRow");
    rightL->addSpacing(4);
    m_phoneInfo = addInfoRow(rightL, QStringLiteral("手机号"), "enrollPhoneRow");

    // 采集照片预览
    rightL->addSpacing(6);
    QLabel* photoTitle = Theme::label(right, QStringLiteral("采集照片预览"), 1, QStringLiteral("#A0AEC0"));
    photoTitle->setFixedHeight(14);
    photoTitle->setAlignment(Qt::AlignCenter);
    rightL->addWidget(photoTitle);
    rightL->addSpacing(2);
    m_photoPreview = new QLabel(right);
    m_photoPreview->setFixedSize(112, 84);
    m_photoPreview->setAlignment(Qt::AlignCenter);
    m_photoPreview->setStyleSheet(QStringLiteral("QLabel { background: #0A1424; border: 1px solid #1D3450; }"));
    QHBoxLayout* photoL = new QHBoxLayout;
    photoL->setContentsMargins(0, 0, 0, 0);
    photoL->setSpacing(0);
    photoL->addStretch(1);
    photoL->addWidget(m_photoPreview);
    photoL->addStretch(1);
    rightL->addLayout(photoL);

    rightL->addSpacing(6);
    m_sampleLabel = Theme::label(right, QStringLiteral("已采集样本 0 / 10"), 1,
                                 QStringLiteral("#A0AEC0"), Qt::AlignCenter);
    m_sampleLabel->setFixedHeight(16);
    rightL->addWidget(m_sampleLabel);

    // 5 个头像样本格
    rightL->addSpacing(4);
    QWidget* grid = new QWidget(right);
    grid->setFixedHeight(44);
    QHBoxLayout* gridL = new QHBoxLayout(grid);
    gridL->setContentsMargins(0, 3, 0, 3);
    gridL->setSpacing(6);
    gridL->addStretch(1);
    for (int i = 0; i < 5; ++i) {
        QLabel* slot = new QLabel(grid);
        slot->setFixedSize(38, 38);
        slot->setAlignment(Qt::AlignCenter);
        setThumb(slot, Theme::img("avatar_placeholder.png"), 38);
        gridL->addWidget(slot);
        m_sampleSlots.push_back(slot);
    }
    gridL->addStretch(1);
    rightL->addWidget(grid);
    rightL->addStretch(1);

    QPushButton* confirmBtn = Theme::button(right, QStringLiteral("确认录入"), QStringLiteral("primary"),
                                            160, 46, QStringLiteral("#06202A"), 0);
    QPushButton* cancelBtn = Theme::button(right, QStringLiteral("取消"), QStringLiteral("secondary"),
                                           120, 46, QStringLiteral("#C9D4E4"), 0);
    QWidget* actionRow = new QWidget(right);
    actionRow->setFixedHeight(46);
    QHBoxLayout* actionL = new QHBoxLayout(actionRow);
    actionL->setContentsMargins(0, 0, 0, 0);
    actionL->setSpacing(10);
    actionL->addStretch(1);
    actionL->addWidget(confirmBtn);
    actionL->addWidget(cancelBtn);
    actionL->addStretch(1);
    rightL->addWidget(actionRow);

    contentL->addWidget(left);
    contentL->addWidget(right, 1);

    connect(captureBtn, &QPushButton::clicked, this, &EnrollPage::onCapture);
    connect(retakeBtn, &QPushButton::clicked, this, &EnrollPage::onRetake);
    connect(uploadBtn, &QPushButton::clicked, this, &EnrollPage::onUpload);
    connect(confirmBtn, &QPushButton::clicked, this, &EnrollPage::onConfirm);
    connect(cancelBtn, &QPushButton::clicked, this, &EnrollPage::onCancel);
    connect(m_combo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &EnrollPage::onEmployeeSelected);
}

EnrollPage::~EnrollPage() {}

QLabel* EnrollPage::addInfoRow(QVBoxLayout* layout, const QString& labelText, const char* objectName)
{
    QWidget* row = new QWidget(this);
    row->setObjectName(QString::fromLatin1(objectName));
    row->setFixedHeight(36);
    QHBoxLayout* hl = new QHBoxLayout(row);
    hl->setContentsMargins(14, 0, 14, 0);
    hl->setSpacing(0);
    QLabel* name = Theme::label(row, labelText, 1, QStringLiteral("#A0AEC0"));
    name->setFixedWidth(34);
    hl->addWidget(name);
    QLabel* field = Theme::infoField(row, QStringLiteral("-"));
    field->setFixedHeight(36);
    hl->addWidget(field, 1);
    layout->addWidget(row);
    return field;
}

void EnrollPage::onActivate()
{
    setActive(true);
    LoadEmployees();
    m_liveMode = true;
    m_preview->setLive(true);
    m_preview->setScanEnabled(true);
    if (!CameraCapture::Instance().IsRunning()) {
        CameraCapture::Instance().Start();
        SetTip(QStringLiteral("正在启动摄像头，请稍候..."), "#FF9F43");
    } else {
        SetTip(QStringLiteral("请将面部对准摄像头，点击拍照采集"), "#9CA3AF");
    }
    RefreshSampleCount();
    RefreshSampleGrid();
}

void EnrollPage::onDeactivate()
{
    setActive(false);
    m_liveMode = false;
    m_preview->setLive(false);      // 切走页面停止取帧/动画
    m_preview->setScanEnabled(false);
}

void EnrollPage::SetTip(const QString& text, const char* color)
{
    if (!m_tip) return;
    m_tip->setText(text);
    m_tip->setStyleSheet(QStringLiteral("QLabel { color: %1; }").arg(QString::fromLatin1(color)));
}

void EnrollPage::onCapture()
{
    if (!CameraCapture::Instance().IsRunning()) {
        CameraCapture::Instance().Start();
        SetTip(QStringLiteral("摄像头启动中，请稍后再试"), "#FF9F43");
        return;
    }
    vector<unsigned char> bgra;
    int w = 0, h = 0;
    if (!CameraCapture::Instance().GetBGRA(bgra, w, h) || w <= 0 || h <= 0) {
        SetTip(QStringLiteral("摄像头未就绪，请稍后再试"), "#FF9F43");
        return;
    }

    std::wstring path = m_tempDir + L"\\capture_" + Util::NewGuid() + L".bmp";
    // GetBGRA 为 top-down BGRA，与 QImage::Format_ARGB32 内存序一致
    QImage image(bgra.data(), w, h, QImage::Format_ARGB32);
    if (!image.save(QString::fromStdWString(path), "BMP")) {
        SetTip(QStringLiteral("保存照片失败"), "#FF4D4D");
        return;
    }

    m_currentImage = path;
    m_sampleImages.push_back(path);
    m_liveMode = false;
    m_preview->setLive(false);
    ShowImage(path);
    OnSaveSample();
}

void EnrollPage::onRetake()
{
    m_liveMode = true;
    m_currentImage.clear();
    m_currentEmbed.clear();
    m_hasSample = false;
    m_preview->setLive(true);
    m_preview->setSample(QString());
    m_photoPreview->clear();
    SetTip(QStringLiteral("请将面部对准摄像头，点击拍照采集"), "#9CA3AF");
}

void EnrollPage::onUpload()
{
    QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择照片"), QString(),
                                                QStringLiteral("图片文件 (*.jpg *.jpeg *.png *.bmp);;所有文件 (*.*)"));
    if (path.isEmpty()) return;

    m_currentImage = path.toStdWString();
    m_sampleImages.push_back(m_currentImage);
    m_liveMode = false;
    m_preview->setLive(false);
    ShowImage(m_currentImage);
    OnSaveSample();
}

void EnrollPage::ShowImage(const std::wstring& path)
{
    QString qpath = QString::fromStdWString(path);
    m_preview->setSample(qpath);
    QPixmap pix(qpath);
    if (pix.isNull()) {
        m_photoPreview->clear();
    } else {
        m_photoPreview->setPixmap(pix.scaled(112, 84, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void EnrollPage::OnSaveSample()
{
    if (m_currentImage.empty()) return;
    std::wstring err;
    std::vector<float> emb;
    if (!FaceEngine::Instance().EmbedFromFile(m_currentImage, emb, err)) {
        SetTip(QString::fromStdWString(err), "#FF4D4D");
        return;
    }
    m_currentEmbed = emb;
    m_hasSample = true;
    SetTip(QStringLiteral("特征提取成功（%1 维），请填写信息后确认录入").arg((int)emb.size()), "#10B981");
    RefreshSampleGrid();
}

void EnrollPage::onConfirm()
{
    if (!m_hasSelected) {
        SetTip(QStringLiteral("请先在下拉框中选择员工"), "#FF4D4D");
        return;
    }
    if (!m_hasSample) {
        SetTip(QStringLiteral("请先拍照或上传照片采集人脸"), "#FF4D4D");
        return;
    }
    if (!Database::Instance().SaveFaceSample(m_empNo, m_currentEmbed)) {
        SetTip(QStringLiteral("人脸保存失败"), "#FF4D4D");
        return;
    }

    QString name = QString::fromStdWString(m_selectedEmp.name);
    SetTip(QStringLiteral("%1 人脸录入成功").arg(name.isEmpty() ? QString::fromStdWString(m_empNo) : name), "#10B981");
    RefreshSampleCount();
    RefreshSampleGrid();
    onCancel();
}

void EnrollPage::onCancel()
{
    m_currentImage.clear();
    m_currentEmbed.clear();
    m_hasSample = false;
    m_liveMode = true;
    m_hasSelected = false;
    m_selectedEmp = Employee();
    m_empNo.clear();
    m_sampleImages.clear();
    m_preview->setLive(true);
    m_preview->setSample(QString());
    m_photoPreview->clear();
    m_combo->setCurrentIndex(0);
    clearSelectionInfo();
    RefreshSampleCount();
    RefreshSampleGrid();
}

void EnrollPage::clearSelectionInfo()
{
    m_nameInfo->setText(QStringLiteral("-"));
    m_deptInfo->setText(QStringLiteral("-"));
    m_positionInfo->setText(QStringLiteral("-"));
    m_phoneInfo->setText(QStringLiteral("-"));
}

void EnrollPage::LoadEmployees()
{
    m_employees = Database::Instance().GetAllEmployees();
    m_combo->clear();
    m_combo->addItem(QStringLiteral("请选择员工"));
    for (const Employee& e : m_employees) {
        m_combo->addItem(QStringLiteral("%1 (%2)")
                             .arg(QString::fromStdWString(e.name), QString::fromStdWString(e.emp_no)));
    }
    m_combo->setCurrentIndex(0);
    m_hasSelected = false;
    if (m_employees.empty()) {
        SetTip(QStringLiteral("暂无员工，请先在“人员管理”中添加人员"), "#FF9F43");
    }
}

void EnrollPage::onEmployeeSelected(int index)
{
    if (index <= 0 || index > (int)m_employees.size()) {
        m_hasSelected = false;
        m_selectedEmp = Employee();
        m_empNo.clear();
        clearSelectionInfo();
        RefreshSampleCount();
        return;
    }
    m_selectedEmp = m_employees[index - 1];
    m_empNo = m_selectedEmp.emp_no;
    m_hasSelected = true;

    m_nameInfo->setText(m_selectedEmp.name.empty() ? QStringLiteral("-") : QString::fromStdWString(m_selectedEmp.name));
    m_deptInfo->setText(m_selectedEmp.dept.empty() ? QStringLiteral("-") : QString::fromStdWString(m_selectedEmp.dept));
    m_positionInfo->setText(m_selectedEmp.position.empty() ? QStringLiteral("-") : QString::fromStdWString(m_selectedEmp.position));
    m_phoneInfo->setText(m_selectedEmp.phone.empty() ? QStringLiteral("-") : QString::fromStdWString(m_selectedEmp.phone));
    RefreshSampleCount();
}

void EnrollPage::RefreshSampleCount()
{
    int total = m_hasSelected ? Database::Instance().GetSampleCount(m_empNo) : 0;
    m_sampleCount->setText(QStringLiteral("当前员工已录入 %1 张样本").arg(total));
    m_sampleLabel->setText(QStringLiteral("已采集样本 %1 / 10").arg((int)m_sampleImages.size()));
}

void EnrollPage::RefreshSampleGrid()
{
    for (int i = 0; i < (int)m_sampleSlots.size(); ++i) {
        if (i < (int)m_sampleImages.size()) {
            setThumb(m_sampleSlots[i], QString::fromStdWString(m_sampleImages[i]), 38);
        } else {
            setThumb(m_sampleSlots[i], Theme::img("avatar_placeholder.png"), 38);
        }
    }
}
