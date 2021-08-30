#pragma once
#include "IntersectionTests.h"
#include <vector>
#include "ErrorLogger.h"

enum BBCollisionState { BB_Inside, BB_Inbetween, BB_Outside };

template <typename Element> struct ElementBB {
	bool m_fetched = false;
	CubeBoundingBox m_boundingBox;
	Element m_element;
	ElementBB(CubeBoundingBox bb, const Element& element) {
		m_boundingBox = bb;
		m_element = element;
	}
	ElementBB() {}
};

template <typename Element> class BaseNode {
protected:
	size_t m_layerMax;
	size_t m_layer;
	size_t m_splitThreshold;
	CubeBoundingBox m_boundingBox;
	vector<shared_ptr<BaseNode<Element>>> m_branches;

	vector<shared_ptr<ElementBB<Element>>> m_elements;

	// void (*_split)(
	//	vector<shared_ptr<BaseNode>>& branches, CubeBoundingBox bb, size_t capacity) = nullptr;

	// --- Private Functions ---
	BBCollisionState boundingBoxInsideFrustum(
		CubeBoundingBox bb, const vector<FrustumPlane>& planes);
	bool manageCullIntersection(BBCollisionState intersectionState, vector<Element*>& elements);

	virtual void _split() = 0;

public:
	bool isExpanded() const;
	size_t getElementCount() const;
	size_t getLayerMax() const;
	size_t getLayerIndex() const;
	size_t getSplitThreshold() const;
	CubeBoundingBox getBoundingBox() const;
	void changeBoundingBox(CubeBoundingBox bb);

	void split();
	bool add(const shared_ptr<ElementBB<Element>>& elementBB);
	bool remove(const shared_ptr<ElementBB<Element>>& elementBB);

	void cullElements(const vector<FrustumPlane>& planes, vector<Element*>& elements);
	void cullElements(const CubeBoundingBox& bb, vector<Element*>& elements);
	void cullElements(float3 ray_point, float3 ray_direction, vector<Element*>& elements);
	void cullElements_limitDistance(
		float3 ray_point, float3 ray_direction, vector<Element*>& elements);

	void reset();
	void clear();

	void initilize(
		CubeBoundingBox bb, size_t layerMax, size_t layer, size_t splitThreshold, size_t reserve);

	BaseNode();
	virtual ~BaseNode();
};

template <typename Element> class QuadNode : public BaseNode<Element> {
private:
	void _split() override {
		float3 pos = BaseNode<Element>::m_boundingBox.m_position;
		float3 halfSize = BaseNode<Element>::m_boundingBox.m_size;
		halfSize.x /= 2.f;
		halfSize.z /= 2.f;
		size_t layer = BaseNode<Element>::m_layer + 1;
		size_t cap = ceil((float)BaseNode<Element>::m_elements.capacity() / 4);

		static const float3 edges[4] = {
			float3(0, 0, 0),
			float3(1, 0, 0),
			float3(0, 0, 1),
			float3(1, 0, 1),
		};
		BaseNode<Element>::m_branches.resize(4);
		for (size_t i = 0; i < BaseNode<Element>::m_branches.size(); i++) {
			CubeBoundingBox bb(pos + halfSize * edges[i], halfSize);
			BaseNode<Element>::m_branches[i] = make_shared<QuadNode>();
			BaseNode<Element>::m_branches[i]->initilize(
				bb, BaseNode<Element>::m_layerMax, layer, BaseNode<Element>::m_splitThreshold, cap);
		}
	}

public:
	QuadNode() : BaseNode<Element>() {}
};

template <typename Element> class OctNode : public BaseNode<Element> {
private:
	void _split() override {
		float3 pos = BaseNode<Element>::m_boundingBox.m_position;
		float3 halfSize = BaseNode<Element>::m_boundingBox.m_size / 2.f;
		size_t cap = ceil((float)BaseNode<Element>::m_elements.capacity() / 8);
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
		for (size_t i = 0; i < BaseNode<Element>::m_branches.size(); i++) {
			CubeBoundingBox bb(pos + halfSize * edges[i], halfSize);
			BaseNode<Element>::m_branches[i] = make_shared<OctNode>();
			BaseNode<Element>::m_branches[i]->initilize(bb, BaseNode<Element>::m_layerMax,
				BaseNode<Element>::m_layer + 1, BaseNode<Element>::m_splitThreshold, cap);
		}
	}

public:
	OctNode() : BaseNode<Element>() {}
};

