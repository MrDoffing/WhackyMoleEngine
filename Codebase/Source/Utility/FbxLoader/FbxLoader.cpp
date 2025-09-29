#include "pch.h"
#include "FbxLoader.h"
#include "ErrorLogger.h"

std::mutex FbxLoader::s_fbxMutex;

bool FbxLoader::load(Mesh& mesh, std::string filepath)
{
	s_fbxMutex.lock();
	bool loaded = loadFbx(mesh, "ImporterDefault", filepath);
	s_fbxMutex.unlock();

	if (!loaded)
		return false;
	mesh.setupFromData();
	return true;
}

bool FbxLoader::loadFbx(Mesh& mesh, const std::string name, const std::string filepath)
{
	mesh.clear();

	//Create manager, empty scene and importer - Change to smart pointers?
	static FbxManager* fbxManager = FbxManager::Create();
	static FbxScene* scene = FbxScene::Create(fbxManager, "");		// creating new ones took a lot of performance (about 60% as much as the import function) Tried reusing just one and that seems to work so far. If causes problems, just remove "static"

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

	//{
		////Make sure there is no quads								// runtime triangulation took up about 60% of previous total load time. (about 260% as much as the importing itself)
		//FbxGeometryConverter geometryConverter(fbxManager);		// We now triangulate before exporting from blender. 
		//geometryConverter.Triangulate(scene, true);				// Below in case we need to triangulate a lot of files again

		//// set some IOSettings options										
		//FbxIOSettings* ios = FbxIOSettings::Create(fbxManager, IOSROOT);
		//ios->SetBoolProp(EXP_FBX_MATERIAL, true);
		//ios->SetBoolProp(EXP_FBX_TEXTURE, true);
		//FbxExporter* fbxExporter = FbxExporter::Create(fbxManager, ("tri_"+name).c_str());
		//bool exportStatus = fbxExporter->Initialize(filepath.c_str(), -1, ios);
		//fbxExporter->Export(scene);
		//fbxExporter->Destroy();
	//}

	auto axesSystem = FbxAxisSystem(FbxAxisSystem::eDirectX);
	axesSystem.DeepConvertScene(scene);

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
		fbxsdk::FbxArray<fbxsdk::FbxVector4> normalsVector;
		fbxsdk::FbxGeometryElementNormal* elementNormal;
		fbxsdk::FbxGeometryElementUV* elementUV;
		fbxsdk::FbxGeometryElementMaterial* elementMaterial;
		//----------------------------------------------------------------------------------------------------

		//Parse the data from the fbx 
		positionsVector = mesh->GetControlPoints(); ////This is vertex xyz coordinates
		mesh->GetPolygonVertexNormals(normalsVector);
		//elementNormal = mesh->GetElementNormal(); //Get normals like this if MappingInformationType: "ByPolygonVertex" ReferenceInformationType: "Direct"
		elementUV = mesh->GetElementUV();
		elementMaterial = mesh->GetElementMaterial();


		//Get indices for vertex positions
		int* indices = mesh->GetPolygonVertices();
		fbxsdk::FbxLayerElementArrayTemplate<int>* normalIndices;
		mesh->GetNormalsIndices(&normalIndices);
		int nrOfPolygons = mesh->GetPolygonCount();
		int nrOfIndices = nrOfPolygons * 3;
		XMMesh->setMappingSize(mesh->GetControlPointsCount());

		//Pick out the data for each vertex and push to mesh
		XMMesh->getVertexBuffer().reserve(XMMesh->getVertexBuffer().size() + nrOfIndices);
		XMMesh->getMaterialVertexBuffer().reserve(XMMesh->getMaterialVertexBuffer().size() + nrOfIndices);
		for (int i = 0; i < nrOfIndices; i++)
		{
			//Maps controllpoint indices to the index of the vertexBuffer. 
			//Needed to put the correct weight paired with the correct vertex point/index in the shader. 
			//Used in the weight set up in getAnimationData()
			XMMesh->setControllPointMapping(indices[i], i);

			//set vertex buffer (position, normal, UV)
			currentVertex.position = getXMFLOAT3(&positionsVector[indices[i]]);
			currentVertex.normal = getXMFLOAT3(&normalsVector[i]); //getXMFLOAT3ref(elementNormal->GetDirectArray().GetAt(i)); //Get normals like this if MappingInformationType: "ByPolygonVertex" ReferenceInformationType: "Direct"
			if (elementUV)
			{
				int UVIndex = elementUV->GetIndexArray().GetAt(i);
				currentVertex.texCoord = getXMFLOAT2ref(elementUV->GetDirectArray().GetAt(UVIndex));
			}
			XMMesh->addVertex(currentVertex);

			int poly = (int)floor((float)i / 3.f);
			int materialIndex = elementMaterial->GetIndexArray().GetAt(poly);

			FbxSurfaceMaterial* material = mesh->GetNode()->GetMaterial(materialIndex);
			if (material->GetClassId().Is(FbxSurfacePhong::ClassId))
			{
				FbxSurfacePhong* material_phong = static_cast<FbxSurfacePhong*>(material);

				fbxsdk::FbxDouble3 color = material_phong->Diffuse;
				currentMaterial.color = DirectX::XMFLOAT4((float)color[0], (float)color[1], (float)color[2], 1.f);

				//fbxsdk::FbxDouble3 specular = material_phong->Specular;
				//currentMaterial.specular = DirectX::XMFLOAT4((float)specular[0], (float)specular[1], (float)specular[2], 1.f);
				fbxsdk::FbxDouble shininess = material_phong->Shininess;
				currentMaterial.roughness = (float)shininess; // i dont know if they mean roughness with this
				currentMaterial.metallicness = 0.f;
				fbxsdk::FbxDouble3 emissionF3 = material_phong->Emissive;
				fbxsdk::FbxDouble emissionF = material_phong->EmissiveFactor;
				currentMaterial.emission = DirectX::XMFLOAT4((float)emissionF3[0] * (float)emissionF, (float)emissionF3[1] * (float)emissionF, (float)emissionF3[2] * (float)emissionF, 1.f);

				XMMesh->addVertexMatertial(currentMaterial);
			}
			else if (material->GetClassId().Is(FbxSurfaceLambert::ClassId))
			{
				FbxSurfaceLambert* material_lambert = static_cast<FbxSurfaceLambert*>(material);
				fbxsdk::FbxDouble3 color = material_lambert->Diffuse;
				currentMaterial.color = DirectX::XMFLOAT4((float)color[0], (float)color[1], (float)color[2], 1);
				currentMaterial.roughness = 0.5f;
				currentMaterial.metallicness = 0.f;
				currentMaterial.emission = float4(0, 0, 0, 0);
				XMMesh->addVertexMatertial(currentMaterial);
			}
		}
	}

	//Recursion keep searching the children
	for (int i = 0; i < node->GetChildCount(); i++)
	{
		getVertexData(node->GetChild(i), XMMesh);
	}
}

