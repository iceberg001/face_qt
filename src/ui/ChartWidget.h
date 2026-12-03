#pragma once
#include <QWidget>
#include <QVector>
#include <QStringList>
#include <QMap>

// 自绘图表：复刻原 Duilib CChartUI（折线/柱状）与考勤明细弹窗的 30 天状态柱状图
class ChartWidget : public QWidget
{
    Q_OBJECT
public:
    enum Type { Line, Bar, Status };

    explicit ChartWidget(QWidget* parent = nullptr);

    void setType(Type type);
    void setData(const QVector<double>& a, const QVector<double>& b, const QStringList& labels);
    void setStatusData(const QStringList& days, const QMap<QString, QString>& status);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void paintLineBar(QPainter& p);
    void paintStatus(QPainter& p);

    Type        m_type = Line;
    QVector<double> m_a, m_b;
    QStringList m_labels;
    QStringList m_days;
    QMap<QString, QString> m_status;
};
