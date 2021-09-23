#pragma once
#include "Mesh.h"

/*
Loads FBX files. 
Is a pure static class. (no constructor available, use static methods)
*/
class FbxLoader
{
private:
	static void getVertexData(FbxNode* node, Mesh* XMMesh); //Recursively extract the data from the fbx file

	//Utility functions
	static DirectX::XMFLOAT2 getXMFLOAT2(fbxsdk::FbxVector2* fbxVec2);
	static DirectX::XMFLOAT2 getXMFLOAT2ref(const fbxsdk::FbxVector2& fbxVec2);
	static DirectX::XMFLOAT3 getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4);
	static DirectX::XMFLOAT3 getXMFLOAT3ref(const fbxsdk::FbxVector4& fbxVec4);
	static DirectX::XMFLOAT4 getXMFLOAT4(fbxsdk::FbxVector4 * fbxVec4);
	static DirectX::XMFLOAT4 getXMFLOAT4ref(const fbxsdk::FbxVector4& fbxVec4);
	static std::string nodeTypeEnumDecoder(int number); //If we want to print what node type was found

	static void loadFbx(std::shared_ptr<Mesh> mesh, std::string name, std::string filepath);

	FbxLoader();

public:

	static std::shared_ptr<Mesh> load(std::string filepath);

};