bool FbxLoader::loadAnimation(AnimatedModel& model, std::string filepath)
{
	s_fbxMutex.lock();
	bool loaded = loadFbxAnimation(model, "ImporterDefault", filepath);
	s_fbxMutex.unlock();

	if (!loaded)
		return false;
	model.setupFromData();
	return true;
}

bool FbxLoader::loadFbxAnimation(AnimatedModel& model, std::string name, std::string filepath)
{
	//Create manager, empty scene and importer - Change to smart pointers?
	static FbxManager* fbxManager = FbxManager::Create();
	static FbxScene* scene = FbxScene::Create(fbxManager, "");
	FbxImporter* fbxImporter = FbxImporter::Create(fbxManager, name.c_str());

	//Import the data from the fbx file and store in the scene
	bool importStatus;
	fbxImporter->Initialize(filepath.c_str());
	importStatus = fbxImporter->Import(scene);
	if (importStatus == false)
	{
		ErrorLogger::logWarning("(FBxLoader/loadFbxAnimation)Error: " + filepath + " fbx import failed");
		return false;
	}
	//Clean up
	fbxImporter->Destroy();

	auto axesSystem = FbxAxisSystem(FbxAxisSystem::eDirectX);
	axesSystem.DeepConvertScene(scene);

	//Pick out the data 
	FbxNode* rootNode = scene->GetRootNode();
	if (rootNode)
	{
		getBones(rootNode, model.getRootBone(), model);
		getVertexData(rootNode, &model);
		getAnimationData(rootNode, &model, scene);
		model.getBoneCount();
	}
	else
	{
		ErrorLogger::log("Error: " + name + ": Root node not found ");
		return false;
	}

	return true;
}

