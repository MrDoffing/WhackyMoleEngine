#pragma once
#include "_SimpleMath.h"
#include <vector>
#include <limits>
#include "ErrorLogger.h"

template <typename ElementPart> struct ElementBB 
{
	bool m_fetched = false;
	DirectX::BoundingBox m_boundingBox = DirectX::BoundingBox(float3(0.f), float3(0.f));
	ElementPart m_element;
	ElementBB(DirectX::BoundingBox bb, const ElementPart& element)
	{
		m_boundingBox = bb;
		m_element = element;
	}
	ElementBB() {}
};

template <typename Element> class BaseNode 
{
protected:
	size_t m_layerMax;
	size_t m_layer;
	size_t m_splitThreshold;
	DirectX::BoundingBox m_boundingBox = DirectX::BoundingBox(float3(0.f), float3(0.f));
	std::vector<std::shared_ptr<BaseNode<Element>>> m_branches;

	std::vector<std::shared_ptr<ElementBB<Element>>> m_elements;

	// --- Private Functions ---
	bool manageCullIntersection(DirectX::ContainmentType intersectionState, std::vector<Element*>& elements);

	virtual void _split() = 0;

public:
	bool isExpanded() const;
	size_t getElementCount() const;
	size_t getLayerMax() const;
	size_t getLayerIndex() const;
	size_t getSplitThreshold() const;
	DirectX::BoundingBox getBoundingBox() const;
	void getTreeBoundingBoxes(std::vector<DirectX::BoundingBox>& boxes) const;

	void split();
	bool add(const std::shared_ptr<ElementBB<Element>>& elementBB);
	bool remove(const std::shared_ptr<ElementBB<Element>>& elementBB);

	void cullElements(const DirectX::BoundingFrustum& frustum, std::vector<Element*>& elements);
	void cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& elements);
	void cullElements(const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& elements);
	void cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& elements);
	void cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& elements);

	void reset();
	void clear();

	void initilize(DirectX::BoundingBox bb, size_t layerMax, size_t layer, size_t splitThreshold, size_t reserve);

	BaseNode();
	virtual ~BaseNode();
};

template <typename Element> class QuadNode : public BaseNode<Element> 
{
private:
	void _split() override 
	{
		float3 center = BaseNode<Element>::m_boundingBox.Center;
		float3 halfExtents = BaseNode<Element>::m_boundingBox.Extents;
		halfExtents.x /= 2.f;
		halfExtents.z /= 2.f;
		size_t layer = BaseNode<Element>::m_layer + 1;
		size_t cap = ceil((float)BaseNode<Element>::m_elements.capacity() / 4);

		static const float3 edges[4] = {
			float3(0, 0, 0),
			float3(1, 0, 0),
			float3(0, 0, 1),
			float3(1, 0, 1),
		};
		BaseNode<Element>::m_branches.resize(4);
		for (size_t i = 0; i < BaseNode<Element>::m_branches.size(); i++) 
		{
			DirectX::BoundingBox bb(center + halfExtents * (edges[i] * 2 - float3(1.f)), halfExtents);
			BaseNode<Element>::m_branches[i] = std::make_shared<QuadNode>();
			BaseNode<Element>::m_branches[i]->initilize(
				bb, BaseNode<Element>::m_layerMax, layer, BaseNode<Element>::m_splitThreshold, cap);
		}
	}

public:
	QuadNode() : BaseNode<Element>() {}
};

template <typename Element> class OctNode : public BaseNode<Element> 
{
private:
	void _split() override 
	{
		float3 center = BaseNode<Element>::m_boundingBox.Center;
		float3 halfExtents = float3(BaseNode<Element>::m_boundingBox.Extents) / 2.0f;
		size_t cap = (size_t)ceil((float)BaseNode<Element>::m_elements.capacity() / 8);
		static const float3 edges[8] = {
			float3(0, 0, 0),
			float3(0, 1, 0),
			float3(0, 0, 1),
			float3(0, 1, 1),
			float3(1, 0, 0),
			float3(1, 1, 0),
			float3(1, 0, 1),
			float3(1, 1, 1),
		};
		BaseNode<Element>::m_branches.resize(8);
		for (size_t i = 0; i < BaseNode<Element>::m_branches.size(); i++) 
		{
			DirectX::BoundingBox bb(center + halfExtents * (edges[i] * 2 - float3(1.f)), halfExtents);
			BaseNode<Element>::m_branches[i] = std::make_shared<OctNode>();
			BaseNode<Element>::m_branches[i]->initilize(bb, BaseNode<Element>::m_layerMax,
				BaseNode<Element>::m_layer + 1, BaseNode<Element>::m_splitThreshold, cap);
		}
	}

public:
	OctNode() : BaseNode<Element>() {}
};