template <typename Element, typename Node> class CullingTree {
protected:
	Node m_node;

	vector<shared_ptr<ElementBB<Element>>> m_elements;

	void resetFetchState();

public:
	size_t size() const;

	bool add(const CubeBoundingBox& bb, const Element& element, bool forceExpand = true);
	bool remove(const Element& element);
	void remove(size_t idx);
	bool updateElement(size_t idx, const CubeBoundingBox& bb, bool forceExpand);

	void changeBoundingBox(const CubeBoundingBox& bb);

	void cullElements(const vector<FrustumPlane>& planes, vector<Element*>& list);
	void cullElements(const CubeBoundingBox& bb, vector<Element*>& list);
	void cullElements(float3 ray_point, float3 ray_direction, vector<Element*>& list);
	void cullElements_limitDistance(float3 ray_point, float3 ray_direction, vector<Element*>& list);

	void initilize(CubeBoundingBox bb, size_t layerMax, size_t splitThreshold, size_t capacity = 0);
	void reset();
	void clear();
	void reserve(size_t size);

	Element& operator[](const size_t& index);

	CullingTree(
		CubeBoundingBox bb = CubeBoundingBox(), size_t layerMax = 1, size_t splitThreshold = 2);
	virtual ~CullingTree();
};

template <typename Element> class Quadtree : public CullingTree<Element, QuadNode<Element>> {
public:
	Quadtree() : CullingTree<Element, QuadNode<Element>>() {}
};

template <typename Element> class Octree : public CullingTree<Element, OctNode<Element>> {
public:
	Octree() : CullingTree<Element, OctNode<Element>>() {}
};

template <typename Element>
inline BBCollisionState BaseNode<Element>::boundingBoxInsideFrustum(
	CubeBoundingBox bb, const vector<FrustumPlane>& planes) {
	// normalized box points
	float3 boxPoints[8] = { float3(0, 0, 0), float3(1, 0, 0), float3(1, 0, 1), float3(0, 0, 1),
		float3(0, 1, 0), float3(1, 1, 0), float3(1, 1, 1), float3(0, 1, 1) };
	// transform points to world space
	for (size_t i = 0; i < 8; i++) {
		boxPoints[i] = bb.m_position + boxPoints[i] * bb.m_size;
	}
	// for each plane
	bool inbetween = false;
	float largestDot;
	for (size_t plane_i = 0; plane_i < planes.size(); plane_i++) {
		float3 boxDiagonalPoint1, boxDiagonalPoint2;
		largestDot = -1;
		float3 p1, p2, pn;
		float dot, min, max, temp;
		// find diagonal points
		for (size_t j = 0; j < 4; j++) {
			p1 = boxPoints[j];
			p2 = boxPoints[4 + (j + 2) % 4];
			pn = p1 - p2;
			pn.Normalize();
			dot = abs(pn.Dot(planes[plane_i].m_normal));
			if (dot > largestDot) {
				largestDot = dot;
				boxDiagonalPoint1 = p1;
				boxDiagonalPoint2 = p2;
			}
		}
		// compare points
		min = (boxDiagonalPoint1 - planes[plane_i].m_position).Dot(planes[plane_i].m_normal);
		max = (boxDiagonalPoint2 - planes[plane_i].m_position).Dot(planes[plane_i].m_normal);
		if (min > max) {
			// switch
			temp = max;
			max = min;
			min = temp;
		}
		if (min > 0) {
			// outside
			return BB_Outside;
		}
		else if (max < 0) {
			// inside
		}
		else {
			// inbetween
			inbetween = true;
		}
	}
	if (inbetween)
		return BB_Inbetween;
	else
		return BB_Inside;
}

template <typename Element>
inline bool BaseNode<Element>::manageCullIntersection(
	BBCollisionState intersectionState, vector<Element*>& elements) {
	bool append = false;
	bool cullDeeper = false;
	switch (intersectionState) {
	case BB_Inside:
		append = true;
		break;
	case BB_Inbetween:
		if (isExpanded())
			cullDeeper = true;
		else
			append = true;
		break;
	case BB_Outside:
		break;
	}
	if (append) {
		// add all elements to the list
		for (size_t i = 0; i < m_elements.size(); i++) {
			if (!m_elements[i]->m_fetched) {
				m_elements[i]->m_fetched = true;
				elements.push_back(&m_elements[i]->m_element);
			}
		}
	}
	return cullDeeper;
}

template <typename Element> inline bool BaseNode<Element>::isExpanded() const {
	return m_branches.size() > 0;
}

template <typename Element> inline size_t BaseNode<Element>::getElementCount() const {
	return m_elements.size();
}

template <typename Element> inline size_t BaseNode<Element>::getLayerMax() const {
	return m_layerMax;
}

