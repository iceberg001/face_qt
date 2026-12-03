#pragma once
#include <QWidget>
#include <QString>

// 与原 Duilib 版本一一对应的 node 组件基类：每个 tab 页签就是一个 Node
class NodeBase : public QWidget
{
    Q_OBJECT
public:
    explicit NodeBase(QWidget* parent = nullptr) : QWidget(parent) {}
    virtual ~NodeBase() {}

    void setNodeName(const QString& name) { m_nodeName = name; }
    QString nodeName() const { return m_nodeName; }

    // tab 切入/切走回调，子类重写刷新数据或启停摄像头/定时器
    virtual void onActivate() {}
    virtual void onDeactivate() {}

    bool isActive() const { return m_active; }

protected:
    void setActive(bool active) { m_active = active; }

private:
    QString m_nodeName;
    bool    m_active = false;
};
