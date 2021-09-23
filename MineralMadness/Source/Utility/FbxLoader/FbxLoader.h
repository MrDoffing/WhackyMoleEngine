#ifndef FBXLOADER_H
#define FBXLOADER_H

#pragma once
#pragma warning( push )

#pragma warning( disable : 26495 )
#pragma warning( disable : 26451 )
#include <fbxsdk.h>

#pragma warning( pop )
#include "../../Graphics/Geometry/XMMesh.h"

class FbxLoader
{
private:
	void getVertexData(FbxNode* node, XMMesh* XMMesh); //Recursively extract the data from the fbx file

	//Utility functions
	DirectX::XMFLOAT2 getXMFLOAT2(fbxsdk::FbxVector2* fbxVec2);
	DirectX::XMFLOAT2 getXMFLOAT2ref(const fbxsdk::FbxVector2& fbxVec2);
	DirectX::XMFLOAT3 getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4);
	DirectX::XMFLOAT3 getXMFLOAT3ref(const fbxsdk::FbxVector4& fbxVec4);
	DirectX::XMFLOAT4 getXMFLOAT4(fbxsdk::FbxVector4 * fbxVec4);
	DirectX::XMFLOAT4 getXMFLOAT4ref(const fbxsdk::FbxVector4& fbxVec4);
	std::string nodeTypeEnumDecoder(int number); //If we want to print what node type was found

public:
	FbxLoader();
	~FbxLoader();

	void loadFbx(std::shared_ptr<XMMesh> XMMesh, std::string name, std::string filepath);

};

#endif // !FBXLOADER