#pragma once
#include "ErrorLogger.h"

class FrustumPlanes
{
private:
	static const int PlaneCount = 6; // frustum contains 6 planes
	// Near, Far, Right, Left, Top, Bottom
	float4 m_planes[PlaneCount];

public:
	DirectX::ContainmentType Contains(const DirectX::BoundingBox& boundingBox) const;
	DirectX::ContainmentType Contains(const DirectX::BoundingFrustum& boundingFrustum) const;
	DirectX::ContainmentType Contains(const DirectX::BoundingOrientedBox& boundingOrientedBox) const;
	DirectX::ContainmentType Contains(const DirectX::BoundingSphere& boundingSphere) const;
	void Transform(const float4x4& matrix);

	FrustumPlanes(const DirectX::BoundingFrustum& frustum);
	FrustumPlanes();
};

/*
Container for template data.
Holds bounding box corresponding to element.
Used by BaseNode.
*/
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

enum class CullResult {
	None,			// Do nothing (disjoint)
	CullDeeper,		// Cull deeper into nodes (intersects, expandable)
	Insert,			// insert all elements (contains)
	CullElements	// cull each element (intersects, non-expandable)
};

/*
Base class for a node in a culling tree.
Is an abstract class, use QuadNode or OctNode that defines the specific behavior.
*/
template <typename Element> class BaseNode
{
protected:
	size_t m_layerMax = 0; // 
	size_t m_layer = 0; // nodes layer index
	size_t m_capacity = 2; // node capacity, splits node if exceeded
	DirectX::BoundingBox m_boundingBox = DirectX::BoundingBox(float3(0.f), float3(0.f));
	std::vector<std::shared_ptr<BaseNode<Element>>> m_branches; // sub nodes

	std::vector<std::shared_ptr<ElementBB<Element>>> m_elements;

	// --- Private Functions ---
	CullResult getCullResult(DirectX::ContainmentType intersectionState);

	/* Defines the split behavior */
	virtual void _split() = 0;

public:
	/* Returns true if node has exceeded its element capacity */
	bool isExpanded() const;
	/* Returns number of elements in this node */
	size_t getElementCount() const;
	size_t getLayerMax() const;
	size_t getLayerIndex() const;
	size_t getCapacity() const;
	DirectX::BoundingBox getBoundingBox() const;
	std::vector<std::shared_ptr<BaseNode<Element>>>& getBranches();
	/* Recursivly counts number of nodes */
	size_t getNodeCount() const;

	/* Split node to sub nodes */
	void split();
	/* Add element reference to list if inside nodes bounding box. Recursivly adds to branches. */
	bool add(const std::shared_ptr<ElementBB<Element>>& elementBB);
	/* Remove element reference form list. Recursivly removes from branches. */
	bool remove(const std::shared_ptr<ElementBB<Element>>& elementBB);

	size_t cullElements(const DirectX::BoundingFrustum& frustum, std::vector<Element*>& elements);
	size_t cullElements(const FrustumPlanes& frustum, std::vector<Element*>& elements);
	size_t cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& elements);
	size_t cullElements(const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& elements);
	size_t cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& elements);
	size_t cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& elements);

	/* Clears all branches and elements but keeps node setup */
	void reset();

	void initialize(DirectX::BoundingBox bb, size_t layerMax, size_t layer, size_t nodeCapacity, size_t reserve);

	BaseNode();
	virtual ~BaseNode();
};

/*
A type of BaseNode.
Defines a quadtree node.
*/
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

		static const float3 edges[4] =
		{
			float3(-1, 0, -1),
			float3(1, 0, -1),
			float3(-1, 0, 1),
			float3(1, 0, 1),
		};
		BaseNode<Element>::m_branches.resize(4);
		for (size_t i = 0; i < BaseNode<Element>::m_branches.size(); i++)
		{
			DirectX::BoundingBox bb(center + halfExtents * edges[i], halfExtents);
			BaseNode<Element>::m_branches[i] = std::make_shared<QuadNode>();
			BaseNode<Element>::m_branches[i]->initialize(
				bb, BaseNode<Element>::m_layerMax, layer, BaseNode<Element>::m_capacity, cap);
		}
	}

