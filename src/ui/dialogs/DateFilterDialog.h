#pragma once
#include <QDialog>
#include <QString>
#include <QPoint>
#include <string>

class QLabel;
class QLineEdit;
class QPushButton;
class QMouseEvent;

// 日期筛选弹窗：对应原 Duilib 的 CDateFilterWnd（DateFilterWnd.xml）
class DateFilterDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DateFilterDialog(QWidget* parent = nullptr);

    void setDate(const std::wstring& date);
    bool isConfirmed() const { return m_confirmed; }
    const std::wstring& date() const { return m_date; }

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void onQuickDate(int daysAgo);
    void onToday();
    void onYesterday();
    void onTwoDaysAgo();
    void onOk();

private:
    void SetTip(const QString& text, const QString& color);

private:
    std::wstring m_date;
    bool         m_confirmed = false;

    QLabel*    m_tip = nullptr;
    QLineEdit* m_edit = nullptr;

    bool   m_dragging = false;
    QPoint m_dragPos;
};
