#include "pch.h"
#include "FbxLoader.h"
#include "ErrorLogger.h"

bool FbxLoader::load(Mesh& mesh, std::string filepath)
{
	if(!loadFbx(mesh, "ImporterDefault", filepath))
		return false;
	mesh.setupFromData();
	return true;
}

bool FbxLoader::loadAnimation(Mesh& mesh, Bone& bone, std::string filepath)
{
	
	if (!loadFbxAnimation(mesh, bone, "ImporterDefault", filepath))
		return false;

	return true;
}

bool FbxLoader::loadFbx(Mesh& mesh, const std::string name, const std::string filepath)
{
	mesh.clear();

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
		ErrorLogger::logWarning("Error: " + filepath + " fbx import failed");
		return false;
	}

	//Clean up
	fbxImporter->Destroy();

	//Make sure there is no quads
	FbxGeometryConverter geometryConverter(fbxManager);
	geometryConverter.Triangulate(scene, true);

	//Pick out the data 
	FbxNode* rootNode = scene->GetRootNode();
	if (rootNode)
	{
		getVertexData(rootNode, &mesh);
	}
	else
	{
		ErrorLogger::log("Error: " + name + ": Root node not found ");
		return false;
	}
	return true;
}

bool FbxLoader::loadFbxAnimation(Mesh& mesh, Bone &bone, std::string name, std::string filepath)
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
		ErrorLogger::logWarning("Error: " + filepath + " fbx import failed");
		return false;
	}

	//Clean up
	fbxImporter->Destroy();

	//Make sure there is no quads
	FbxGeometryConverter geometryConverter(fbxManager);
	geometryConverter.Triangulate(scene, true);

	for (int i = 0; i < scene->GetSrcObjectCount<FbxAnimStack>(); i++)
	{
		FbxAnimStack* animationStack = scene->GetSrcObject<FbxAnimStack>(i);
		//Pick out the data 
		FbxNode* rootNode = scene->GetRootNode();
		if (rootNode)
		{
			getAnimationData(rootNode, animationStack, &bone, &mesh, scene);
		}
		else
		{
			ErrorLogger::log("Error: " + name + ": Root node not found ");
			return false;
		}
	}
	return true;


}
void FbxLoader::getAnimationData(FbxNode* node, FbxAnimStack* animationStack, Bone* bone, Mesh* XMMesh, FbxScene* scene)
{
	if (!node) //If no more children return
	{
		return;
	}

	FbxMesh* mesh = node->GetMesh();
	if (mesh) //If node has a mesh
	{
		const FbxVector4 lT = mesh->GetNode()->GetGeometricTranslation(FbxNode::eSourcePivot);
		const FbxVector4 lR = mesh->GetNode()->GetGeometricRotation(FbxNode::eSourcePivot);
		const FbxVector4 lS = mesh->GetNode()->GetGeometricScaling(FbxNode::eSourcePivot);

		FbxAMatrix geometryTransform = FbxAMatrix(lT, lR, lS);

		//Deformer- Bound to acts on the geometry changing its shape
		int nrOfDeformers = mesh->GetDeformerCount();
		for (int d = 0; d < nrOfDeformers; d++)
		{
			//The skin binds the geometry to the nodes( i.e bones)
			FbxSkin* skin = reinterpret_cast<FbxSkin*>(mesh->GetDeformer(d, FbxDeformer::eSkin));
			if (!skin)
				continue;

			//Go through the skin
			int nrOfClusters = skin->GetClusterCount();
			for (int c = 0; c < skin->GetClusterCount(); c++)
			{
				//1 cluster coresponds to one bone. 
				//The cluster links which vertices are affected and by which weight. Get link gets the bone (i.e a node)
				FbxCluster* cluster = skin->GetCluster(c);
				fbxsdk::FbxNode* fbxBone = cluster->GetLink();

				FbxAMatrix transformMatrix;
				FbxAMatrix transformLinkMatrix;
				FbxAMatrix globalBindposeInverseMatrix;

				cluster->GetTransformMatrix(transformMatrix);
				cluster->GetTransformLinkMatrix(transformLinkMatrix);
				globalBindposeInverseMatrix = transformLinkMatrix.Inverse() * transformMatrix * geometryTransform;
				bone->setInverseBindTransform(get4x4Matrix(globalBindposeInverseMatrix));


				//-----------------------------Pick out the weights -------------------------------------------------------------------------------------------------------------------
				AnimatedModel animatedModel;
				AnimatedModel::BoneData currentBones;
				//The controllpoints the cluster/bone affects
				int* vertexIndices = cluster->GetControlPointIndices();
				int nrOfIndices = cluster->GetControlPointIndicesCount();
				double* weights = cluster->GetControlPointWeights();
				cluster->GetControlPointWeights();
				for (int i = 0; i < nrOfIndices; i++)
				{
					currentBones = animatedModel.getBoneData(vertexIndices[i]); //If there is already bones set for this vertex we dont wan to overwrite them

					//If there is a bone weight that is not set yet, set this bone/cluster
					if (currentBones.weights.x == 0)
					{
						currentBones.weights.x = weights[i];
						currentBones.boneIds.x = cluster->GetLink()->GetUniqueID();
					}
					if (currentBones.weights.y == 0)
					{
						currentBones.weights.y = weights[i];
						currentBones.boneIds.y = cluster->GetLink()->GetUniqueID();
					}
					if (currentBones.weights.z == 0)
					{
						currentBones.weights.z = weights[i];
						currentBones.boneIds.z = cluster->GetLink()->GetUniqueID();
					}
					if (currentBones.weights.w == 0)
					{
						currentBones.weights.w = weights[i];
						currentBones.boneIds.w = cluster->GetLink()->GetUniqueID();
					}

					animatedModel.addBoneData(currentBones, vertexIndices[i]);
				}
				//------------------------------------------------------------------------------------------------------------------------------------------------
				
				
				
				
				//FbxAnimStack* animstack = scene->GetSrcObject<FbxAnimStack>(0);
				 //FbxString animstackname = animstack->GetName();
				 //FbxTakeInfo* takeinfo = scene->GetTakeInfo(animstackname);
				 //FbxTime start = takeinfo->mLocalTimeSpan.GetStart();
				 //FbxTime end = takeinfo->mLocalTimeSpan.GetStop();
				 //FbxLongLong animationlength = end.GetFrameCount(FbxTime::eFrames30) - start.GetFrameCount(FbxTime::eFrames30) + 1;
				 //Keyframe* anim;

				 //for (FbxLongLong i = start.GetFrameCount(FbxTime::eFrames30); i <= end.GetFrameCount(FbxTime::eFrames30); ++i)
				 //{
					// FbxTime time;
					// time.SetFrame(i, FbxTime::eFrames30);
					// anim = new Keyframe();
					// //anim->mFrameNum = i;
					// FbxAMatrix transformoffset = mesh->GetNode()->EvaluateGlobalTransform(1.0f) * geometryTransform;
					// (*anim)->mGlobalTransform = transformoffset.Inverse() * cluster->GetLink()->EvaluateGlobalTransform(time);
					// anim = &((*anim)->mNext);
				 //}
			}
		}


		//Recursion keep searching the children
		for (int i = 0; i < node->GetChildCount(); i++)
		{
			std::vector<Bone> boneChildren = bone->getChildren(); 
			getAnimationData(node->GetChild(i), animationStack, bone, XMMesh, scene);
		}



		//int nrOfLayers = animationStack->GetMemberCount<FbxAnimLayer>();
		//for (int i = 0; i < nrOfLayers; i++)
		//{
		//	FbxAnimLayer* animationLayer = animationStack->GetMember<FbxAnimLayer>(i);

		//	FbxAnimCurve* animationCurve = NULL;
		//	// Display general curves.
		//	
		//	float4x4 boneMatrix;
		//		bone->setId(node->GetUniqueID());
		//		float3 position;
		//		
		//		animationCurve = node->LclTranslation.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_X);
		//		position.x = animationCurve->GetValue(i);
		//		animationCurve = node->LclTranslation.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_Y);
		//		position.y = animationCurve->GetValue(i);
		//		animationCurve = node->LclTranslation.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_Z);
		//		position.z = animationCurve->GetValue(i);

		//	
		//		float3 rotation;
		//		animationCurve = node->LclRotation.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_X);
		//		rotation.x = animationCurve->GetValue(i);
		//		animationCurve = node->LclRotation.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_Y);
		//		rotation.y = animationCurve->GetValue(i);
		//		animationCurve = node->LclRotation.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_Z);
		//		rotation.z = animationCurve->GetValue(i);
		//
		//		animationCurve = node->LclScaling.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_X);
		//		animationCurve = node->LclScaling.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_Y);
		//		animationCurve = node->LclScaling.GetCurve(animationLayer, FBXSDK_CURVENODE_COMPONENT_Z);

		//		//Do we want keys?
		//		std::vector<FbxAnimCurveKey> key;
		//		animationCurve = animationLayer->Weight.GetCurve(animationLayer, true); //Get weighted curve
		//		int keyCount = animationCurve->KeyGetCount(); 
		//		for (int i = 0; i < keyCount; i++)
		//		{
		//			key.push_back(animationCurve->KeyGet(i));
		//		}
		//		

		//	
		//	for (int modelCount = 0; modelCount < node->GetChildCount(); modelCount++) // Need to do this recusively need to divide into functions
		//	{
		//		
		//	}


		//FbxTime time;
		//std::vector<FbxAnimCurveKey> key;
		//FbxAnimCurve* animationCurve;
		//FbxAnimStack* animationStack = FbxAnimStack::Create(currentScene, "Stack001");
		//FbxAnimLayer* animationLayer = FbxAnimLayer::Create(currentScene, "Base Layer");
		//animationStack->AddMember(animationLayer);

		//FbxAnimCurveNode* animationNode = animationLayer->CreateCurveNode(animationLayer->Weight);
		//if (animationNode)
		//{
		//	int i = animationNode->GetChannelsCount();
		//}

		//animationCurve = animationLayer->Weight.GetCurve(animationLayer, true); //Get weighted curve
		//int keyCount = animationCurve->KeyGetCount(); 
		//for (int i = 0; i < keyCount; i++)
		//{
		//	key.push_back(animationCurve->KeyGet(i));
		//}
		//

		/*animationNode->ContentReadFrom();
		animationNode->GetCurve();*/

	}
}