public:
	QuadNode() : BaseNode<Element>() {}
};

/*
A type of BaseNode.
Defines a octree node.
*/
template <typename Element> class OctNode : public BaseNode<Element>
{
private:
	void _split() override
	{
		float3 center = BaseNode<Element>::m_boundingBox.Center;
		float3 halfExtents = float3(BaseNode<Element>::m_boundingBox.Extents) / 2.0f;
		size_t cap = (size_t)ceil((float)BaseNode<Element>::m_elements.capacity() / 8);
		static const float3 edges[8] =
		{
			float3(-1, -1, -1),
			float3(-1, 1, -1),
			float3(-1, -1, 1),
			float3(-1, 1, 1),
			float3(1, -1, -1),
			float3(1, 1, -1),
			float3(1, -1, 1),
			float3(1, 1, 1),
		};
		BaseNode<Element>::m_branches.resize(8);
		for (size_t i = 0; i < BaseNode<Element>::m_branches.size(); i++)
		{
			DirectX::BoundingBox bb(center + halfExtents * edges[i], halfExtents);
			BaseNode<Element>::m_branches[i] = std::make_shared<OctNode>();
			BaseNode<Element>::m_branches[i]->initialize(bb, BaseNode<Element>::m_layerMax,
				BaseNode<Element>::m_layer + 1, BaseNode<Element>::m_capacity, cap);
		}
	}

public:
	OctNode() : BaseNode<Element>() {}
};

/*
Base class for a tree.
Is abstract, use Quadtree or Octree to instantiate.
*/
template <typename Element, typename Node> class CullingTree
{
protected:
	Node m_node;

	std::vector<std::shared_ptr<ElementBB<Element>>> m_treeElements;
	std::recursive_mutex m_threadLock; // cullElement methods are thread safe

	/* Clears fetching memory */
	void resetFetchState();

public:
	Node& getBaseNode();
	size_t size() const;

	/*
	Appends element to list if inside tree structure.
	May force expand tree structure if added element is outside tree.
	Returns true if added to list, false otherwise.
	*/
	bool add(const DirectX::BoundingBox& bb, const Element& element, bool forceExpand = true);
	/* Removes an element equivalent to the input parameter */
	bool remove(const Element& element);
	/* Remove specific index from list and tree */
	void remove(size_t idx);
	/*
	Removes specific element and adds it again with a updated bounding box.
	May force expand tree structure if updated element is outside tree structure
	*/
	bool updateElement(size_t idx, const DirectX::BoundingBox& bb, bool forceExpand);
	bool updateElement(const Element& element, const DirectX::BoundingBox& bb, bool forceExpand);

	/*
	Changes size of the tree structure.
	Removes and adds all elements in the tree structure.
	*/
	void changeBoundingBox(const DirectX::BoundingBox& bb);

	size_t cullElements(const DirectX::BoundingFrustum& frustum, std::vector<Element*>& list);
	size_t cullElements(const FrustumPlanes& frustum, std::vector<Element*>& list);
	size_t cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& list);
	size_t cullElements(const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& list);
	size_t cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& list);
	size_t cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& list);

	void initialize(DirectX::BoundingBox bb, size_t layerMax, size_t nodeCapacity, size_t reserve = 0);
	/* Clears element list and tree content but keeps base node */
	void reset();
	/* Clear element list and tree structure */
	void clear();
	/* Reserve number of elements in list */
	void reserve(size_t size);

	Element& operator[](const size_t& index);
	const Element& operator[](const size_t& index) const;

	CullingTree(DirectX::BoundingBox bb = DirectX::BoundingBox(), size_t layerMax = 1, size_t splitThreshold = 2);
	virtual ~CullingTree();
};

