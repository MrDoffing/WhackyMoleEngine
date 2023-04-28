#pragma once
#include "UITransform.h"

class UINode : public UITransform {
private:
	UINode* m_parent = nullptr;
	std::vector<std::shared_ptr<UINode>> m_children;

private:
	void setParent(UINode* node);
	const UINode* getParent() const;

public:
	D2D1::Matrix3x2F getHierarchyMatrix() const;
	// Returns true if successfully added node as child
	bool addChild(const std::shared_ptr<UINode>& node);
	// Creates node and adds as child
	template<class NODE>
	std::shared_ptr<NODE> createChild();
	// Returns true if successfully removed node
	bool removeChild(const std::shared_ptr<UINode>& node);
	// Returns true if successfully removed node
	bool removeChild(const UINode* node);
	// Returns true if successfully removed node
	bool removeChild(size_t index);
	void detachFromParent();
	void clearChildren();
	const std::vector<std::shared_ptr<UINode>>& getChildren() const;
	size_t getChildCount() const;
	bool findChild(const std::shared_ptr<UINode>& node, size_t& idx) const;
	bool findChild(const UINode* node, size_t& idx) const;
};

template<class NODE>
inline std::shared_ptr<NODE> UINode::createChild()
{
	std::shared_ptr<NODE> node = std::make_shared<NODE>();
	addChild(node);
	return node;
}