template <typename Element, typename Node> class CullingTree 
{
protected:
	Node m_node;

	std::vector<std::shared_ptr<ElementBB<Element>>> m_treeElements;

	void resetFetchState();

public:
	void getTreeBoundingBoxes(std::vector<DirectX::BoundingBox>& boxes) const;
	size_t size() const;

	bool add(const DirectX::BoundingBox& bb, const Element& element, bool forceExpand = true);
	bool remove(const Element& element);
	void remove(size_t idx);
	bool updateElement(size_t idx, const DirectX::BoundingBox& bb, bool forceExpand);

	void changeBoundingBox(const DirectX::BoundingBox& bb);

	void cullElements(const DirectX::BoundingFrustum& frustum, std::vector<Element*>& list);
	void cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& list);
	void cullElements(const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& list);
	void cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& list);
	void cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& list);

	void initilize(DirectX::BoundingBox bb, size_t layerMax, size_t splitThreshold, size_t capacity = 0);
	void reset();
	void clear();
	void reserve(size_t size);

	Element& operator[](const size_t& index);

	CullingTree(DirectX::BoundingBox bb = DirectX::BoundingBox(), size_t layerMax = 1, size_t splitThreshold = 2);
	virtual ~CullingTree();
};

template <typename Element> class Quadtree : public CullingTree<Element, QuadNode<Element>> 
{
public:
	Quadtree() : CullingTree<Element, QuadNode<Element>>() {}
};

template <typename Element> class Octree : public CullingTree<Element, OctNode<Element>> 
{
public:
	Octree() : CullingTree<Element, OctNode<Element>>() {}
};

template <typename Element>
inline bool BaseNode<Element>::manageCullIntersection(
	DirectX::ContainmentType intersectionState, std::vector<Element*>& elements)
{
	bool append = false;
	bool cullDeeper = false;
	switch (intersectionState) 
	{
	case DirectX::ContainmentType::CONTAINS:
		append = true;
		break;
	case DirectX::ContainmentType::INTERSECTS:
		if (isExpanded())
			cullDeeper = true;
		else
			append = true;
		break;
	case DirectX::ContainmentType::DISJOINT:
		break;
	}
	if (append) 
	{
		// add all elements to the list
		for (size_t i = 0; i < m_elements.size(); i++) 
		{
			if (!m_elements[i]->m_fetched) 
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
	}
	return cullDeeper;
}

template <typename Element> inline bool BaseNode<Element>::isExpanded() const 
{
	return m_branches.size() > 0;
}

template <typename Element> inline size_t BaseNode<Element>::getElementCount() const 
{
	return m_elements.size();
}

template <typename Element> inline size_t BaseNode<Element>::getLayerMax() const 
{
	return m_layerMax;
}

template <typename Element> inline size_t BaseNode<Element>::getLayerIndex() const 
{
	return m_layer;
}

template <typename Element> inline size_t BaseNode<Element>::getSplitThreshold() const 
{
	return m_splitThreshold;
}

template <typename Element> inline DirectX::BoundingBox BaseNode<Element>::getBoundingBox() const 
{
	return m_boundingBox;
}

template<typename Element>
inline void BaseNode<Element>::getTreeBoundingBoxes(std::vector<DirectX::BoundingBox>& boxes) const
{
	boxes.push_back(m_boundingBox);
	if (isExpanded()) {
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->getTreeBoundingBoxes(boxes);
	}
}

template <typename Element> inline void BaseNode<Element>::split() 
{
	if (!isExpanded()) 
	{
		m_branches.clear();
		_split();

		// add existing elements to children
		for (size_t i = 0; i < m_branches.size(); i++) 
		{
			for (size_t j = 0; j < m_elements.size(); j++)
				m_branches[i]->add(m_elements[j]);
		}
	}
}

template <typename Element>
inline bool BaseNode<Element>::add(const std::shared_ptr<ElementBB<Element>>& elementBB) 
{
	if (m_boundingBox.Contains(elementBB->m_boundingBox) != DirectX::ContainmentType::DISJOINT) 
	{
		// split if to big
		if (!isExpanded() && m_layer < m_layerMax && m_elements.size() >= m_splitThreshold)
			split();
		// add
		m_elements.push_back(elementBB);
		// add for all children
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->add(elementBB);
		return true;
	}
	return false;
}

template <typename Element>
inline bool BaseNode<Element>::remove(const std::shared_ptr<ElementBB<Element>>& elementBB) 
{
	for (size_t i = 0; i < m_elements.size(); i++) 
	{
		if (m_elements[i] == elementBB) {
			// remove
			m_elements.erase(m_elements.begin() + i);
			// remove from children
			for (size_t j = 0; j < m_branches.size(); j++)
				m_branches[j]->remove(elementBB);
			return true;
		}
	}
	return false;
}

template <typename Element>
inline void BaseNode<Element>::cullElements(
	const DirectX::BoundingFrustum& frustum, std::vector<Element*>& elements) 
{
	DirectX::ContainmentType cType = frustum.Contains(m_boundingBox);
	if (manageCullIntersection(cType, elements)) 
	{
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(frustum, elements);
	}
}

template <typename Element>
inline void BaseNode<Element>::cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& elements) 
{
	DirectX::ContainmentType cType = bb.Contains(m_boundingBox);
	if (manageCullIntersection(cType, elements)) 
	{
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(bb, elements);
	}
}