/*
Quadtree structure.
Each node splits into 4 sub-nodes on the X and Z axis.
*/
template <typename Element> class Quadtree : public CullingTree<Element, QuadNode<Element>>
{
public:
	Quadtree() : CullingTree<Element, QuadNode<Element>>() {}
};

/*
Octree structure.
Each node splits into 8 sub-nodes on all axises.
*/
template <typename Element> class Octree : public CullingTree<Element, OctNode<Element>>
{
public:
	Octree() : CullingTree<Element, OctNode<Element>>() {}
};

template <typename Element>
inline CullResult BaseNode<Element>::getCullResult(
	DirectX::ContainmentType intersectionState)
{
	switch (intersectionState)
	{
	case DirectX::ContainmentType::CONTAINS:
		return CullResult::Insert;
	case DirectX::ContainmentType::INTERSECTS:
		if (isExpanded())
			return CullResult::CullDeeper;
		else
			return CullResult::CullElements;
	case DirectX::ContainmentType::DISJOINT:
		return CullResult::None;
	default:
		return CullResult::None;
	}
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

template <typename Element> inline size_t BaseNode<Element>::getCapacity() const
{
	return m_capacity;
}

template <typename Element> inline DirectX::BoundingBox BaseNode<Element>::getBoundingBox() const
{
	return m_boundingBox;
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
		if (!isExpanded() && m_layer < m_layerMax && m_elements.size() >= m_capacity)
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
		if (m_elements[i] == elementBB)
		{
			// remove
			m_elements.erase(m_elements.begin() + i);
			// check capacity
			if (isExpanded() && m_elements.size() < m_capacity) {
				m_branches.clear(); // remove sub branches
			}
			// remove from children
			for (size_t j = 0; j < m_branches.size(); j++)
				m_branches[j]->remove(elementBB);
			return true;
		}
	}
	return false;
}

template <typename Element>
inline size_t BaseNode<Element>::cullElements(
	const DirectX::BoundingFrustum& frustum, std::vector<Element*>& elements)
{
	size_t count = 1;
	DirectX::ContainmentType cType = frustum.Contains(m_boundingBox);
	CullResult cullResult = getCullResult(cType);
	switch (cullResult)
	{
	case CullResult::CullDeeper:
		for (size_t i = 0; i < m_branches.size(); i++)
			count += m_branches[i]->cullElements(frustum, elements);
		break;
	case CullResult::Insert:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			if (!m_elements[i]->m_fetched)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	case CullResult::CullElements:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			bool intersected = frustum.Contains(m_elements[i]->m_boundingBox);
			if (!m_elements[i]->m_fetched && intersected)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	}
	return count;
}

template <typename Element>
inline size_t BaseNode<Element>::cullElements(
	const FrustumPlanes& frustum, std::vector<Element*>& elements)
{
	size_t count = 1;
	DirectX::ContainmentType cType = frustum.Contains(m_boundingBox);
	CullResult cullResult = getCullResult(cType);
	switch (cullResult)
	{
	case CullResult::CullDeeper:
		for (size_t i = 0; i < m_branches.size(); i++)
			count += m_branches[i]->cullElements(frustum, elements);
		break;
	case CullResult::Insert:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			if (!m_elements[i]->m_fetched)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	case CullResult::CullElements:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			bool intersected = frustum.Contains(m_elements[i]->m_boundingBox);
			if (!m_elements[i]->m_fetched && intersected)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	}
	return count;
}

template <typename Element>
inline size_t BaseNode<Element>::cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& elements)
{
	size_t count = 1;
	DirectX::ContainmentType cType = bb.Contains(m_boundingBox);
	CullResult cullResult = getCullResult(cType);
	switch (cullResult)
	{
	case CullResult::CullDeeper:
		for (size_t i = 0; i < m_branches.size(); i++)
			count += m_branches[i]->cullElements(bb, elements);
		break;
	case CullResult::Insert:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			if (!m_elements[i]->m_fetched)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	case CullResult::CullElements:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			bool intersected = bb.Contains(m_elements[i]->m_boundingBox);
			if (!m_elements[i]->m_fetched && intersected)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	}
	return count;
}

