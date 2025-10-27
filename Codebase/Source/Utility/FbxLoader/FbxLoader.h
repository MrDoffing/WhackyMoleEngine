#pragma once
#include "Mesh.h"
#include "Animations/Bone.h"
#include "Animations/AnimatedModel.h"
#include "Animations/Animation.h"
#include "ufbx.h"

/*
Loads FBX files. 
Is a pure static class. (no constructor available, use static methods)
*/
class FbxLoader
{
private:
	static std::mutex s_fbxMutex; // only one thread may use the fbx library

	static bool loadFbxAnimation(AnimatedModel& animatedModel, std::string name, std::string filepath);
	static void getBones(FbxNode* node, Bone* parentBone, AnimatedModel& model);
	static void getBones(ufbx_node* node, Bone* parentBone, AnimatedModel& model);
	static void getAnimationData(FbxNode* node, AnimatedModel* model, FbxScene* scene);
	static void getAnimationData(ufbx_node* node, AnimatedModel* model, ufbx_scene* scene);
	static Bone* getBoneFromIdRecursiveSearch(Bone* parentBone, int id);

	static void getVertexData(FbxNode* node, Mesh* XMMesh); //Recursively extract the data from the fbx file
	static void getVertexData(ufbx_node* node, Mesh* XMMesh); //Recursively extract the data from the fbx file
	static bool loadFbx(Mesh& mesh, std::string name, std::string filepath);

	//Utility functions
	static DirectX::XMFLOAT2 getXMFLOAT2(fbxsdk::FbxVector2* fbxVec2);
	static DirectX::XMFLOAT2 getXMFLOAT2(ufbx_vec2 fbxVec2);
	static DirectX::XMFLOAT2 getXMFLOAT2ref(const fbxsdk::FbxVector2& fbxVec2);
	static DirectX::XMFLOAT3 getXMFLOAT3(fbxsdk::FbxVector4* fbxVec4);
	static DirectX::XMFLOAT3 getXMFLOAT3(ufbx_vec3 fbxVec3);
	static DirectX::XMFLOAT3 getXMFLOAT3ref(const fbxsdk::FbxVector4& fbxVec4);
	static DirectX::XMFLOAT4 getXMFLOAT4(fbxsdk::FbxVector4* fbxVec4);
	static DirectX::XMFLOAT4 getXMFLOAT4(ufbx_vec4 fbxVec4);
	static DirectX::XMFLOAT4 getXMFLOAT4ref(const fbxsdk::FbxVector4& fbxVec4);
	static std::string nodeTypeEnumDecoder(int number); //If we want to print what node type was found
	static float4x4 get4x4Matrix(fbxsdk::FbxAMatrix aMatrix);
	static float4x4 get4x4Matrix(ufbx_matrix aMatrix);
	static float4x4 get4x4MatrixTranspose(ufbx_matrix aMatrix);

public:

	static bool load(Mesh& mesh, std::string filepath);
	static bool loadAnimation(AnimatedModel& model, std::string filepath);

};