template <typename Element>
inline void BaseNode<Element>::cullElements(
	const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& elements) 
{
	DirectX::ContainmentType cType = obb.Contains(m_boundingBox);
	if (manageCullIntersection(cType, elements)) 
	{
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(obb, elements);
	}
}

template <typename Element>
inline void BaseNode<Element>::cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& elements) 
{
	float distance = 9999999.f;
	DirectX::ContainmentType cType = m_boundingBox.Intersects(ray_point, ray_direction, distance)
		? DirectX::ContainmentType::INTERSECTS
		: DirectX::ContainmentType::DISJOINT;
	if (manageCullIntersection(cType, elements)) 
	{
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(ray_point, ray_direction, elements);
	}
}

template <typename Element>
inline void BaseNode<Element>::cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& elements) 
{
	DirectX::ContainmentType cType = m_boundingBox.Intersects(ray_point, ray_direction, ray_distance)
		? DirectX::ContainmentType::INTERSECTS
		: DirectX::ContainmentType::DISJOINT;
	if (manageCullIntersection(cType, elements)) 
	{
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(ray_point, ray_direction, elements);
	}
}

template <typename Element> inline void BaseNode<Element>::reset() 
{
	m_branches.clear();
	m_elements.clear();
}

template <typename Element> inline void BaseNode<Element>::clear() { reset(); }

template <typename Element>
inline void BaseNode<Element>::initilize(DirectX::BoundingBox bb, size_t layerMax, size_t layer, size_t splitThreshold, size_t reserve) 
{
	clear();
	m_boundingBox = bb;
	m_layerMax = layerMax;
	m_layer = layer;
	m_splitThreshold = splitThreshold;
	m_elements.reserve(reserve);
}

template <typename Element> inline BaseNode<Element>::~BaseNode() {}

template <typename Element> inline BaseNode<Element>::BaseNode() {}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::resetFetchState() 
{
	for (size_t i = 0; i < m_treeElements.size(); i++)
		m_treeElements[i]->m_fetched = false;
}

template<typename Element, typename Node>
inline void CullingTree<Element, Node>::getTreeBoundingBoxes(std::vector<DirectX::BoundingBox>& boxes) const
{
	boxes.clear();
	m_node.getTreeBoundingBoxes(boxes);
}