void FbxLoader::getBones(FbxNode* node, Bone* parentBone)
{
	if (!node) //If no more children return
	{
		return;
	}

	Bone* bone = nullptr;
	if (node->GetNodeAttribute() && node->GetNodeAttribute()->GetAttributeType() && node->GetNodeAttribute()->GetAttributeType() == FbxNodeAttribute::eSkeleton)
	{
		
			
			//Create bone
			bone = new Bone();
			//set unique id

			// if parent set child
			

			bone->setId(node->GetUniqueID());
			if(parentBone)
			parentBone->addChild(bone);
		
	}

	for (int i = 0; i < node->GetChildCount(); i++)
	{
		getBones(node->GetChild(i), bone);
	}
}

void FbxLoader::getKeyframes(Animation* animation)
{
}

FbxLoader::FbxLoader()
{
}

void FbxLoader::getVertexData(FbxNode* node, Mesh* XMMesh)
{
	if (!node) //If no more children return
	{
		return;
	}

	FbxMesh* mesh = node->GetMesh();
	if (mesh) //If node has a mesh
	{
		//----------------- Variables ------------------------------------------------------------------------
		Mesh::Vertex currentVertex;
		Mesh::Material currentMaterial;
		fbxsdk::FbxVector4* positionsVector;
		fbxsdk::FbxGeometryElementNormal* elementNormal;
		fbxsdk::FbxGeometryElementUV* elementUV;
		fbxsdk::FbxGeometryElementMaterial* elementMaterial;
		//----------------------------------------------------------------------------------------------------

		//Parse the data from the fbx 
		positionsVector = mesh->GetControlPoints(); ////This is vertex xyz coordinates
		elementNormal = mesh->GetElementNormal();
		elementUV = mesh->GetElementUV();
		elementMaterial = mesh->GetElementMaterial();


		//Should finish this to be able to read all kind of files but not necesary exactly right now
		/*
		fbxsdk::FbxLayerElement::EMappingMode mappingType = elementNormal->GetMappingMode();
		if (mappingType == fbxsdk::FbxLayerElement::EMappingMode::eByPolygonVertex) //There will be one mapping coordinate for each vertex, for every polygon of which it is a part.This means that a vertex will have as many mapping coordinates as polygons of which it is a part.
		{
			//mesh->GetPolygonVertexNormal();
		}
		else if (mappingType == fbxsdk::FbxLayerElement::EMappingMode::eByControlPoint) //There will be one mapping coordinate for each surface control point / vertex.
		{

		}
		else if (mappingType == fbxsdk::FbxLayerElement::EMappingMode::eByPolygon) //There can be only one mapping coordinate for the whole polygon.
		{

		}
		else
		{
			ErrorLogger::log("Error: Cant parse this mesh' normals, unkown mapping mode");
		}*/

		//Get indices for vertex positions
		int* indices = mesh->GetPolygonVertices();
		int nrOfPolygons = mesh->GetPolygonCount();
		int nrOfIndices = nrOfPolygons * 3;


		//Pick out the data for each vertex and push to mesh
		for (int i = 0; i < nrOfIndices; i++)
		{
			//set vertex buffer (position, normal, UV)
			currentVertex.position = getXMFLOAT3(&positionsVector[indices[i]]);
			currentVertex.normal = getXMFLOAT3ref(elementNormal->GetDirectArray().GetAt(i));
			int UVIndex = elementUV->GetIndexArray().GetAt(i);
			currentVertex.texCoord = getXMFLOAT2ref(elementUV->GetDirectArray().GetAt(UVIndex));

			XMMesh->addVertex(currentVertex);
			int poly = (int)floor((float)i / 3.f);
			int materialIndex = elementMaterial->GetIndexArray().GetAt(poly); // if getAt(0) it will give me materialID for polygon 0?


			FbxSurfaceMaterial* material = mesh->GetNode()->GetMaterial(materialIndex);
			if (material->GetClassId().Is(FbxSurfacePhong::ClassId))
			{
				fbxsdk::FbxDouble3 color = ((FbxSurfacePhong*)material)->Diffuse;
				currentMaterial.color = DirectX::XMFLOAT4((float)color[0], (float)color[1], (float)color[2], 1.f);

				fbxsdk::FbxDouble3 specular = ((FbxSurfacePhong*)material)->Specular;
				currentMaterial.specular = DirectX::XMFLOAT4((float)specular[0], (float)specular[1], (float)specular[2], 1.f);

				XMMesh->addMatertial(currentMaterial);
			}
			else if (material->GetClassId().Is(FbxSurfaceLambert::ClassId))
			{
				fbxsdk::FbxDouble3 color = ((FbxSurfaceLambert*)material)->Diffuse;
				currentMaterial.color = DirectX::XMFLOAT4((float)color[0], (float)color[1], (float)color[2], 1);
				currentMaterial.specular = DirectX::XMFLOAT4(0.f, 0.f, 0.f, 1.f);//What value to put?
				XMMesh->addMatertial(currentMaterial);
			}
		}
	}

	//Recursion keep searching the children
	for (int i = 0; i < node->GetChildCount(); i++)
	{
		getVertexData(node->GetChild(i), XMMesh);
	}
}



