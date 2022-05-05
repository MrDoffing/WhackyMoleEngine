#pragma once
#include "SceneItem.h"
#include "ThreadedResource.h"

typedef size_t PathRequestIdentifier;

class PathfindingManager : public SceneItem
{
private:
	struct GridCell {
		int beginCost = 0;
		int endCost = 0;
		int3 previousCell = int3(0, 0, 0);
		bool searched = false;
	};
	struct AStarCell {
		int3 gridIndex;
		GridCell* cell = nullptr;
	};

	const int m_openSpaceWeight = 40; // open spaces is very expensive to cross
	const int m_filledSpaceWeight = 10; // filled spaces is cheap to cross
	const int m_edgeSpaceWeight = 1; // filled spaces is cheap to cross
	const int m_destinationWeight = 5; // gaining distance to target is more valuable than searching alternative routes

	static int compare(const void* a, const void* b) {
		return (*(int*)a - *(int*)b);
	}
	static int compareAStarCells(const void* a, const void* b) {
		AStarCell* ca = (AStarCell*)a;
		AStarCell* cb = (AStarCell*)b;
		int diff = (ca->cell->beginCost + ca->cell->endCost) - (cb->cell->beginCost + cb->cell->endCost);
		if (diff == 0)
			return -(ca->cell->endCost - cb->cell->endCost);
		else
			return -diff;
	}
	static int linearizeGridIndex(int3 gridIndex, int3 gridSize) {
		return (gridIndex.x + gridIndex.y * gridSize.x + gridIndex.z * gridSize.x * gridSize.y);
	}
	static int calcCellDistanceCost(int3 begin, int3 end) {
		int3 diff = end - begin;
		diff.x = abs(diff.x);
		diff.y = abs(diff.y);
		diff.z = abs(diff.z);

		std::vector<int> sortedValues = { diff.x, diff.y, diff.z };
		qsort(sortedValues.data(), sortedValues.size(), sizeof(int), compare);

		int cost = 0;
		static const std::vector<int> costs = { 17, 14, 10 };
		int acc = 0;
		for (size_t i = 0; i < sortedValues.size(); i++)
		{
			int value = sortedValues[i] - acc;
			cost += value * costs[i];
			acc += value;
		}
		return cost;
	}

	struct PathfindingPoints : public ThreadedResourceItem {
		std::vector<float3> points;
		void onLoad() override {}
		PathfindingPoints(float3 startPosition, float3 endPosition, PathfindingManager* m, float timeout) {
			points = m->pathfind_edge(startPosition, endPosition, timeout);
		}
	};

private:
	static size_t m_identifierCreator; // 0 is invalid

	struct PathRequest {
		PathRequestIdentifier id;
		bool delWhenDone = false;
		bool active = false;
		float timeout;
		float3 start, end;
		ThreadedResource<PathfindingPoints> resource;
		void load(PathfindingManager* m) {
			active = true;
			resource.load(start, end, m, timeout);
		}
	};
	std::list<PathRequest> m_requests;
	int m_activeThreads = 0;
	int m_maxThreads = 0;

private:
	static PathRequestIdentifier newRequestIdentifier();

	std::list<PathRequest>::iterator getRequest(PathRequestIdentifier id);

public:

	void update(double dt);

	std::vector<int3> pathfind(int3 start, int3 end, float timeout = -1) const;
	std::vector<float3> pathfind(float3 start, float3 end, float timeout = -1);

	std::vector<int3> pathfind_edge(int3 start, int3 end, float timeout = -1) const;
	std::vector<float3> pathfind_edge(float3 start, float3 end, float timeout = -1);

	PathRequestIdentifier pushPathRequest(float3 start, float3 end, float timeout = -1);
	bool popPathRequest(PathRequestIdentifier id, std::vector<float3>& points);
	void deletePathRequest(PathRequestIdentifier id);

	void waitUntilEmpty();

	PathfindingManager();
};