template <typename Element, typename Node> inline size_t CullingTree<Element, Node>::size() const
{
	return m_treeElements.size();
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::add(const DirectX::BoundingBox& bb, const Element& element, bool forceExpand) 
{
	// expand bounding box if desired and necessary
	if (forceExpand) 
	{
		DirectX::BoundingBox fullBB = m_node.getBoundingBox();
		DirectX::ContainmentType cType = fullBB.Contains(bb);
		if (cType != DirectX::ContainmentType::CONTAINS)
		{
			// expand tree area
			DirectX::BoundingBox expandedBB;
			DirectX::BoundingBox::CreateMerged(expandedBB, m_node.getBoundingBox(), bb);
			changeBoundingBox(expandedBB);
		}
	}
	// create part
	std::shared_ptr<ElementBB<Element>> part = std::make_shared<ElementBB<Element>>(bb, element);
	// insert into tree
	bool anyHit = m_node.add(part);
	if (anyHit)
		m_treeElements.push_back(part); // add to list
	return anyHit;
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::remove(const Element& element) 
{
	for (size_t i = 0; i < m_treeElements.size(); i++) 
	{
		if (m_treeElements[i]->m_element == element) 
		{
			remove(i);
			return true;
		}
	}
	return false;
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::remove(size_t idx) 
{
	m_node.remove(m_treeElements[idx]);			// remove from children
	m_treeElements.erase(m_treeElements.begin() + idx); // remove
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::updateElement(size_t idx, const DirectX::BoundingBox& bb, bool forceExpand) 
{
	DirectX::BoundingBox elementBB = m_treeElements[idx]->m_boundingBox;
	bool equal = (float3(elementBB.Center) == bb.Center && float3(elementBB.Extents) == bb.Extents);
	if (!equal) 
	{
		m_treeElements[idx]->m_boundingBox = bb; // overwrite bounding box

		// expand bounding box if desired and necessary
		if (forceExpand) 
		{
			DirectX::BoundingBox fullBB = m_node.getBoundingBox();
			DirectX::ContainmentType cType = fullBB.Contains(bb);
			if (cType != DirectX::ContainmentType::CONTAINS) 
			{
				// expand tree area
				DirectX::BoundingBox expandedBB;
				DirectX::BoundingBox::CreateMerged(expandedBB, m_node.getBoundingBox(), bb);
				changeBoundingBox(expandedBB);
			}
		}

		// clear it from tree
		m_node.remove(m_treeElements[idx]);

		// insert into tree
		bool anyHit = m_node.add(m_treeElements[idx]);
		if (!anyHit)
			m_treeElements.erase(m_treeElements.begin() + idx); // remove from list
		return anyHit;
	}
	else
	return true; // no update required
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::changeBoundingBox(const DirectX::BoundingBox& bb) 
{
	m_node.initilize(bb, m_node.getLayerMax(), m_node.getLayerIndex(), m_node.getSplitThreshold(), m_treeElements.size());

	for (size_t i = 0; i < m_treeElements.size(); i++) 
	{
		bool inserted = m_node.add(m_treeElements[i]);
		if (!inserted) 
		{
			m_treeElements.erase(m_treeElements.begin() + i);
			i--;
		}
	}
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(const DirectX::BoundingFrustum& frustum, std::vector<Element*>& list) 
{
	list.clear();
	list.reserve(m_treeElements.size());
	m_node.cullElements(frustum, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& list) 
{
	list.clear();
	list.reserve(m_treeElements.size());
	m_node.cullElements(bb, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& list) 
{
	list.clear();
	list.reserve(m_treeElements.size());
	m_node.cullElements(obb, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& list) 
{
	if (ray_direction.LengthSquared() == 0)
		return;
	list.clear();
	list.reserve(m_treeElements.size());
	m_node.cullElements(ray_point, ray_direction, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& list) 
{
	if (ray_direction.LengthSquared() == 0 || ray_distance == 0)
		return; // Invalid ray
	list.clear();
	list.reserve(m_treeElements.size());
	m_node.cullElements(ray_point, ray_direction, ray_distance, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::initilize(DirectX::BoundingBox bb, size_t layerMax, size_t splitThreshold, size_t capacity) 
{
	clear();
	reserve(capacity);
	m_node.initilize(bb, layerMax, 0, splitThreshold, capacity);
}

template <typename Element, typename Node>
inline Element& CullingTree<Element, Node>::operator[](const size_t& index) 
{
	return m_treeElements[index]->m_element;
}

template <typename Element, typename Node> inline void CullingTree<Element, Node>::reset() 
{
	m_treeElements.clear();
	m_node.initilize(m_node.getBoundingBox(), m_node.getLayerMax(), m_node.getLayerIndex(),
		m_node.getSplitThreshold(), 0);
}

template <typename Element, typename Node> inline void CullingTree<Element, Node>::clear() 
{
	m_treeElements.clear();
	m_node = Node();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::reserve(size_t size) 
{
	m_treeElements.reserve(size);
}

template <typename Element, typename Node>
inline CullingTree<Element, Node>::CullingTree(
	DirectX::BoundingBox bb, size_t layerMax, size_t splitThreshold) 
{
	initilize(bb, layerMax, splitThreshold);
}

template <typename Element, typename Node> inline CullingTree<Element, Node>::~CullingTree() {}