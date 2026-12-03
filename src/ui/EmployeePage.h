#pragma once
#include "NodeBase.h"
#include "Models.h"
#include <QString>
#include <vector>

class QLineEdit;
class QPushButton;
class QLabel;
class QTableWidget;

// 人员管理 node：对应原 Duilib 的 CNodeEmployee（NodeEmployee.xml）
class EmployeePage : public NodeBase
{
    Q_OBJECT
public:
    explicit EmployeePage(QWidget* parent = nullptr);
    ~EmployeePage() override;

    void onActivate() override;

private slots:
    void onSearch();
    void onAdd();
    void onEditRow(int row);
    void onDeleteRow(int row);

private:
    void Refresh();
    void SetTip(const QString& text, const QString& color);
    void UpdateCount(int total, int filtered);

private:
    QLineEdit*    m_searchEdit = nullptr;
    QLabel*       m_tip = nullptr;
    QLabel*       m_countPrefix = nullptr;
    QLabel*       m_count = nullptr;
    QLabel*       m_countSuffix = nullptr;
    QTableWidget* m_table = nullptr;

    QString               m_searchKeyword;
    std::vector<Employee> m_filteredEmps;
};
