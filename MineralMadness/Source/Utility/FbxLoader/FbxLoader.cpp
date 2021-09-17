#include "pch.h"
#include "pch.h"
#include "FbxLoader.h"
#include "../ErrorLogger/ErrorLogger.h"

FbxLoader::FbxLoader()
{

}

FbxLoader::~FbxLoader()
{

}

void FbxLoader::loadFbx(XMMesh* madMesh, const std::string name, const std::string filepath)
{
	//Create manager, empty scene and importer - Change to smart pointers?
	FbxManager* fbxManager = FbxManager::Create();
	FbxScene* scene = FbxScene::Create(fbxManager, "");
	FbxImporter* fbxImporter = FbxImporter::Create(fbxManager, name.c_str());
	
	//Import the data from the fbx file and store in the scene
	bool importStatus;
	fbxImporter->Initialize(filepath.c_str());
	importStatus = fbxImporter->Import(scene);
	if (importStatus == false)
	{
		ErrorLogger::log("Error: " + name +  " import failed");
	}

	//Clean up
	fbxImporter->Destroy();

	//Pick out the data 
	FbxNode* rootNode = scene->GetRootNode();
	if (rootNode)
	{
		getVertexData(rootNode, madMesh);

	}
	else
	{
		ErrorLogger::log("Error: " + name + ": Root node not found ");
	}
	
}


void FbxLoader::getVertexData(FbxNode* node, XMMesh* madMesh)
{
	if (!node ) //If no more children return
	{
		return;
	}

	FbxMesh* mesh = node->GetMesh();
	if(mesh) //If node has a mesh
	{
		//----------------- Variables ------------------------------------------------------------------------
		//vector<MADMesh::Vertex> nodeVertexData;
		XMMesh::Vertex currentVertex;

		fbxsdk::FbxVector4* positionsVector;

		//Normals - There is probably a better way to do this but this is to extract normals 
		fbxsdk::FbxGeometryElementNormal* elementNormal;
		fbxsdk::FbxLayerElementArrayTemplate<fbxsdk::FbxVector4>* layerElementNormals;
		fbxsdk::FbxVector4* normalsVector;

		//Tangents - There is probably a better way to do this but this is to extract tangents
		fbxsdk::FbxGeometryElementTangent* elementTangent;
		fbxsdk::FbxLayerElementArrayTemplate<fbxsdk::FbxVector4>* layerElementTangents;
		fbxsdk::FbxVector4* tangentsVector;

		//UV - There is probably a better way to do this but this is to extract UV
		FbxStringList UVSetNameList;
		fbxsdk::FbxGeometryElementUV* elementUV;
		fbxsdk::FbxVector2* UVVector;
		//----------------------------------------------------------------------------------------------------

		//Parse the data from the fbx and add to the vertex vector
		positionsVector = mesh->GetControlPoints(); ////Extract vertex position, this is vertex xyz coordinates

		//Extract vertex normal
		elementNormal = mesh->GetElementNormal();
		layerElementNormals = &elementNormal->GetDirectArray();
		normalsVector = new fbxsdk::FbxVector4(layerElementNormals->GetFirst().mData[0], layerElementNormals->GetFirst().mData[1], layerElementNormals->GetFirst().mData[2], layerElementNormals->GetFirst().mData[3]);

		//Extract vertex UV
		mesh->GetUVSetNames(UVSetNameList);
		elementUV = mesh->GetElementUV(UVSetNameList[0]);
		UVVector = new fbxsdk::FbxVector2(elementUV->GetDirectArray().GetAt(0).mData[0], elementUV->GetDirectArray().GetAt(0).mData[1]);

		//No tangent for now
		////Exctract vertex tangent - Did not find a tangent dont know yet if this works 
		//if (elementTangent = mesh->GetElementTangent())
		//{
		//	layerElementTangents = &elementTangent->GetDirectArray();
		//	tangentsVector = new fbxsdk::FbxVector4(layerElementTangents->GetFirst().mData[0], layerElementTangents->GetFirst().mData[1], layerElementTangents->GetFirst().mData[2], layerElementTangents->GetFirst().mData[3]);
		//	currentVertex.tangent = getXMFLOAT3(tangentsVector);
		//	delete tangentsVector;
		//}

		//Fill vertexData with the extracted data and push it to the mesh
		int vertexSize = mesh->GetControlPointsCount();
		for (int i = 0; i < vertexSize; i++)
		{
			currentVertex.position = getXMFLOAT3(&positionsVector[i]);
			currentVertex.normal = getXMFLOAT3(&normalsVector[i]);
			currentVertex.texCoord = getXMFLOAT2(&UVVector[i]);

			madMesh->setVertex(currentVertex);
		}
			//Clean up
			delete normalsVector;
			delete UVVector;
	}

	//Recursion keep searching the children
	for (int i = 0; i < node->GetChildCount(); i++)
	{
		getVertexData(node->GetChild(i), madMesh);
	}
}