template <typename Element>
inline size_t BaseNode<Element>::cullElements(
	const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& elements)
{
	size_t count = 1;
	DirectX::ContainmentType cType = obb.Contains(m_boundingBox);
	CullResult cullResult = getCullResult(cType);
	switch (cullResult)
	{
	case CullResult::CullDeeper:
		for (size_t i = 0; i < m_branches.size(); i++)
			count += m_branches[i]->cullElements(obb, elements);
		break;
	case CullResult::Insert:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			if (!m_elements[i]->m_fetched)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	case CullResult::CullElements:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			bool intersected = obb.Contains(m_elements[i]->m_boundingBox);
			if (!m_elements[i]->m_fetched && intersected)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	}
	return count;
}

template <typename Element>
inline size_t BaseNode<Element>::cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& elements)
{
	size_t count = 1;
	float distance = 0;
	DirectX::ContainmentType cType = m_boundingBox.Intersects(ray_point, ray_direction, distance)
		? DirectX::ContainmentType::INTERSECTS
		: DirectX::ContainmentType::DISJOINT;
	CullResult cullResult = getCullResult(cType);
	switch (cullResult)
	{
	case CullResult::CullDeeper:
		for (size_t i = 0; i < m_branches.size(); i++)
			count += m_branches[i]->cullElements(ray_point, ray_direction, elements);
		break;
	case CullResult::Insert:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			if (!m_elements[i]->m_fetched)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	case CullResult::CullElements:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			bool intersected = m_elements[i]->m_boundingBox.Intersects(ray_point, ray_direction, distance);
			if (!m_elements[i]->m_fetched && intersected)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	}
	return count;
}

