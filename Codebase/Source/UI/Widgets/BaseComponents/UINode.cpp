#include "pch.h"
#include "UINode.h"

void UINode::setParent(UINode* node)
{
	m_parent = node;
}

UINode* UINode::getParent() const
{
	return m_parent;
}

D2D1::Matrix3x2F UINode::getHierarchyMatrix() const
{
	const UINode* parent = getParent();
	if (parent) {
		return UITransform::getMatrix() * parent->getHierarchyMatrix();
	}
	else {
		return UITransform::getMatrix();
	}
}

bool UINode::addChild(const std::shared_ptr<UINode>& node, bool attachToNodeTree)
{
	if (node.get() == nullptr)
		return false; // empty object
	if (node->getParent() == this)
		return false; // already child
	if (node->getParent())
		node->detachFromParent(); // remove from parent before adding to this node
	node->setParent(this);
	if (attachToNodeTree)
		m_children.push_back(node);
	return true;
}

bool UINode::removeChild(const std::shared_ptr<UINode>& node)
{
	return removeChild(node.get());
}

bool UINode::removeChild(const UINode* node)
{
	size_t idx;
	return findChild(node, idx) && removeChild(idx);
}

bool UINode::removeChild(size_t index)
{
	if (index < m_children.size()) {
		m_children[index]->setParent(nullptr);
		m_children.erase(m_children.begin() + index);
		return true;
	}
	return false;
}

void UINode::detachFromParent()
{
	m_parent->removeChild(this);
}

void UINode::clearChildren()
{
	for (size_t i = 0; i < m_children.size(); i++)
		m_children[i]->setParent(nullptr);
	m_children.clear();
}

const std::vector<std::shared_ptr<UINode>>& UINode::getChildren() const
{
	return m_children;
}

size_t UINode::getChildCount() const
{
	return m_children.size();
}

bool UINode::findChild(const std::shared_ptr<UINode>& node, size_t& idx) const
{
	return findChild(node.get(), idx);
}

bool UINode::findChild(const UINode* node, size_t& idx) const
{
	for (size_t i = 0; i < m_children.size(); i++)
	{
		if (m_children[i].get() == node) {
			idx = i;
			return true;
		}
	}
	return false;
}
