#ifndef XMMesh_H
#define XMMesh_H

class XMMesh
{
public: 
	struct Vertex
	{
		DirectX::XMFLOAT3 position;
		DirectX::XMFLOAT2 texCoord;
		DirectX::XMFLOAT3 normal;
	};

private: 

	std::vector<Vertex> vertices; 

public: 
	XMMesh();
	~XMMesh();

	void setVertex(Vertex vert);
	void setVertices(std::vector<Vertex> newVertices);
	std::vector<Vertex> getVertices();


};

#endif