void FbxLoader::getBones(FbxNode* node, Bone* parentBone, AnimatedModel& model)
{
	if (!node) //If no more children return
	{
		return;
	}
	Bone* bone = nullptr;
	if (node->GetNodeAttribute() && node->GetNodeAttribute()->GetAttributeType() == FbxNodeAttribute::eSkeleton)
	{
		//If rootbone found
		fbxsdk::FbxSkeleton* skeleton = (fbxsdk::FbxSkeleton*)node;
		if (skeleton->IsSkeletonRoot() && model.getRootBone() == nullptr)
		{
			std::shared_ptr<Bone> rootBone = std::make_shared<Bone>();
			rootBone->setId((int)node->GetUniqueID());
			rootBone->setIndex(model.getBoneCount());
			model.addBoneCount(1);
			model.setRootBone(rootBone);
			rootBone->setName(node->GetName());
			rootBone->setParent(nullptr);
			parentBone = rootBone.get();
		}
		else //Set the child bones
		{
			if (parentBone)
			{
				bone = new Bone();
				std::cout << "Bone Name: " << node->GetName() << std::endl;
				std::cout << "Bone ID: " << model.getBoneCount() << std::endl;
				bone->setId((int)node->GetUniqueID());
				bone->setIndex(model.getBoneCount());
				bone->setName(node->GetName());
				bone->setParent(parentBone);
				model.addBoneCount(1);
				parentBone->addChild(bone);
			}
		}
	}

	for (int i = 0; i < node->GetChildCount(); i++)
	{
		if (bone == nullptr)
		{
			bone = parentBone;
		}
		getBones(node->GetChild(i), bone, model);
	}
}

void FbxLoader::getAnimationData(FbxNode* node, AnimatedModel* model, FbxScene* scene)
{
	//If no more children return
	if (!node) {
		return;
	}

	FbxMesh* mesh = node->GetMesh();
	if (mesh) //If node has a mesh
	{
		const FbxVector4 lT = mesh->GetNode()->GetGeometricTranslation(FbxNode::eSourcePivot);
		const FbxVector4 lR = mesh->GetNode()->GetGeometricRotation(FbxNode::eSourcePivot);
		const FbxVector4 lS = mesh->GetNode()->GetGeometricScaling(FbxNode::eSourcePivot);
		FbxAMatrix geometryTransform = FbxAMatrix(lT, lR, lS); //Global transform in the fbx scene 

		model->reserveBoneVertexBuffer(mesh->GetPolygonVertexCount());

		//Deformer- Bound to act on the geometry changing its shape
		int nrOfDeformers = mesh->GetDeformerCount();
		for (int d = 0; d < nrOfDeformers; d++)
		{
			//The skin binds the geometry to the nodes( i.e bones)
			FbxSkin* skin = reinterpret_cast<FbxSkin*>(mesh->GetDeformer(d, FbxDeformer::eSkin));
			if (!skin)
				continue;

			//Go through the skin
			int nrOfClusters = skin->GetClusterCount();
			for (int c = 0; c < nrOfClusters; c++)
			{
				//1 cluster coresponds to one bone. 
				//The cluster links which vertices are affected and by which weight. Get link gets the bone (i.e a node)
				FbxCluster* cluster = skin->GetCluster(c);
				fbxsdk::FbxNode* fbxBone = cluster->GetLink();
				int boneId = (int)fbxBone->GetUniqueID();
				//------------------------- Extract inversebind matrix ----------------------------------------------------------------------------------------------
				FbxAMatrix transformMatrix;
				FbxAMatrix transformLinkMatrix;
				FbxAMatrix globalBindposeInverseMatrix;

				cluster->GetTransformMatrix(transformMatrix); //Global transform of the mesh at the binding moment
				cluster->GetTransformLinkMatrix(transformLinkMatrix); //Link = bone. Global Transform of the bone  
				globalBindposeInverseMatrix = transformLinkMatrix.Inverse() * transformMatrix * geometryTransform;

				int boneIndex; //The index in the cbuffer bonematrix array
				Bone* bone = nullptr;
				bone = getBoneFromIdRecursiveSearch(model->getRootBone(), boneId);
				if (bone != nullptr)
				{
					bone->setInverseBindTransform(get4x4Matrix(globalBindposeInverseMatrix));
					boneIndex = bone->getIndex();
					model->addInverseBind(get4x4Matrix(globalBindposeInverseMatrix), boneIndex);
					//-----------------------------Pick out the weights -------------------------------------------------------------------------------------------------------------------

						//The controllpoints the cluster/bone affects
					int* vertexIndices = cluster->GetControlPointIndices();
					int nrOfIndices = cluster->GetControlPointIndicesCount();
					double* weights = cluster->GetControlPointWeights();

					//For each bone in the cluster, pick out the weights and the controllPoint/vertexPoints the bone affects. 
					for (int i = 0; i < nrOfIndices; i++)
					{
						double weight = weights[i];
						model->addBoneData(vertexIndices[i], (float)weight, boneIndex);
					}
				}
				else
				{
					std::cout << "Bone wasnt found, " << fbxBone->GetName() << std::endl;
				}
			}

			//------------------------- Pick out keyframes -----------------------------------------------------------------------------------------
			for (int a = 0; a < scene->GetSrcObjectCount<FbxAnimStack>(); a++) //Pick out the animations from the animationstack
			{
				FbxAnimStack* animationStack = scene->GetSrcObject<FbxAnimStack>(a);
				FbxString animationStackname = animationStack->GetName();
				FbxTakeInfo* animationData = scene->GetTakeInfo(animationStackname);
				scene->SetCurrentAnimationStack(animationStack);
				FbxTime start = animationData->mLocalTimeSpan.GetStart();
				FbxTime end = animationData->mLocalTimeSpan.GetStop();
				float animationLength = (float)end.GetSecondDouble() - (float)start.GetSecondDouble();
				std::vector<Keyframe> keyframes;

				Keyframe currentKeyframe;
				//Fill the keyframe transform with default data 
				for (int u = 0; u < model->getBoneCount(); u++)
				{
					currentKeyframe.transforms[u] = float4x4();
				}
				//Go through the keyframes
				for (FbxLongLong i = start.GetFrameCount(FbxTime::eFrames30); i <= end.GetFrameCount(FbxTime::eFrames30); ++i)
				{
					FbxTime time;
					//Get the timestamp
					time.SetFrame(i, FbxTime::eFrames30);

					//Go through all the bones in the current deformer
					for (int c = 0; c < nrOfClusters; c++)
					{
						FbxCluster* cluster = skin->GetCluster(c);
						int boneId = (int)cluster->GetLink()->GetUniqueID();
						FbxAMatrix transformOffset = node->EvaluateGlobalTransform(time) * geometryTransform; // *GeometryTransform not needed for the mole but keep it for other cases
						float4x4 globalMatrix = get4x4Matrix(transformOffset.Inverse() * cluster->GetLink()->EvaluateGlobalTransform(time));

						Bone* bone = getBoneFromIdRecursiveSearch(model->getRootBone(), boneId);
						if (bone != nullptr)
						{
							int index = bone->getIndex();
							currentKeyframe.transforms[index] = globalMatrix * bone->getInverseBindTransform();
							currentKeyframe.transforms[index] = currentKeyframe.transforms[index];
						}
						else
						{
							std::cout << "Bone wasnt found, " << cluster->GetLink()->GetName() << std::endl;
						}
					}

					currentKeyframe.timestamp = (float)time.GetSecondDouble() - (float)start.GetSecondDouble();
					keyframes.push_back(currentKeyframe);
				}
				model->addAnimation(keyframes, animationLength, (std::string)animationStackname);
			}
		}
	}

	//Recursion keep searching the children
	for (int i = 0; i < node->GetChildCount(); i++)
	{
		/*
		if(node) {
			std::cout << "Parent: " << node->GetName() << std::endl;
			if (node->GetChild(i)) {
				std::cout << "Child: " << node->GetChild(i)->GetName() << std::endl;
			}
		}*/
		getAnimationData(node->GetChild(i), model, scene);
	}
}

