#pragma once
#include "Mesh.h"
#include "Animations/Bone.h"
#include "Animations/AnimatedModel.h"
#include "Animations/Animation.h"

/*
Loads FBX files. 
Is a pure static class. (no constructor available, use static methods)
*/
class FbxLoader
{
private:

	static void getVertexData(FbxNode* node, Mesh* XMMesh); //Recursively extract the data from the fbx file

	static bool loadFbxAnimation(AnimatedModel& animatedModel, std::string name, std::string filepath);
	static void getBones(FbxNode* node, Bone* parentBone);
	static void getAnimationData(FbxNode* node, AnimatedModel* model, FbxAnimStack* animationStack, FbxScene* scene);
	static void getKeyframes(Animation *animation, FbxAnimStack* animationStack, FbxScene* scene);
	static Bone* getBoneFromIdRecursiveSearch(Bone* parentNode, int id);

	//Utility functions
	static DirectX::XMFLOAT2 getXMFLOAT2(fbxsdk::FbxVector2* fbxVec2);
	static DirectX::XMFLOAT2 getXMFLOAT2ref(const fbxsdk::FbxVector2& fbxVec2);
	static DirectX::XMFLOAT3 getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4);
	static DirectX::XMFLOAT3 getXMFLOAT3ref(const fbxsdk::FbxVector4& fbxVec4);
	static DirectX::XMFLOAT4 getXMFLOAT4(fbxsdk::FbxVector4 * fbxVec4);
	static DirectX::XMFLOAT4 getXMFLOAT4ref(const fbxsdk::FbxVector4& fbxVec4);
	static std::string nodeTypeEnumDecoder(int number); //If we want to print what node type was found
	static float4x4 get4x4Matrix(fbxsdk::FbxAMatrix aMatrix);

	static bool loadFbx(Mesh& mesh, std::string name, std::string filepath);

	FbxLoader();

public:

	static bool load(Mesh& mesh, std::string filepath);
	static bool loadAnimation(AnimatedModel& model, std::string filepath);

};