#pragma once
#include "UITransform.h"

class UINode : public UITransform {
private:
	//For general UI functionality
	UINode* m_parent = nullptr;
	std::vector<std::shared_ptr<UINode>> m_children;

	//For controller navigation
	std::shared_ptr<UINode> m_leftNeighbour;
	std::shared_ptr<UINode> m_rightNeighbour;
	std::shared_ptr<UINode> m_upNeighbour;
	std::shared_ptr<UINode> m_downNeighbour;
private:
	void setParent(UINode* node);

public:
	enum Neighbour
	{
		left,
		right,
		up,
		down
	};
	UINode* getParent() const;
	D2D1::Matrix3x2F getHierarchyMatrix() const;
	// Returns true if successfully added node as child. 
	// If attachToNodeTree is false the node will not be added to the tree structure.
	bool addChild(const std::shared_ptr<UINode>& node, bool attachToNodeTree = true);
	// Creates node and adds as child

	virtual const std::shared_ptr<UINode>& getNeighbour(Neighbour neighbour) const;
	virtual bool setNeighbour(Neighbour neighbour, const std::shared_ptr<UINode>& node);
	bool removeNeighbour(Neighbour neighbour);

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
