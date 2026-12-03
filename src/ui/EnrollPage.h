#pragma once
#include "NodeBase.h"
#include "Models.h"
#include <QString>
#include <vector>

class QLabel;
class QComboBox;
class QVBoxLayout;
class VideoWidget;

// 人脸录入 node：拍照/上传采集 + 员工信息登记 + 特征提取入库
class EnrollPage : public NodeBase
{
    Q_OBJECT
public:
    explicit EnrollPage(QWidget* parent = nullptr);
    ~EnrollPage() override;

    void onActivate() override;
    void onDeactivate() override;

private slots:
    void onCapture();
    void onRetake();
    void onUpload();
    void onConfirm();
    void onCancel();
    void onEmployeeSelected(int index);

private:
    void LoadEmployees();
    void OnSaveSample();
    void SetTip(const QString& text, const char* color);
    void RefreshSampleCount();
    void RefreshSampleGrid();
    void ShowImage(const std::wstring& path);
    void clearSelectionInfo();
    QLabel* addInfoRow(QVBoxLayout* layout, const QString& labelText, const char* objectName);

private:
    VideoWidget* m_preview = nullptr;
    QLabel*      m_tip = nullptr;
    QLabel*      m_sampleCount = nullptr;
    QLabel*      m_sampleLabel = nullptr;
    QComboBox*   m_combo = nullptr;
    QLabel*      m_nameInfo = nullptr;
    QLabel*      m_deptInfo = nullptr;
    QLabel*      m_positionInfo = nullptr;
    QLabel*      m_phoneInfo = nullptr;
    QLabel*      m_photoPreview = nullptr;
    std::vector<QLabel*>        m_sampleSlots;
    std::vector<Employee>       m_employees;
    Employee                    m_selectedEmp;
    bool                        m_hasSelected = false;
    std::wstring                m_currentImage;
    std::wstring                m_empNo;
    std::wstring                m_tempDir;
    std::vector<float>          m_currentEmbed;
    std::vector<std::wstring>   m_sampleImages;
    bool                        m_hasSample = false;
    bool                        m_liveMode = false;
};
