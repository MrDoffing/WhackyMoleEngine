#include "pch.h"
#include "PathfindingManager.h"
#include "Scene.h"

size_t PathfindingManager::m_identifierCreator = 1;

PathRequestIdentifier PathfindingManager::newRequestIdentifier()
{
	return (PathRequestIdentifier)m_identifierCreator++;
}

int PathfindingManager::find(PathRequestIdentifier id)
{
	for (size_t i = 0; i < m_requests.size(); i++)
	{
		if (m_requests[i]->id == id)
			return (int)i;
	}
	return -1;
}

std::vector<int3> PathfindingManager::pathfind_simple(int3 start, int3 end, PathSearchParams searchParams) const
{
	// setup grid
	MarchingCubeHandler& mc = *getScene()->m_mc.get();
	int3 gridSize(mc.m_sizeX, mc.m_sizeY, mc.m_sizeZ);
	std::vector<GridCell> grid;
	grid.resize((size_t)gridSize.x * (size_t)gridSize.y * (size_t)gridSize.z);
	std::vector<AStarCell> openList;
	openList.push_back({ start, &grid[linearizeGridIndex(start, gridSize)] });
	grid[linearizeGridIndex(start, gridSize)] = { 0, calcCellDistanceCost(start, end), int3(), 0 };

	// setup adjacent data
	std::vector<int3> adjacentOffsets;
	std::vector<int> adjacentCosts;
	adjacentOffsets.reserve((size_t)pow(3, 3) - 1);
	adjacentCosts.reserve(adjacentOffsets.capacity());
	for (int ix = -1; ix <= 1; ix++)
		for (int iy = -1; iy <= 1; iy++)
			for (int iz = -1; iz <= 1; iz++)
				if (ix || iy || iz) {
					int3 offset(ix, iy, iz);
					adjacentOffsets.push_back(offset);
					adjacentCosts.push_back(calcCellDistanceCost(int3(0, 0, 0), offset));
				}

	// Step 1 Search
	clock_t startTime = clock();
	while (openList.size() > 0)
	{
		float elapsedSeconds = (float)(clock() - startTime) / CLOCKS_PER_SEC;
		if (searchParams.timeout > 0 && elapsedSeconds > searchParams.timeout)
			return std::vector<int3>(); // early return, took too much time

		qsort(openList.data(), openList.size(), sizeof(AStarCell), compareAStarCells); // sort (largest -> smallest)
		// todo: consider std::sort, or even using max_element, as we don't need completely sorted. 
		// auto maxVal = std::max_element(openList, compare);	// make new bool compare a star cells
		// std::erase(openList, *maxVal);		// dunno exact syntax
		//
		AStarCell currentNode = openList.back(); // pop smallest cost node
		openList.pop_back();
		// Check if destination
		if (currentNode.gridIndex == end)
			break;
		// Expand
		for (size_t i = 0; i < adjacentOffsets.size(); i++)
		{
			int3 adjacentIndex = currentNode.gridIndex + adjacentOffsets[i];
			// check if inside grid
			if (!(adjacentIndex.x >= 0 && adjacentIndex.x < gridSize.x && adjacentIndex.y >= 0 && adjacentIndex.y < gridSize.y && adjacentIndex.z >= 0 && adjacentIndex.z < gridSize.z))
				continue; // skip adjacent node, it is outside grid
			GridCell& gridCell = grid[linearizeGridIndex(adjacentIndex, gridSize)];
			if (!gridCell.searched) // expand
			{
				int terrainPathCost = (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() > mc.m_surfaceValue ? searchParams.filledSpaceWeight : searchParams.openSpaceWeight);
				int cost = currentNode.cell->beginCost + adjacentCosts[i] * terrainPathCost;
				if (adjacentIndex == end)
					cost = 0;
				gridCell = { cost, calcCellDistanceCost(adjacentIndex, end) * searchParams.destinationWeight, currentNode.gridIndex, true };
				openList.push_back({ adjacentIndex, &gridCell });
			}
			else // optimise path
			{
				int terrainPathCost = (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() > mc.m_surfaceValue ? searchParams.filledSpaceWeight : searchParams.openSpaceWeight);
				int newBeginCost = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)].beginCost + adjacentCosts[i] * terrainPathCost;
				if (newBeginCost < gridCell.beginCost)
				{
					gridCell.beginCost = newBeginCost;
					gridCell.previousCell = currentNode.gridIndex;
					openList.push_back({ adjacentIndex, &gridCell });
				}
			}
		}
	}
	// Step 2 Retrace Steps
	std::vector<int3> steps;
	if (grid[linearizeGridIndex(end, gridSize)].searched) {
		int3 currentGridIndex = end;
		while (!(currentGridIndex == start))
		{
			steps.push_back(currentGridIndex);
			currentGridIndex = grid[linearizeGridIndex(currentGridIndex, gridSize)].previousCell;
		}
		return steps;
	}
	else
		return std::vector<int3>(); // failed finding destination
}

