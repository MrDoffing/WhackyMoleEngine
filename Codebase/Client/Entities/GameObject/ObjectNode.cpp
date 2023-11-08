#include "pch.h"
#include "ObjectNode.h"
#include "ObjectRoot.h"

void ObjectNode::setParent(ObjectNode* node)
{
	m_parent = node;
}

void ObjectNode::setRoot(ObjectRoot* root)
{
	m_root = root;
}

void ObjectNode::setNodeName(std::string name)
{
	m_nodeName = name;
}

std::string ObjectNode::getNodeName() const
{
	return m_nodeName;
}

ObjectNode* ObjectNode::getParent() const
{
	return m_parent;
}

ObjectRoot* ObjectNode::getRoot() const
{
	return m_root;
}

float4x4 ObjectNode::getHierarchyMatrix()
{
	ObjectNode* parent = getParent();
	if (parent) {
		return Transformation::getMatrix() * parent->getHierarchyMatrix();
	}
	else {
		return Transformation::getMatrix();
	}
}

float4x4 ObjectNode::getParentHierarchyMatrix()
{
	ObjectNode* parent = getParent();
	if (parent) {
		return parent->getHierarchyMatrix();
	}
	else {
		return float4x4::Identity;
	}
}

bool ObjectNode::addChild(const std::shared_ptr<ObjectNode>& node, bool attachToNodeTree)
{
	if (node.get() == nullptr)
		return false; // empty object
	if (node->getParent() == this)
		return false; // already child
	if (node->getParent())
		node->detachFromParent(); // remove from parent before adding to this node
	node->setParent(this);
	if (getRoot())
		getRoot()->registerNode(node);
	if (attachToNodeTree)
		m_nodes.push_back(node);
	return true;
}

bool ObjectNode::removeChild(const std::shared_ptr<ObjectNode>& node)
{
	return removeChild(node.get());
}

bool ObjectNode::removeChild(const ObjectNode* node)
{
	size_t idx;
	return findChild(node, idx) && removeChild(idx);
}

bool ObjectNode::removeChild(size_t index)
{
	if (index < m_nodes.size()) {
		m_nodes[index]->setParent(nullptr);
		if (getRoot())
			getRoot()->unregisterNode(m_nodes[index]);
		m_nodes.erase(m_nodes.begin() + index);
		return true;
	}
	return false;
}

void ObjectNode::detachFromParent()
{
	m_parent->removeChild(this);
}

void ObjectNode::clearChildren()
{
	for (int i = (int)m_nodes.size() - 1; i >= 0; i--)
		removeChild(i);
}

const std::vector<std::shared_ptr<ObjectNode>>& ObjectNode::getChildren() const
{
	return m_nodes;
}

size_t ObjectNode::getChildCount() const
{
	return m_nodes.size();
}

bool ObjectNode::findChild(const std::shared_ptr<ObjectNode>& node, size_t& idx) const
{
	return findChild(node.get(), idx);
}

bool ObjectNode::findChild(const ObjectNode* node, size_t& idx) const
{
	for (size_t i = 0; i < m_nodes.size(); i++)
	{
		if (m_nodes[i].get() == node) {
			idx = i;
			return true;
		}
	}
	return false;
}

void ObjectNode::imgui_tree(ObjectNode*& selectedNode)
{
	ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_DefaultOpen;
	if (getChildCount() == 0)
		flags |= ImGuiTreeNodeFlags_Leaf;
	if (this == selectedNode)
		flags |= ImGuiTreeNodeFlags_Selected;
	//ImGui::PushID(this);
	bool open = ImGui::TreeNodeEx(this, flags, m_nodeName.c_str());
	if (ImGui::IsItemClicked())
		selectedNode = this;
	//ImGui::PopID();
	if (open) {
		for (size_t i = 0; i < getChildCount(); i++)
			getChildren()[i]->imgui_tree(selectedNode);
		ImGui::TreePop();
	}
}

void ObjectNode::imgui_properties(bool hidePosition, bool hideRotation, bool hideScale)
{
	std::string name = ObjectNode::getNodeName();
	if (ImGui::InputText("Name", &name)) {
		if (name.length() > 0)
			ObjectNode::setNodeName(name);
	}

	Transformation::imgui_properties(hidePosition, hideRotation, hideScale);
}