Bone* FbxLoader::getBoneFromIdRecursiveSearch(Bone* parentBone, int id)
{
	if (parentBone->getId() == id)
	{
		return parentBone;
	}

	for (Bone* child : parentBone->getChildren())
	{
		Bone* result = getBoneFromIdRecursiveSearch(child, id);
		if (result != nullptr)
			return result;
	}

	return nullptr;
}

//Converts a FbxVector2 to a DirectX XMFloat2 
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

//Converts a FbxVector4 to a DirectX XMFloat3 
DirectX::XMFLOAT3 FbxLoader::getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4)
{
	DirectX::XMFLOAT3 XMFloat3;
	XMFloat3.x = (float)fbxVec4->mData[0];
	XMFloat3.y = (float)fbxVec4->mData[1];
	XMFloat3.z = (float)fbxVec4->mData[2];

	return XMFloat3;
}

//Converts a FbxVector4 to a DirectX XMFloat3 
DirectX::XMFLOAT3 FbxLoader::getXMFLOAT3ref(const fbxsdk::FbxVector4& fbxVec4)
{
	DirectX::XMFLOAT3 XMFloat3;
	XMFloat3.x = (float)fbxVec4[0];
	XMFloat3.y = (float)fbxVec4[1];
	XMFloat3.z = (float)fbxVec4[2];

	return XMFloat3;
}

//Converts a FbxVector4 to a DirectX XMFloat4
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
	aMatrix = aMatrix.Transpose();
	float4x4 matrix(
		(float)aMatrix[0][0], (float)aMatrix[0][1], (float)aMatrix[0][2], (float)aMatrix[0][3],
		(float)aMatrix[1][0], (float)aMatrix[1][1], (float)aMatrix[1][2], (float)aMatrix[1][3],
		(float)aMatrix[2][0], (float)aMatrix[2][1], (float)aMatrix[2][2], (float)aMatrix[2][3],
		(float)aMatrix[3][0], (float)aMatrix[3][1], (float)aMatrix[3][2], (float)aMatrix[3][3]
	);

	return matrix;
}