template <typename Element> inline size_t BaseNode<Element>::getLayerIndex() const {
	return m_layer;
}

template <typename Element> inline size_t BaseNode<Element>::getSplitThreshold() const {
	return m_splitThreshold;
}

template <typename Element> inline CubeBoundingBox BaseNode<Element>::getBoundingBox() const {
	return m_boundingBox;
}

template <typename Element> inline void BaseNode<Element>::split() {
	if (!isExpanded()) {
		m_branches.clear();
		_split();

		// add existing elements to children
		for (size_t i = 0; i < m_branches.size(); i++) {
			for (size_t j = 0; j < m_elements.size(); j++)
				m_branches[i]->add(m_elements[j]);
		}
	}
}

template <typename Element>
inline bool BaseNode<Element>::add(const shared_ptr<ElementBB<Element>>& elementBB) {
	if (m_boundingBox.intersect(elementBB->m_boundingBox)) {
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
inline bool BaseNode<Element>::remove(const shared_ptr<ElementBB<Element>>& elementBB) {
	for (size_t i = 0; i < m_elements.size(); i++) {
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
	const vector<FrustumPlane>& planes, vector<Element*>& elements) {
	BBCollisionState state = boundingBoxInsideFrustum(m_boundingBox, planes);
	if (manageCullIntersection(state, elements)) {
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(planes, elements);
	}
}

template <typename Element>
inline void BaseNode<Element>::cullElements(const CubeBoundingBox& bb, vector<Element*>& elements) {
	BBCollisionState state;
	bool isContained = bb.intersect(m_boundingBox.m_position) &&
					   bb.intersect(m_boundingBox.m_position + m_boundingBox.m_size);
	if (isContained) {
		state = BBCollisionState::BB_Inside;
	}
	else {
		state = m_boundingBox.intersect(bb) ? BBCollisionState::BB_Inbetween
											: BBCollisionState::BB_Outside;
	}
	if (manageCullIntersection(state, elements)) {
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(bb, elements);
	}
}

template <typename Element>
inline void BaseNode<Element>::cullElements(
	float3 ray_point, float3 ray_direction, vector<Element*>& elements) {
	float t = 0;
	bool intersected =
		m_boundingBox.intersect(ray_point) || m_boundingBox.intersect(ray_point, ray_direction, t);
	BBCollisionState state =
		intersected ? BBCollisionState::BB_Inbetween : BBCollisionState::BB_Outside;
	if (manageCullIntersection(state, elements)) {
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements(ray_point, ray_direction, elements);
	}
}

template <typename Element>
inline void BaseNode<Element>::cullElements_limitDistance(
	float3 ray_point, float3 ray_direction, vector<Element*>& elements) {
	float3 rayNorm = Normalize(ray_direction);
	float t = 0;
	bool intersected =
		m_boundingBox.intersect(ray_point) ||
		(m_boundingBox.intersect(ray_point, rayNorm, t) && t * t < ray_direction.LengthSquared());
	BBCollisionState state =
		intersected ? BBCollisionState::BB_Inbetween : BBCollisionState::BB_Outside;
	if (manageCullIntersection(state, elements)) {
		// cull deeper
		for (size_t i = 0; i < m_branches.size(); i++)
			m_branches[i]->cullElements_limitDistance(ray_point, ray_direction, elements);
	}
}

template <typename Element> inline void BaseNode<Element>::reset() {
	m_branches.clear();
	m_elements.clear();
}

template <typename Element> inline void BaseNode<Element>::clear() { reset(); }

template <typename Element>
inline void BaseNode<Element>::initilize(
	CubeBoundingBox bb, size_t layerMax, size_t layer, size_t splitThreshold, size_t reserve) {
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
inline void CullingTree<Element, Node>::resetFetchState() {
	for (size_t i = 0; i < m_elements.size(); i++)
		m_elements[i]->m_fetched = false;
}

template <typename Element, typename Node> inline size_t CullingTree<Element, Node>::size() const {
	return m_elements.size();
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::add(
	const CubeBoundingBox& bb, const Element& element, bool forceExpand) {
	// expand bounding box if desired and necessary
	if (forceExpand) {
		CubeBoundingBox fullBB = m_node.getBoundingBox();
		bool isInside =
			fullBB.intersect(bb.m_position) && fullBB.intersect(bb.m_position + bb.m_size);
		if (!isInside) {
			// expand tree area
			vector<float3> points = m_node.getBoundingBox().getEdgePoints();
			vector<float3> pointsOther = bb.getEdgePoints();
			points.insert(points.end(), pointsOther.begin(), pointsOther.end());
			CubeBoundingBox newBB(points);
			changeBoundingBox(newBB);
		}
	}
	// create part
	shared_ptr<ElementBB<Element>> part = make_shared<ElementBB<Element>>(bb, element);
	// insert into tree
	bool anyHit = m_node.add(part);
	if (anyHit)
		m_elements.push_back(part); // add to list
	return anyHit;
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::remove(const Element& element) {
	for (size_t i = 0; i < m_elements.size(); i++) {
		if (m_elements[i]->m_element == element) {
			remove(i);
			return true;
		}
	}
	return false;
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::remove(size_t idx) {
	m_node.remove(m_elements[idx]);				// remove from children
	m_elements.erase(m_elements.begin() + idx); // remove
}

template <typename Element, typename Node>
inline bool CullingTree<Element, Node>::updateElement(
	size_t idx, const CubeBoundingBox& bb, bool forceExpand) {
	shared_ptr<ElementBB<Element>> elementBB = m_elements[idx];
	if (!(elementBB->m_boundingBox == bb)) {
		elementBB->m_boundingBox = bb; // overwrite bounding box

		// expand bounding box if desired and necessary
		if (forceExpand) {
			CubeBoundingBox fullBB = m_node.getBoundingBox();
			bool isInside =
				fullBB.intersect(bb.m_position) && fullBB.intersect(bb.m_position + bb.m_size);
			if (!isInside) {
				// expand tree area
				vector<float3> points = m_node.getBoundingBox().getEdgePoints();
				vector<float3> pointsOther = bb.getEdgePoints();
				points.insert(points.end(), pointsOther.begin(), pointsOther.end());
				CubeBoundingBox newBB(points);
				changeBoundingBox(newBB);
			}
		}

		// clear it from tree
		m_node.remove(elementBB);

		// insert into tree
		bool anyHit = m_node.add(elementBB);
		if (!anyHit)
			m_elements.erase(m_elements.begin() + idx); // remove from list
		return anyHit;
	}
	else
		return true; // no update required
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::changeBoundingBox(const CubeBoundingBox& bb) {
	m_node.initilize(bb, m_node.getLayerMax(), m_node.getLayerIndex(), m_node.getSplitThreshold(),
		m_elements.size());
	for (size_t i = 0; i < m_elements.size(); i++) {
		bool inserted = m_node.add(m_elements[i]);
		if (!inserted) {
			m_elements.erase(m_elements.begin() + i);
			i--;
		}
	}
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(
	const vector<FrustumPlane>& planes, vector<Element*>& list) {
	list.clear();
	list.reserve(m_elements.size());
	m_node.cullElements(planes, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(
	const CubeBoundingBox& bb, vector<Element*>& list) {
	list.clear();
	list.reserve(m_elements.size());
	m_node.cullElements(bb, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements(
	float3 ray_point, float3 ray_direction, vector<Element*>& list) {
	if (ray_direction.LengthSquared() == 0)
		return;
	list.clear();
	list.reserve(m_elements.size());
	m_node.cullElements(ray_point, ray_direction, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::cullElements_limitDistance(
	float3 ray_point, float3 ray_direction, vector<Element*>& list) {
	if (ray_direction.LengthSquared() == 0)
		return;
	list.clear();
	list.reserve(m_elements.size());
	m_node.cullElements_limitDistance(ray_point, ray_direction, list);
	resetFetchState();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::initilize(
	CubeBoundingBox bb, size_t layerMax, size_t splitThreshold, size_t capacity) {
	clear();
	reserve(capacity);
	m_node.initilize(bb, layerMax, 0, splitThreshold, capacity);
}

template <typename Element, typename Node>
inline Element& CullingTree<Element, Node>::operator[](const size_t& index) {
	return m_elements[index]->m_element;
}

template <typename Element, typename Node> inline void CullingTree<Element, Node>::reset() {
	m_elements.clear();
	m_node.initilize(m_node.getBoundingBox(), m_node.getLayerMax(), m_node.getLayerIndex(),
		m_node.getSplitThreshold(), 0);
}

template <typename Element, typename Node> inline void CullingTree<Element, Node>::clear() {
	m_elements.clear();
	m_node = Node();
}

template <typename Element, typename Node>
inline void CullingTree<Element, Node>::reserve(size_t size) {
	m_elements.reserve(size);
}

template <typename Element, typename Node>
inline CullingTree<Element, Node>::CullingTree(
	CubeBoundingBox bb, size_t layerMax, size_t splitThreshold) {
	initilize(bb, layerMax, splitThreshold);
}

template <typename Element, typename Node> inline CullingTree<Element, Node>::~CullingTree() {}