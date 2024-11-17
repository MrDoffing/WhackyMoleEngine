#pragma once
#include "SceneItem.h"
#include "ThreadedResource.h"

typedef size_t PathRequestIdentifier;

struct PathSearchParams {
	enum SearchMode {
		Simple,
		Edge,
		AIBot_GoTo,
		AIBot_FleeFrom
	} searchMode = SearchMode::Simple;
	float timeout = -1; // seconds until search cancels. Use -1 for no timeout.
	int openSpaceWeight = 40; // weight for open terrain 
	int filledSpaceWeight = 10; // weight for filled terrain space
	int edgeSpaceWeight = 1; // weight for edge terrain space (Edge Points: points with open space but has adjacent points with filled space)
	int destinationWeight = 5; // remaining cost multiplier for distance to destination (lower values will find cheaper paths but takes more time to find, might fail to find destination before timout)
};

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
	struct lessAStarCost {
		bool operator()(const AStarCell& ca, const AStarCell& cb) const
		{
			int diff = (ca.cell->beginCost + ca.cell->endCost) - (cb.cell->beginCost + cb.cell->endCost);
			if (diff == 0)
				return -(ca.cell->endCost - cb.cell->endCost) < 0;
			else
				return -diff < 0;
		}
	};

	static int linearizeGridIndex(int3 gridIndex, int3 gridSize) {
		return (gridIndex.x + gridIndex.y * gridSize.x + gridIndex.z * gridSize.x * gridSize.y);
	}
	static int calcCellDistanceCost(int3 begin, int3 end) {
		/*
		* This is a confusing method, i know.
		* It calculates the cost from A to B by adding the cost of each step.
		* Diagonal steps costs more than straight ones as seen in the 'costs' variable.
		* The smallest value of x, y and z is the number of diagonal steps (1, 1, 1).
		* The middle value minus the smallest value is the number of partial diagonal steps (1, 1, 0) or (1, 0, 1) or (0, 1, 1).
		* The higest value minus the middle and smallest value is the number of straight steps (1, 0, 0) or (0, 1, 0) or (0, 0, 1).
		*/
		int3 diff = end - begin;
		diff.x = abs(diff.x);
		diff.y = abs(diff.y);
		diff.z = abs(diff.z);

		std::vector<int> sortedValues = { diff.x, diff.y, diff.z };
		qsort(sortedValues.data(), sortedValues.size(), sizeof(int), compare); // lowest to highest

		int cost = 0;
		static const std::vector<int> costs = { 17, 14, 10 };
		int takenSteps = 0; // steps accumulated
		for (size_t i = 0; i < sortedValues.size(); i++)
		{
			int steps = sortedValues[i] - takenSteps;
			cost += steps * costs[i];
			takenSteps += steps;
		}
		return cost;
	}

	struct PathfindingPoints : public ThreadedResourceItem {
		std::vector<float3> points;
		void onLoad() override {}
		PathfindingPoints(float3 startPosition, float3 endPosition, PathfindingManager* m, PathSearchParams searchParams) {

			points = m->pathfind(startPosition, endPosition, searchParams);
		}
	};

private:
	static size_t m_identifierCreator; // 0 is invalid

	struct PathRequest {
		PathRequestIdentifier id = 0;
		bool delWhenDone = false;
		bool active = false;
		PathSearchParams searchParameters;
		float3 start, end;
		ThreadedResource<PathfindingPoints> resource;
		void load(PathfindingManager* m) {
			active = true;
			resource.load(start, end, m, searchParameters);
		}
	};
	std::vector<std::shared_ptr<PathRequest>> m_requests;
	int m_activeThreads = 0;
	int m_maxThreads = 0;
	bool m_stopPathing = false;

private:
	static PathRequestIdentifier newRequestIdentifier();

	int find(PathRequestIdentifier id);

public:

	void update(double dt);

	std::vector<float3> pathfind(float3 start, float3 end, PathSearchParams searchParams) const;

	std::vector<int3> pathfind_simple(int3 start, int3 end, PathSearchParams searchParams) const;
	std::vector<int3> pathfind_edge(int3 start, int3 end, PathSearchParams searchParams) const;
	std::vector<int3> pathfind_aibot_goTo(int3 start, int3 end, PathSearchParams searchParams) const;
	std::vector<int3> pathfind_aibot_fleeFrom(int3 start, int3 end, PathSearchParams searchParams) const;

	PathRequestIdentifier pushPathRequest(float3 start, float3 end, PathSearchParams searchParams);
	bool popPathRequest(PathRequestIdentifier id, std::vector<float3>& points);
	void deletePathRequest(PathRequestIdentifier id);

	void waitUntilEmpty();

	PathfindingManager();
};