//Translates a FbxVector2 to a DirectX XMFloat2 
DirectX::XMFLOAT2 FbxLoader::getXMFLOAT2(fbxsdk::FbxVector2* fbxVec2)
{
	DirectX::XMFLOAT2 XMFloat2;
	XMFloat2.x = (float)fbxVec2->mData[0];
	XMFloat2.y = (float)fbxVec2->mData[1];

	return XMFloat2;
}

DirectX::XMFLOAT2 FbxLoader::getXMFLOAT2ref(const fbxsdk::FbxVector2& fbxVec2)
{
	DirectX::XMFLOAT2 XMFloat2;
	XMFloat2.x = (float)fbxVec2[0];
	XMFloat2.y = (float)fbxVec2[1];

	return XMFloat2;
}

//Translates a FbxVector4 to a DirectX XMFloat3 
DirectX::XMFLOAT3 FbxLoader::getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4)
{
	DirectX::XMFLOAT3 XMFloat3;
	XMFloat3.x = (float)fbxVec4->mData[0];
	XMFloat3.y = (float)fbxVec4->mData[1];
	XMFloat3.z = (float)fbxVec4->mData[2];

	return XMFloat3;
}

//Translates a FbxVector4 to a DirectX XMFloat3 
DirectX::XMFLOAT3 FbxLoader::getXMFLOAT3ref(const fbxsdk::FbxVector4& fbxVec4)
{
	DirectX::XMFLOAT3 XMFloat3;
	XMFloat3.x = (float)fbxVec4[0];
	XMFloat3.y = (float)fbxVec4[1];
	XMFloat3.z = (float)fbxVec4[2];

	return XMFloat3;
}