std::vector<int3> PathfindingManager::pathfind_edge(int3 start, int3 end, PathSearchParams searchParams) const
{
	// setup grid
	MarchingCubeHandler& mc = *getScene()->m_mc.get();
	int3 gridSize(mc.m_sizeX, mc.m_sizeY, mc.m_sizeZ);
	std::vector<GridCell> grid;
	grid.resize((size_t)gridSize.x * (size_t)gridSize.y * (size_t)gridSize.z);
	std::vector<AStarCell> openList;
	openList.push_back({ start, &grid[linearizeGridIndex(start, gridSize)] });
	grid[linearizeGridIndex(start, gridSize)] = { 0, calcCellDistanceCost(start, end), int3(), 0 };

	// setup adjacent data
	std::vector<int3> adjacentOffsets;
	std::vector<int> adjacentCosts;
	adjacentOffsets.reserve((size_t)pow(3, 3) - 1);
	adjacentCosts.reserve(adjacentOffsets.capacity());
	for (int ix = -1; ix <= 1; ix++)
		for (int iy = -1; iy <= 1; iy++)
			for (int iz = -1; iz <= 1; iz++)
				if (ix || iy || iz) {
					int3 offset(ix, iy, iz);
					adjacentOffsets.push_back(offset);
					adjacentCosts.push_back(calcCellDistanceCost(int3(0, 0, 0), offset));
				}

	// Step 1 Search
	clock_t startTime = clock();
	while (openList.size() > 0)
	{
		float elapsedSeconds = (float)(clock() - startTime) / CLOCKS_PER_SEC;
		if (searchParams.timeout > 0 && elapsedSeconds > searchParams.timeout)
			return std::vector<int3>(); // early return, took too much time

		qsort(openList.data(), openList.size(), sizeof(AStarCell), compareAStarCells); // sort (largest -> smallest)
		AStarCell currentNode = openList.back(); // pop smallest cost node
		openList.pop_back();
		// Check if destination
		if (currentNode.gridIndex == end)
			break;
		// Expand
		for (size_t i = 0; i < adjacentOffsets.size(); i++)
		{
			int3 adjacentIndex = currentNode.gridIndex + adjacentOffsets[i];
			// check if inside grid
			if (!(adjacentIndex.x >= 0 && adjacentIndex.x < gridSize.x && adjacentIndex.y >= 0 && adjacentIndex.y < gridSize.y && adjacentIndex.z >= 0 && adjacentIndex.z < gridSize.z))
				continue; // skip adjacent node, it is outside grid
			GridCell& gridCell = grid[linearizeGridIndex(adjacentIndex, gridSize)];
			if (!gridCell.searched) // expand
			{
				// calc weight
				int weight = searchParams.openSpaceWeight; // default (open space)
				if (mc.isOnEdge(adjacentIndex))
					weight = searchParams.edgeSpaceWeight; // on edge
				else if (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() > mc.m_surfaceValue)
					weight = searchParams.filledSpaceWeight; // in terrain
				// calc cost
				int cost = currentNode.cell->beginCost + adjacentCosts[i] * weight;
				if (adjacentIndex == end)
					cost = 0; // prioritize destination
				// add node to open list
				gridCell = { cost, calcCellDistanceCost(adjacentIndex, end) * searchParams.destinationWeight, currentNode.gridIndex, true };
				openList.push_back({ adjacentIndex, &gridCell });
			}
			else // optimise path
			{
				int terrainPathCost = (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() > mc.m_surfaceValue ? searchParams.filledSpaceWeight : searchParams.openSpaceWeight);
				int newBeginCost = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)].beginCost + adjacentCosts[i] * terrainPathCost;
				if (newBeginCost < gridCell.beginCost)
				{
					gridCell.beginCost = newBeginCost;
					gridCell.previousCell = currentNode.gridIndex;
					openList.push_back({ adjacentIndex, &gridCell });
				}
			}
		}
	}
	// Step 2 Retrace Steps
	std::vector<int3> steps;
	if (grid[linearizeGridIndex(end, gridSize)].searched) {
		int3 currentGridIndex = end;
		while (!(currentGridIndex == start))
		{
			steps.push_back(currentGridIndex);
			currentGridIndex = grid[linearizeGridIndex(currentGridIndex, gridSize)].previousCell;
		}
		return steps;
	}
	else
		return std::vector<int3>(); // failed finding destination
}

