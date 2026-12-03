#pragma once
#include <QDialog>
#include <QString>
#include <QPoint>
#include "Models.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QMouseEvent;

// 添加/编辑员工弹窗：对应原 Duilib 的 CEmployeeAddWnd（EmployeeAddWnd.xml）
class EmployeeAddDialog : public QDialog
{
    Q_OBJECT
public:
    explicit EmployeeAddDialog(QWidget* parent = nullptr);

    // 进入编辑模式：预填员工信息，工号只读
    void setEmployee(const Employee& emp);
    bool isConfirmed() const { return m_confirmed; }
    const Employee& employee() const { return m_emp; }

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void onOk();

private:
    void SetTip(const QString& text, const QString& color);

private:
    bool   m_confirmed = false;
    bool   m_editMode = false;
    Employee m_emp;

    QLabel*    m_tip = nullptr;
    QLineEdit* m_empNo = nullptr;
    QLineEdit* m_name = nullptr;
    QLineEdit* m_dept = nullptr;
    QLineEdit* m_position = nullptr;
    QLineEdit* m_phone = nullptr;
    QLabel*    m_titleLabel = nullptr;

    bool   m_dragging = false;
    QPoint m_dragPos;
};
