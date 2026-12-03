#pragma once
#include <QString>
#include <QMap>

class NodeBase;

// node 组件管理器：注册 / 切换 / 查询当前激活的 node（对应原 CNodeManager）
class NodeManager
{
public:
    static NodeManager& Instance();

    void Register(const QString& name, NodeBase* node);
    void SwitchTo(const QString& name);
    NodeBase* Get(const QString& name) const { return m_nodes.value(name, nullptr); }
    NodeBase* Current() const { return m_current; }
    void Clear();

private:
    NodeManager() {}
    ~NodeManager() {}
    NodeManager(const NodeManager&);
    NodeManager& operator=(const NodeManager&);

    QMap<QString, NodeBase*> m_nodes;
    NodeBase* m_current = nullptr;
};
