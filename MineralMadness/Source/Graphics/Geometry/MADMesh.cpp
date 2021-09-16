#include "pch.h"
#include "MADMesh.h"

MADMesh::MADMesh()
{
}

MADMesh::~MADMesh()
{
}

void MADMesh::setVertex(MADMesh::Vertex vert)
{
	vertices.push_back(vert);
}

void MADMesh::setVertices(std::vector<MADMesh::Vertex> newVertices)
{
	vertices.insert(vertices.end(), newVertices.begin(), newVertices.end());
}

std::vector<MADMesh::Vertex> MADMesh::getMesh()
{
	return vertices;
}