template <typename Element>
inline size_t BaseNode<Element>::cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& elements)
{
	size_t count = 1;
	if (ray_distance < 1e-21)
		return 0;
	float bbRayDistance = 0;
	DirectX::ContainmentType cType = (m_boundingBox.Contains(ray_point) || (m_boundingBox.Intersects(ray_point, ray_direction, bbRayDistance) && bbRayDistance <= ray_distance))
		? DirectX::ContainmentType::INTERSECTS
		: DirectX::ContainmentType::DISJOINT;

	CullResult cullResult = getCullResult(cType);
	switch (cullResult)
	{
	case CullResult::CullDeeper:
		for (size_t i = 0; i < m_branches.size(); i++)
			count += m_branches[i]->cullElements(ray_point, ray_direction, ray_distance, elements);
		break;
	case CullResult::Insert:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			if (!m_elements[i]->m_fetched)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	case CullResult::CullElements:
		for (size_t i = 0; i < m_elements.size(); i++)
		{
			bool intersected = (m_elements[i]->m_boundingBox.Contains(ray_point) || (m_elements[i]->m_boundingBox.Intersects(ray_point, ray_direction, bbRayDistance) && bbRayDistance <= ray_distance));
			if (!m_elements[i]->m_fetched && intersected)
			{
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
		break;
	}
	return count;
}

template <typename Element> inline void BaseNode<Element>::reset()
{
	m_branches.clear();
	m_elements.clear();
}

template <typename Element>
inline void BaseNode<Element>::initialize(DirectX::BoundingBox bb, size_t layerMax, size_t layer, size_t nodeCapacity, size_t reserve)
{
	reset();
	m_boundingBox = bb;
	m_layerMax = layerMax;
	m_layer = layer;
	m_capacity = nodeCapacity;
	m_elements.reserve(reserve);
}

template<typename Element>
inline std::vector<std::shared_ptr<BaseNode<Element>>>& BaseNode<Element>::getBranches()
{
	return m_branches;
}

template<typename Element>
inline size_t BaseNode<Element>::getNodeCount() const
{
	size_t count = 1;
	for (size_t i = 0; i < m_branches.size(); i++)
		count += m_branches[i]->getNodeCount();
	return count;
}

template <typename Element> inline BaseNode<Element>::~BaseNode() {}

template <typename Element> inline BaseNode<Element>::BaseNode() {}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::resetFetchState()
{
	for (size_t i = 0; i < m_treeElements.size(); i++)
		m_treeElements[i]->m_fetched = false;
}

template <typename Element, typename Node> inline size_t CullingTree<Element, Node>::size() const
{
	return m_treeElements.size();
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::add(const DirectX::BoundingBox& bb, const Element& element, bool forceExpand)
{
	m_threadLock.lock();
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
	m_treeElements.push_back(part); // add to list
	m_threadLock.unlock();
	return anyHit;
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::remove(const Element& element)
{
	m_threadLock.lock();
	size_t idx = 0;
	bool foundIdx = false;
	for (size_t i = 0; i < m_treeElements.size(); i++)
	{
		if (m_treeElements[i]->m_element == element)
		{
			idx = i;
			foundIdx = true;
			break;
		}
	}
	m_threadLock.unlock();
	if (foundIdx) {
		remove(idx);
	}
	return foundIdx;
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::remove(size_t idx)
{
	m_threadLock.lock();
	m_node.remove(m_treeElements[idx]);			// remove from children
	m_treeElements.erase(m_treeElements.begin() + idx); // remove
	m_threadLock.unlock();
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::updateElement(size_t idx, const DirectX::BoundingBox& bb, bool forceExpand)
{
	m_threadLock.lock();
	if (idx >= m_treeElements.size())
		return false; // out of limits
	DirectX::BoundingBox elementBB = m_treeElements[idx]->m_boundingBox;
	bool equal = (float3(elementBB.Center) == bb.Center && float3(elementBB.Extents) == bb.Extents);
	bool updated = false;
	if (!equal)
	{
		m_treeElements[idx]->m_boundingBox = bb; // overwrite bounding box

		// expand bounding box if desired and necessary
		bool expanded = false;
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
				expanded = true;
				updated = true;
			}
		}
		if (!expanded) {
			// clear it from tree
			m_node.remove(m_treeElements[idx]);

			// insert into tree
			bool anyHit = m_node.add(m_treeElements[idx]);
			updated = anyHit;
		}
	}
	else
		updated = true; // no update required
	m_threadLock.unlock();
	return updated;
}

template<typename Element, typename Node>
inline bool CullingTree<Element, Node>::updateElement(const Element& element, const DirectX::BoundingBox& bb, bool forceExpand)
{
	m_threadLock.lock();
	size_t idx = 0;
	bool foundIdx = false;
	for (size_t i = 0; i < m_treeElements.size(); i++)
	{
		if (m_treeElements[i]->m_element == element)
		{
			foundIdx = true;
			idx = i;
			break;
		}
	}
	m_threadLock.unlock();
	if (foundIdx) {
		return updateElement(idx, bb, forceExpand);
	}
	return false;
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::changeBoundingBox(const DirectX::BoundingBox& bb)
{
	m_threadLock.lock();
	m_node.initialize(bb, m_node.getLayerMax(), m_node.getLayerIndex(), m_node.getCapacity(), m_treeElements.size());

	for (size_t i = 0; i < m_treeElements.size(); i++)
		m_node.add(m_treeElements[i]);
	m_threadLock.unlock();
}

template <typename Element, typename Node>
inline size_t CullingTree<Element, Node>::cullElements(const DirectX::BoundingFrustum& frustum, std::vector<Element*>& list)
{
	m_threadLock.lock();
	list.clear();
	list.reserve(m_treeElements.size());
	size_t count = m_node.cullElements(frustum, list);
	resetFetchState();
	m_threadLock.unlock();
	return count;
}

template <typename Element, typename Node>
inline size_t CullingTree<Element, Node>::cullElements(
	const FrustumPlanes& frustum, std::vector<Element*>& list)
{
	m_threadLock.lock();
	list.clear();
	list.reserve(m_treeElements.size());
	size_t count = m_node.cullElements(frustum, list);
	resetFetchState();
	m_threadLock.unlock();
	return count;
}

template <typename Element, typename Node>
inline size_t CullingTree<Element, Node>::cullElements(const DirectX::BoundingBox& bb, std::vector<Element*>& list)
{
	m_threadLock.lock();
	list.clear();
	list.reserve(m_treeElements.size());
	size_t count = m_node.cullElements(bb, list);
	resetFetchState();
	m_threadLock.unlock();
	return count;
}

template <typename Element, typename Node>
inline size_t CullingTree<Element, Node>::cullElements(const DirectX::BoundingOrientedBox& obb, std::vector<Element*>& list)
{
	m_threadLock.lock();
	list.clear();
	list.reserve(m_treeElements.size());
	size_t count = m_node.cullElements(obb, list);
	resetFetchState();
	m_threadLock.unlock();
	return count;
}

template <typename Element, typename Node>
inline size_t CullingTree<Element, Node>::cullElements(float3 ray_point, float3 ray_direction, std::vector<Element*>& list)
{
	if (ray_direction.LengthSquared() == 0)
		return 0;
	m_threadLock.lock();
	list.clear();
	list.reserve(m_treeElements.size());
	size_t count = m_node.cullElements(ray_point, ray_direction, list);
	resetFetchState();
	m_threadLock.unlock();
	return count;
}

template <typename Element, typename Node>
inline size_t CullingTree<Element, Node>::cullElements(float3 ray_point, float3 ray_direction, float ray_distance, std::vector<Element*>& list)
{
	if (ray_direction.LengthSquared() == 0 || ray_distance == 0)
		return 0; // Invalid ray
	m_threadLock.lock();
	list.clear();
	list.reserve(m_treeElements.size());
	size_t count = m_node.cullElements(ray_point, ray_direction, ray_distance, list);
	resetFetchState();
	m_threadLock.unlock();
	return count;
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::initialize(DirectX::BoundingBox bb, size_t layerMax, size_t nodeCapacity, size_t reserve)
{
	clear();
	m_threadLock.lock();
	m_treeElements.reserve(reserve);
	m_node.initialize(bb, layerMax, 0, nodeCapacity, reserve);
	m_threadLock.unlock();
}

template <typename Element, typename Node>
inline Element& CullingTree<Element, Node>::operator[](const size_t& index)
{
	return m_treeElements[index]->m_element;
}

template <typename Element, typename Node>
inline const Element& CullingTree<Element, Node>::operator[](const size_t& index) const
{
	return m_treeElements[index]->m_element;
}

template <typename Element, typename Node> inline void CullingTree<Element, Node>::reset()
{
	m_threadLock.lock();
	m_treeElements.clear();
	m_node.initialize(m_node.getBoundingBox(), m_node.getLayerMax(), m_node.getLayerIndex(),
		m_node.getCapacity(), 0);
	m_threadLock.unlock();
}

template <typename Element, typename Node> inline void CullingTree<Element, Node>::clear()
{
	m_threadLock.lock();
	m_treeElements.clear();
	m_node = Node();
	m_threadLock.unlock();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::reserve(size_t size)
{
	m_threadLock.lock();
	m_treeElements.reserve(size);
	m_threadLock.unlock();
}

template <typename Element, typename Node>
inline CullingTree<Element, Node>::CullingTree(
	DirectX::BoundingBox bb, size_t layerMax, size_t splitThreshold)
{
	initialize(bb, layerMax, splitThreshold);
}

template <typename Element, typename Node> inline CullingTree<Element, Node>::~CullingTree() {}

template <typename Element, typename Node>
Node& CullingTree<Element, Node>::getBaseNode()
{
	return m_node;
}