//Translates a FbxVector4 to a DirectX XMFloat4
DirectX::XMFLOAT4 FbxLoader::getXMFLOAT4(fbxsdk::FbxVector4* fbxVec4)
{
	DirectX::XMFLOAT4 XMFloat4;
	XMFloat4.x = (float)fbxVec4->mData[0];
	XMFloat4.y = (float)fbxVec4->mData[1];
	XMFloat4.z = (float)fbxVec4->mData[2];
	XMFloat4.w = (float)fbxVec4->mData[3];

	return XMFloat4;
}

DirectX::XMFLOAT4 FbxLoader::getXMFLOAT4ref(const fbxsdk::FbxVector4& fbxVec4)
{
	DirectX::XMFLOAT4 XMFloat4;
	XMFloat4.x = (float)fbxVec4[0];
	XMFloat4.y = (float)fbxVec4[1];
	XMFloat4.z = (float)fbxVec4[2];
	XMFloat4.w = (float)fbxVec4[3];

	return XMFloat4;
}

std::string FbxLoader::nodeTypeEnumDecoder(int number)
{
	std::string enumName;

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

float4x4 FbxLoader::get4x4Matrix(fbxsdk::FbxAMatrix aMatrix)
{
	float4x4 matrix(aMatrix[0][0], aMatrix[0][1], aMatrix[0][2], aMatrix[0][3],
					aMatrix[1][0], aMatrix[1][1], aMatrix[1][2], aMatrix[1][3],
					aMatrix[2][0], aMatrix[2][1], aMatrix[2][2], aMatrix[2][3], 
					aMatrix[3][0], aMatrix[3][1], aMatrix[3][2], aMatrix[3][3] );
	

	return matrix;
}




