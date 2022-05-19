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

std::vector<int3> PathfindingManager::pathfind(int3 start, int3 end, float timeout) const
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
		if (timeout > 0 && elapsedSeconds > timeout)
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
				int cost = currentNode.cell->beginCost + adjacentCosts[i] * (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z) < mc.m_surfaceValue ? m_filledSpaceWeight : m_openSpaceWeight);
				if (adjacentIndex == end)
					cost = 0;
				gridCell = { cost, calcCellDistanceCost(adjacentIndex, end) * m_destinationWeight, currentNode.gridIndex, true };
				openList.push_back({ adjacentIndex, &grid[linearizeGridIndex(adjacentIndex, gridSize)] });
			}
			else // optimise path
			{
				int newBeginCost = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)].beginCost + adjacentCosts[i] * (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z) < mc.m_surfaceValue ? m_filledSpaceWeight : m_openSpaceWeight);
				if (newBeginCost < gridCell.beginCost)
				{
					gridCell.beginCost = newBeginCost;
					gridCell.previousCell = currentNode.gridIndex;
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

std::vector<float3> PathfindingManager::pathfind(float3 start, float3 end, float timeout)
{
	MarchingCubeHandler& mc = *getScene()->m_mc.get();
	float4x4 matrix = mc.getMatrix();
	float4x4 invMatrix = matrix.Invert();
	float3 gridSize((float)mc.m_sizeX, (float)mc.m_sizeY, (float)mc.m_sizeZ);
	start = float3::Transform(start, invMatrix) * gridSize;
	end = float3::Transform(end, invMatrix) * gridSize;
	int3 startCell = int3(Clamp<int>((int)start.x, 0, mc.m_sizeX - 1), Clamp<int>((int)start.y, 0, mc.m_sizeY - 1), Clamp<int>((int)start.z, 0, mc.m_sizeZ - 1));
	int3 endCell = int3(Clamp<int>((int)end.x, 0, mc.m_sizeX - 1), Clamp<int>((int)end.y, 0, mc.m_sizeY - 1), Clamp<int>((int)end.z, 0, mc.m_sizeZ - 1));
	std::vector<int3> cells = pathfind(startCell, endCell, timeout);
	std::vector<float3> points;
	points.resize(cells.size());
	for (size_t i = 0; i < cells.size(); i++)
		points[i] = float3::Transform(float3((float)cells[i].x, (float)cells[i].y, (float)cells[i].z) / gridSize, matrix);
	return points;
}

std::vector<int3> PathfindingManager::pathfind_edge(int3 start, int3 end, float timeout) const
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
		if (timeout > 0 && elapsedSeconds > timeout)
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
				int weight = m_openSpaceWeight; // default (open space)
				if (mc.isOnEdge(adjacentIndex))
					weight = m_edgeSpaceWeight; // on edge
				else if (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z) < mc.m_surfaceValue)
					weight = m_filledSpaceWeight; // in terrain
				// calc cost
				int cost = currentNode.cell->beginCost + adjacentCosts[i] * weight;
				if (adjacentIndex == end)
					cost = 0; // prioritize destination
				// add node to open list
				gridCell = { cost, calcCellDistanceCost(adjacentIndex, end) * m_destinationWeight, currentNode.gridIndex, true };
				openList.push_back({ adjacentIndex, &grid[linearizeGridIndex(adjacentIndex, gridSize)] });
			}
			else // optimise path
			{
				int newBeginCost = grid[linearizeGridIndex(currentNode.gridIndex, gridSize)].beginCost + adjacentCosts[i] * (mc.getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z) < mc.m_surfaceValue ? m_filledSpaceWeight : m_openSpaceWeight);
				if (newBeginCost < gridCell.beginCost)
				{
					gridCell.beginCost = newBeginCost;
					gridCell.previousCell = currentNode.gridIndex;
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

std::vector<float3> PathfindingManager::pathfind_edge(float3 start, float3 end, float timeout)
{
	MarchingCubeHandler& mc = *getScene()->m_mc.get();
	float4x4 matrix = mc.getMatrix();
	float4x4 invMatrix = matrix.Invert();
	float3 gridSize((float)mc.m_sizeX, (float)mc.m_sizeY, (float)mc.m_sizeZ);
	start = float3::Transform(start, invMatrix) * gridSize;
	end = float3::Transform(end, invMatrix) * gridSize;
	int3 startCell = int3(Clamp<int>((int)start.x, 0, mc.m_sizeX - 1), Clamp<int>((int)start.y, 0, mc.m_sizeY - 1), Clamp<int>((int)start.z, 0, mc.m_sizeZ - 1));
	int3 endCell = int3(Clamp<int>((int)end.x, 0, mc.m_sizeX - 1), Clamp<int>((int)end.y, 0, mc.m_sizeY - 1), Clamp<int>((int)end.z, 0, mc.m_sizeZ - 1));
	std::vector<int3> cells = pathfind_edge(startCell, endCell, timeout);
	std::vector<float3> points;
	points.resize(cells.size());
	for (size_t i = 0; i < cells.size(); i++)
		points[i] = float3::Transform(float3((float)cells[i].x, (float)cells[i].y, (float)cells[i].z) / gridSize, matrix);
	return points;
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

PathRequestIdentifier PathfindingManager::pushPathRequest(float3 start, float3 end, float timeout)
{
	m_requests.push_back(std::make_shared<PathRequest>());
	std::shared_ptr<PathRequest> request = m_requests.back();
	request->id = newRequestIdentifier();
	request->timeout = timeout;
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

		points.reserve(request->resource->points.size());
		for (int i = (int)request->resource->points.size() - 1; i >= 0; i--)
			points.push_back(request->resource->points[i]);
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