std::vector<int3> PathfindingManager::pathfind_aibot_goTo(int3 start, int3 end, PathSearchParams searchParams) const
{
	const int walkableSpaceWeight = 1;
	const int unwalkableSpaceWeight = 999;
	const int jumpWeight = 3;

	// setup grid
	MarchingCubeHandler& mc = *getScene()->m_mc.get();
	int3 gridSize(mc.m_sizeX, mc.m_sizeY, mc.m_sizeZ);
	std::vector<GridCell> grid;
	grid.resize((size_t)gridSize.x * (size_t)gridSize.y * (size_t)gridSize.z);
	std::vector<AStarCell> openList;
	openList.push_back({ start, &grid[linearizeGridIndex(start, gridSize)] });
	grid[linearizeGridIndex(start, gridSize)] = { 0, calcCellDistanceCost(start, end), int3(), 0 };

	// setup adjacent data
	std::vector<int3> adjacentOffsets;
	std::vector<int> adjacentCosts;
	adjacentOffsets.reserve((size_t)pow(3, 3) - 1);
	adjacentCosts.reserve(adjacentOffsets.capacity());
	for (int ix = -1; ix <= 1; ix++)
		for (int iy = -1; iy <= 1; iy++)
			for (int iz = -1; iz <= 1; iz++)
				if (ix || iy || iz) {
					int3 offset(ix, iy, iz);
					adjacentOffsets.push_back(offset);
					adjacentCosts.push_back(calcCellDistanceCost(int3(0, 0, 0), offset));
				}

	// Step 1 Search
	clock_t startTime = clock();
	while (openList.size() > 0)
	{
		float elapsedSeconds = (float)(clock() - startTime) / CLOCKS_PER_SEC;
		if (searchParams.timeout > 0 && elapsedSeconds > searchParams.timeout)
			return std::vector<int3>(); // early return, took too much time

		qsort(openList.data(), openList.size(), sizeof(AStarCell), compareAStarCells); // sort (largest -> smallest)
		AStarCell currentNode = openList.back(); // pop smallest cost node
		openList.pop_back();
		// Check if destination
		if (currentNode.gridIndex == end)
			break;
		// Expand
		for (size_t i = 0; i < adjacentOffsets.size(); i++)
		{
			int3 adjacentIndex = currentNode.gridIndex + adjacentOffsets[i];
			// check if inside grid
			if (!(adjacentIndex.x >= 0 && adjacentIndex.x < gridSize.x && adjacentIndex.y >= 0 && adjacentIndex.y < gridSize.y && adjacentIndex.z >= 0 && adjacentIndex.z < gridSize.z))
				continue; // skip adjacent node, it is outside grid

			// calc weight
			float3 adjacentNodeWorldPos = float3::Transform(float3((float)adjacentIndex.x / (float)gridSize.x, (float)adjacentIndex.y / (float)gridSize.y, (float)adjacentIndex.z / (float)gridSize.z), mc.getMatrix());
			float rayLengthMax = 0.4f;
			float rayDistance = rayLengthMax; // from testing, the player can jump approx 1 length unit.
			float3 intersectPos, intersectNormal;
			bool rayHit = mc.shortRaycast(adjacentNodeWorldPos, float3::Down, rayDistance, intersectPos, intersectNormal);
			float nodeHeight = (rayHit ? rayDistance : rayLengthMax * 2);
			bool flatTerrainBelow = (intersectNormal.Dot(float3::Up) > 0.7f);

			int weight = 0;
			bool isNodeFilled = (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() > mc.m_surfaceValue);
			if (isNodeFilled) {
				// dig space
				const GridCell& currentGridCell = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)];
				int3 prePathOffset = int3(
					currentNode.gridIndex.x - currentGridCell.previousCell.x,
					currentNode.gridIndex.y - currentGridCell.previousCell.y,
					currentNode.gridIndex.z - currentGridCell.previousCell.z);
				float3 preNodeDir = Normalize(float3((float)prePathOffset.x, (float)prePathOffset.y, (float)prePathOffset.z));
				float3 nodeDir = Normalize(float3((float)adjacentOffsets[i].x, (float)adjacentOffsets[i].y, (float)adjacentOffsets[i].z));
				float pathCurve = nodeDir.Dot(preNodeDir); // 1 = same direction, -1 = opposite direction
				float curveWeightScale = Map(pathCurve, -1.f, 1.f, 3.f, 1.f);

				bool pathTooCurvy = (nodeDir.Dot(preNodeDir) < 0.25f);
				bool isMovingStraightUp = (adjacentOffsets[i] == int3(0, 1, 0));
				const float digSpaceFloorThicknessThreshold = 0.5f;
				bool isUnsafeDigSpot = (nodeHeight < digSpaceFloorThicknessThreshold); // floor to thin 
				if (isMovingStraightUp || pathTooCurvy || isUnsafeDigSpot) {
					weight = unwalkableSpaceWeight; // difficult too follow
				}
				else {
					weight = (int)round((float)searchParams.filledSpaceWeight * curveWeightScale);
				}
			}
			else {
				float jumpSpaceHeightThreshold = 0.4f;
				if (nodeHeight < jumpSpaceHeightThreshold && flatTerrainBelow) {
					bool isFloor = mc.isOnEdge(adjacentIndex);
					if (isFloor) {
						// floor space
						weight = walkableSpaceWeight;
					}
					else {
						// jump space
						weight = jumpWeight;
					}
				}
				else {
					// open space
					bool isMovingStraightDown = (adjacentOffsets[i] == int3(0, -1, 0));
					if (isMovingStraightDown) {
						// falling space
						weight = walkableSpaceWeight;
					}
					else {
						// impossible space (kind of grappling space)
						weight = unwalkableSpaceWeight;
					}
				}
			}

			GridCell& gridCell = grid[linearizeGridIndex(adjacentIndex, gridSize)];
			if (!gridCell.searched) // expand
			{
				// calc cost
				int cost = currentNode.cell->beginCost + adjacentCosts[i] * weight;
				if (adjacentIndex == end)
					cost = 0; // prioritize destination
				// add node to open list
				gridCell = { cost, calcCellDistanceCost(adjacentIndex, end) * searchParams.destinationWeight, currentNode.gridIndex, true };
				openList.push_back({ adjacentIndex, &gridCell });
			}
			else // optimise path
			{
				int newBeginCost = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)].beginCost + adjacentCosts[i] * weight;
				if (newBeginCost < gridCell.beginCost)
				{
					gridCell.beginCost = newBeginCost;
					gridCell.previousCell = currentNode.gridIndex;
					openList.push_back({ adjacentIndex, &gridCell });
				}
			}
		}
	}
	// Step 2 Retrace Steps
	std::vector<int3> steps;
	if (grid[linearizeGridIndex(end, gridSize)].searched) {
		int3 currentGridIndex = end;
		while (!(currentGridIndex == start))
		{
			steps.push_back(currentGridIndex);
			currentGridIndex = grid[linearizeGridIndex(currentGridIndex, gridSize)].previousCell;
		}
		return steps;
	}
	else
		return std::vector<int3>(); // failed finding destination
}

