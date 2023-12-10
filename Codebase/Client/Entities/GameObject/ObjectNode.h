#pragma once
#include "Transformation.h"

class ObjectRoot;

class ObjectNode : public Transformation {
private:
	std::string m_nodeName = "Node";
	ObjectNode* m_parent = nullptr;
	ObjectRoot* m_root = nullptr;
	std::vector<std::shared_ptr<ObjectNode>> m_nodes;

private:
	void setParent(ObjectNode* node);

	virtual void onTransformChange() override {}

protected:
	bool m_isRoot = false;

public:
	void setRoot(ObjectRoot* root);
	void setNodeName(std::string name);
	std::string getNodeName() const;
	ObjectNode* getParent() const;
	ObjectRoot* getRoot() const;
	float4x4 getHierarchyMatrix();
	float4x4 getParentHierarchyMatrix();
	// Returns true if successfully added node as child. 
	// If attachToNodeTree is false the node will not be added to the tree structure.
	bool addChild(const std::shared_ptr<ObjectNode>& node, bool attachToNodeTree = true);
	// Creates node and adds as child
	template<class NODE>
	std::shared_ptr<NODE> createChild();
	// Returns true if successfully removed node
	bool removeChild(const std::shared_ptr<ObjectNode>& node);
	// Returns true if successfully removed node
	bool removeChild(const ObjectNode* node);
	// Returns true if successfully removed node
	bool removeChild(size_t index);
	void detachFromParent();
	void clearChildren();
	const std::vector<std::shared_ptr<ObjectNode>>& getChildren() const;
	size_t getChildCount() const;
	bool findChild(const std::shared_ptr<ObjectNode>& node, size_t& idx) const;
	bool findChild(const ObjectNode* node, size_t& idx) const;

	void imgui_tree(ObjectNode*& selectedNode);
	void imgui_properties(bool hidePosition = false, bool hideRotation = false, bool hideScale = false);

};

template<class NODE>
inline std::shared_ptr<NODE> ObjectNode::createChild()
{
	std::shared_ptr<NODE> node = std::make_shared<NODE>();
	addChild(node);
	return node;
}