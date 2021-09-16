#include <fbxsdk.h>
#include <string>
#include "../../Graphics/Geometry/MADMesh.h"

class FbxLoader
{
private:
	
	void getVertexData(FbxNode * node, MADMesh* MadMesh); //Recursively extract the data from the fbx file

	//Utility functions
	DirectX::XMFLOAT2 getXMFLOAT2(fbxsdk::FbxVector2* fbxVec2);
	DirectX::XMFLOAT3 getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4);
	DirectX::XMFLOAT4 getXMFLOAT4(fbxsdk::FbxVector4 * fbxVec4);
	std::string nodeTypeEnumDecoder(int number); //If we want to print what node type was found

public:
	FbxLoader();
	~FbxLoader();

	void loadFbx(MADMesh* DXMesh, std::string name, std::string filepath);
};