std::vector<int3> PathfindingManager::pathfind_aibot_fleeFrom(int3 start, int3 end, PathSearchParams searchParams) const
{
	const int walkableSpaceWeight = searchParams.edgeSpaceWeight;
	const int unwalkableSpaceWeight = 999;
	const int jumpWeight = 3;

	// setup grid
	MarchingCubeHandler& mc = *getScene()->m_mc.get();
	int3 gridSize(mc.m_sizeX, mc.m_sizeY, mc.m_sizeZ);
	std::vector<GridCell> grid;
	grid.resize((size_t)gridSize.x * (size_t)gridSize.y * (size_t)gridSize.z);
	std::vector<AStarCell> openList;
	openList.push_back({ start, &grid[linearizeGridIndex(start, gridSize)] });
	grid[linearizeGridIndex(start, gridSize)] = { 0, calcCellDistanceCost(start, end), int3(), 0 };

	// setup adjacent data
	std::vector<int3> adjacentOffsets;
	std::vector<int> adjacentCosts;
	adjacentOffsets.reserve((size_t)pow(3, 3) - 1);
	adjacentCosts.reserve(adjacentOffsets.capacity());
	for (int ix = -1; ix <= 1; ix++)
		for (int iy = -1; iy <= 1; iy++)
			for (int iz = -1; iz <= 1; iz++)
				if (ix || iy || iz) {
					int3 offset(ix, iy, iz);
					adjacentOffsets.push_back(offset);
					adjacentCosts.push_back(calcCellDistanceCost(int3(0, 0, 0), offset));
				}


	// Step 1 Search
	clock_t startTime = clock();
	AStarCell cheapestCell = openList.back();
	while (openList.size() > 0)
	{
		float elapsedSeconds = (float)(clock() - startTime) / CLOCKS_PER_SEC;
		if (searchParams.timeout > 0 && elapsedSeconds > searchParams.timeout)
			break; // timeout reached! Stop path search. Use the cheapest cell that was found.

		qsort(openList.data(), openList.size(), sizeof(AStarCell), compareAStarCells); // sort (largest -> smallest)
		AStarCell currentNode = openList.back(); // pop smallest cost node
		openList.pop_back();
		// check if cheapest cell
		if (currentNode.cell->beginCost + currentNode.cell->endCost < cheapestCell.cell->beginCost + cheapestCell.cell->endCost)
			cheapestCell = currentNode;
		// Expand
		for (size_t i = 0; i < adjacentOffsets.size(); i++)
		{
			int3 adjacentIndex = currentNode.gridIndex + adjacentOffsets[i];
			// check if inside grid
			if (!(adjacentIndex.x >= 0 && adjacentIndex.x < gridSize.x && adjacentIndex.y >= 0 && adjacentIndex.y < gridSize.y && adjacentIndex.z >= 0 && adjacentIndex.z < gridSize.z))
				continue; // skip adjacent node, it is outside grid

			// calc weight
			float3 adjacentNodeWorldPos = float3::Transform(float3((float)adjacentIndex.x / (float)gridSize.x, (float)adjacentIndex.y / (float)gridSize.y, (float)adjacentIndex.z / (float)gridSize.z), mc.getMatrix());
			float rayLengthMax = 0.4f;
			float rayDistance = rayLengthMax; // from testing, the player can jump approx 1 length unit.
			float3 intersectPos, intersectNormal;
			bool rayHit = mc.shortRaycast(adjacentNodeWorldPos, float3::Down, rayDistance, intersectPos, intersectNormal);
			float nodeHeight = (rayHit ? rayDistance : rayLengthMax * 2);
			bool flatTerrainBelow = (intersectNormal.Dot(float3::Up) > 0.7f);

			int weight = 0;
			bool isNodeFilled = (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() > mc.m_surfaceValue);
			if (isNodeFilled) {
				// dig space
				const GridCell& currentGridCell = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)];
				int3 prePathOffset = int3(
					currentNode.gridIndex.x - currentGridCell.previousCell.x,
					currentNode.gridIndex.y - currentGridCell.previousCell.y,
					currentNode.gridIndex.z - currentGridCell.previousCell.z);
				float3 preNodeDir = Normalize(float3((float)prePathOffset.x, (float)prePathOffset.y, (float)prePathOffset.z));
				float3 nodeDir = Normalize(float3((float)adjacentOffsets[i].x, (float)adjacentOffsets[i].y, (float)adjacentOffsets[i].z));
				float pathCurve = nodeDir.Dot(preNodeDir); // 1 = same direction, -1 = opposite direction
				float curveWeightScale = Map(pathCurve, -1.f, 1.f, 3.f, 1.f);

				bool pathTooCurvy = (nodeDir.Dot(preNodeDir) < 0.25f);
				bool isMovingStraightUp = (adjacentOffsets[i] == int3(0, 1, 0));
				const float digSpaceFloorThicknessThreshold = 0.5f;
				bool isUnsafeDigSpot = (nodeHeight < digSpaceFloorThicknessThreshold); // floor to thin 
				if (isMovingStraightUp || pathTooCurvy || isUnsafeDigSpot) {
					weight = unwalkableSpaceWeight; // difficult too follow
				}
				else {
					weight = (int)round((float)searchParams.filledSpaceWeight * curveWeightScale);
				}
			}
			else {
				float jumpSpaceHeightThreshold = 0.4f;
				if (nodeHeight < jumpSpaceHeightThreshold && flatTerrainBelow) {
					bool isFloor = mc.isOnEdge(adjacentIndex);
					if (isFloor) {
						// floor space
						weight = walkableSpaceWeight;
					}
					else {
						// jump space
						weight = jumpWeight;
					}
				}
				else {
					// open space
					bool isMovingStraightDown = (adjacentOffsets[i] == int3(0, -1, 0));
					if (isMovingStraightDown) {
						// falling space
						weight = walkableSpaceWeight;
					}
					else {
						// impossible space (kind of grappling space)
						weight = unwalkableSpaceWeight;
					}
				}
			}

			GridCell& gridCell = grid[linearizeGridIndex(adjacentIndex, gridSize)];
			if (!gridCell.searched) // expand
			{
				// calc cost
				int cost = currentNode.cell->beginCost + adjacentCosts[i] * weight;
				// add node to open list
				// Note: endCost is negative because this pathfinding alg want to move away from target destination
				gridCell = { cost, -calcCellDistanceCost(adjacentIndex, end) * searchParams.destinationWeight, currentNode.gridIndex, true };
				openList.push_back({ adjacentIndex, &gridCell });
			}
			else // optimise path
			{
				int newBeginCost = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)].beginCost + adjacentCosts[i] * weight;
				if (newBeginCost < gridCell.beginCost)
				{
					gridCell.beginCost = newBeginCost;
					gridCell.previousCell = currentNode.gridIndex;
					openList.push_back({ adjacentIndex, &gridCell });
				}
			}
		}
	}
	// Step 2 Retrace Steps
	std::vector<int3> steps;
	if (cheapestCell.cell != nullptr && cheapestCell.cell->searched) {
		int3 currentGridIndex = cheapestCell.gridIndex;
		while (!(currentGridIndex == start))
		{
			steps.push_back(currentGridIndex);
			currentGridIndex = grid[linearizeGridIndex(currentGridIndex, gridSize)].previousCell;
		}
		return steps;
	}
	else
		return std::vector<int3>(); // failed
}

