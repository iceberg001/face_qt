#include "NodeManager.h"
#include "NodeBase.h"

NodeManager& NodeManager::Instance()
{
    static NodeManager inst;
    return inst;
}

void NodeManager::Register(const QString& name, NodeBase* node)
{
    if (!node) return;
    node->setNodeName(name);
    m_nodes.insert(name, node);
}

void NodeManager::SwitchTo(const QString& name)
{
    NodeBase* next = m_nodes.value(name, nullptr);
    if (!next || next == m_current) return;

    if (m_current) m_current->onDeactivate();
    m_current = next;
    m_current->onActivate();
}

void NodeManager::Clear()
{
    m_nodes.clear();
    m_current = nullptr;
}
