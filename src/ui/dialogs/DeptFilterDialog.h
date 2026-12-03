#pragma once
#include <QDialog>
#include <QString>
#include <QPoint>
#include <string>
#include <vector>

class QLabel;
class QComboBox;
class QPushButton;
class QMouseEvent;

// 部门筛选弹窗：对应原 Duilib 的 CDeptFilterWnd（DeptFilterWnd.xml）
class DeptFilterDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DeptFilterDialog(QWidget* parent = nullptr);

    void setDeptList(const std::vector<std::wstring>& depts, const std::wstring& current);
    bool isConfirmed() const { return m_confirmed; }
    const std::wstring& dept() const { return m_dept; }

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void onOk();

private:
    void SetTip(const QString& text, const QString& color);

private:
    std::vector<std::wstring> m_depts;
    std::wstring              m_current;
    std::wstring              m_dept;
    bool                      m_confirmed = false;

    QLabel*    m_tip = nullptr;
    QComboBox* m_combo = nullptr;

    bool   m_dragging = false;
    QPoint m_dragPos;
};