void PathfindingManager::update(double dt)
{
	for (int i = 0; i < m_requests.size(); i++)
	{
		std::shared_ptr<PathRequest> req = m_requests[i];
		if (req->active && req->resource.isLoaded()) {
			req->active = false;
			m_activeThreads--;
		}
		if (req->delWhenDone) {
			if (req->resource.isLoaded() || req->resource.isEmpty()) {
				m_requests.erase(m_requests.begin() + i);
				i--;
			}
		}
		else if (m_activeThreads < m_maxThreads && req->resource.isEmpty()) {
			req->load(this);
			m_activeThreads++;
		}
	}
}

std::vector<float3> PathfindingManager::pathfind(float3 start, float3 end, PathSearchParams searchParams) const
{
	MarchingCubeHandler& mc = *getScene()->m_mc.get();
	float4x4 matrix = mc.getMatrix();
	float4x4 invMatrix = matrix.Invert();
	float3 gridSize((float)mc.m_sizeX, (float)mc.m_sizeY, (float)mc.m_sizeZ);
	start = float3::Transform(start, invMatrix) * gridSize;
	end = float3::Transform(end, invMatrix) * gridSize;
	int3 startCell = int3(Clamp<int>((int)start.x, 0, mc.m_sizeX - 1), Clamp<int>((int)start.y, 0, mc.m_sizeY - 1), Clamp<int>((int)start.z, 0, mc.m_sizeZ - 1));
	int3 endCell = int3(Clamp<int>((int)end.x, 0, mc.m_sizeX - 1), Clamp<int>((int)end.y, 0, mc.m_sizeY - 1), Clamp<int>((int)end.z, 0, mc.m_sizeZ - 1));
	std::vector<int3> cells;
	switch (searchParams.searchMode)
	{
	case PathSearchParams::SearchMode::Simple:
		cells = pathfind_simple(startCell, endCell, searchParams);
		break;
	case PathSearchParams::SearchMode::Edge:
		cells = pathfind_edge(startCell, endCell, searchParams);
		break;
	case PathSearchParams::SearchMode::AIBot_GoTo:
		cells = pathfind_aibot_goTo(startCell, endCell, searchParams);
		break;
	case PathSearchParams::SearchMode::AIBot_FleeFrom:
		cells = pathfind_aibot_fleeFrom(startCell, endCell, searchParams);
		break;
	}
	// transform points to world space and flip order
	std::vector<float3> points;
	points.reserve(cells.size());
	for (int i = (int)cells.size()-1; i >= 0; i--)
		points.push_back(float3::Transform(float3((float)cells[i].x, (float)cells[i].y, (float)cells[i].z) / gridSize, matrix));
	return points;
}