//Translates a FbxVector2 to a DirectX XMFloat2 
DirectX::XMFLOAT2 FbxLoader::getXMFLOAT2(fbxsdk::FbxVector2* fbxVec2)
{
	DirectX::XMFLOAT2 XMFloat2;
	XMFloat2.x = fbxVec2->mData[0];
	XMFloat2.y = fbxVec2->mData[1];

	return XMFloat2;
}

//Translates a FbxVector4 to a DirectX XMFloat3 
DirectX::XMFLOAT3 FbxLoader::getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4)
{
	DirectX::XMFLOAT3 XMFloat3;
	XMFloat3.x = fbxVec4->mData[0];
	XMFloat3.y = fbxVec4->mData[1];
	XMFloat3.z = fbxVec4->mData[2];
	
	return XMFloat3;
}

//Translates a FbxVector4 to a DirectX XMFloat4
DirectX::XMFLOAT4 FbxLoader::getXMFLOAT4(fbxsdk::FbxVector4 * fbxVec4)
{
	DirectX::XMFLOAT4 XMFloat4;
	XMFloat4.x = fbxVec4->mData[0];
	XMFloat4.y = fbxVec4->mData[1];
	XMFloat4.z = fbxVec4->mData[2];
	XMFloat4.w = fbxVec4->mData[3];

	return XMFloat4;
}

std::string FbxLoader::nodeTypeEnumDecoder(int number)
{
	string enumName;

	if (number == 0)
	{
		enumName = "eUnknown";
	}
	else if (number == 1)
	{
		enumName = "eNull";
	}
	else if (number == 2)
	{
		enumName = "eMarker";
	}
	else if (number == 3)
	{
		enumName = "eSkeleton";
	}
	else if (number == 4)
	{
		enumName = "eMesh";
	}
	else if (number == 5)
	{
		enumName = "eNurbs";
	}
	else if (number == 6)
	{
		enumName = "ePatch";
	}
	else if (number == 7)
	{
		enumName = "eCamera";
	}
	else if (number == 8)
	{
		enumName = "eCameraStereo";
	}
	else if (number == 9)
	{
		enumName = "eCameraSwitcher";
	}
	else if (number == 10)
	{
		enumName = "eLight";
	}
	else if (number == 11)
	{
		enumName = "eOpticalReference";
	}
	else if (number == 12)
	{
		enumName = "eOpticalMarker";
	}
	else if (number == 13)
	{
		enumName = "eNurbsCurve";
	}
	else if (number == 14)
	{
		enumName = "eTrimNurbsSurface";
	}
	else if (number == 15)
	{
		enumName = "eBoundary";
	}
	else if (number == 16)
	{
		enumName = "eNurbsSurface";
	}
	else if (number == 17)
	{
		enumName = "eShape";
	}
	else if (number == 18)
	{
		enumName = "eLODGroup";
	}
	else if (number == 19)
	{
		enumName = "eSubDiv";
	}
	else if (number == 20)
	{
		enumName = "eCachedEffect";
	}
	else if (number == 21)
	{
		enumName = "eLine";
	}

	return enumName;
}




