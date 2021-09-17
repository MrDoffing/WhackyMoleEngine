#include "pch.h"
#include "XMMesh.h"

XMMesh::XMMesh()
{
}

XMMesh::~XMMesh()
{
}

void XMMesh::setVertex(XMMesh::Vertex vert)
{
	vertices.push_back(vert);
}

void XMMesh::setVertices(std::vector<XMMesh::Vertex> newVertices)
{
	vertices.insert(vertices.end(), newVertices.begin(), newVertices.end());
}

std::vector<XMMesh::Vertex> XMMesh::getVertices()
{
	return vertices;
}