PathRequestIdentifier PathfindingManager::pushPathRequest(float3 start, float3 end, PathSearchParams searchParams)
{
	m_requests.push_back(std::make_shared<PathRequest>());
	std::shared_ptr<PathRequest> request = m_requests.back();
	request->id = newRequestIdentifier();
	request->searchParameters = searchParams;
	request->start = start;
	request->end = end;
	return request->id;
}

void PathfindingManager::waitUntilEmpty()
{
	while (m_activeThreads != 0)
		update(0);
}

PathfindingManager::PathfindingManager()
{
	const unsigned int nrOfThreads = std::thread::hardware_concurrency();
	m_maxThreads = (int)ceil((float)nrOfThreads / 2); // use half of threads to keep framerate smooth
}

bool PathfindingManager::popPathRequest(PathRequestIdentifier id, std::vector<float3>& points)
{
	if (id == 0)
		return false;
	int idx = find(id);
	if (idx == -1)
		return false; // didnt find
	std::shared_ptr<PathRequest> request = m_requests[idx];
	if (request->resource.isLoaded()) {
		if (request->active) {
			request->active = false;
			m_activeThreads--;
		}

		points = request->resource->points;
		m_requests.erase(m_requests.begin() + idx);
		return true;
	}
	return false;
}

void PathfindingManager::deletePathRequest(PathRequestIdentifier id)
{
	if (id != 0) {
		int idx = find(id);
		if (idx == -1)
			return; // didnt find
		m_requests[idx]->delWhenDone = true;
	}
}
