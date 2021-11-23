#include "pch.h"
#include "AnimatedModel.h"
#include "FbxLoader.h"

AnimatedModel::AnimatedModel()
{
}

AnimatedModel::~AnimatedModel()
{
}

Bone* AnimatedModel::getRootBone()
{
	return m_root;
}

void AnimatedModel::setRootBone(Bone* root)
{
	m_root = root;
}

void AnimatedModel::addBoneData(int cpIndex, float weight, int boneId)
{
	std::vector<int> bufferIndex = getControllPointMapping(cpIndex);
	for (int index : bufferIndex)
	{
		VertexBoneData boneData; //= m_boneVertexBuffer[index];
	
		for (int i = 0; i < MAX_BONE_COUNT; i++)
		{
			boneData.boneIndexes[i] = m_boneVertexBuffer[index].boneIndexes[i];
			boneData.weights[i] = m_boneVertexBuffer[index].weights[i];
			//If there is a bone weight that is not set yet, set this bone/cluster
			if (boneData.weights[i] == -1)
			{
				boneData.weights[i] = weight;
				boneData.boneIndexes[i] = boneId;
				break;
			}
		}
		m_boneVertexBuffer[index] = boneData;
	}
}

AnimatedModel::VertexBoneData AnimatedModel::getBoneData(int pos)
{
	return m_boneVertexBuffer[pos];
}

void AnimatedModel::reserveBoneVertexBuffer()
{
	int size= this->getMappingSize();
	m_boneVertexBuffer.reserve(size);

	for (int i = 0; i < size; i++)
	{
		VertexBoneData boneWeights;
		for (int i = 0; i < MAX_BONE_COUNT; i++)
		{
			boneWeights.boneIndexes[i] =  -1;
			boneWeights.weights[i] =  -1.f;
		}
		m_boneVertexBuffer.push_back(boneWeights);
	}
}

Animation AnimatedModel::getAnimation()
{
	return m_animations.back();
}

void AnimatedModel::addKeyframes(std::vector<Keyframe> keyframes, float length)
{
	Animation animation;
	animation.addKeyframes(keyframes);
	animation.setLength(length);
	m_animations.push_back(animation);
}

int AnimatedModel::getBoneCount()
{
	return m_nrOfbones;
}

void AnimatedModel::addBoneCount(int nrOfBones)
{
	m_nrOfbones += nrOfBones;
}

void AnimatedModel::updateCBufferMatrices(/*Keyframe keyframe*/)
{
	Animation animation = m_animations[10];
	std::vector<Keyframe> keyframes = animation.getKeyframes();
	
	BoneBuffer boneMatrices;
	//Once matrix per bone in the model
	for (int i = 0; i < m_nrOfbones; i++)
	{
		
		boneMatrices.boneMatrices[i] = keyframes[2].transforms[i];
	}

	m_cbuffer_boneMatrices.set(boneMatrices);
}

void AnimatedModel::setupFromData()
{
	Mesh::setupFromData();
	m_boneVertexBuffer.updateBuffer();
	m_cbuffer_boneMatrices.updateBuffer();
}

void AnimatedModel::playAnimation()
{
	//Possibly have a vector of animations and be able to pick which one to play
	//m_play = true;
	//m_currentAnimationTime = 0;
	

}

void AnimatedModel::update(float dt)
{
	//	if (m_play == true)
	//	{
	//		//Increse animation time
	////animationTime += DisplayManager.getFrameTime();
	////if (animationTime > currentAnimation.getLength()) {
	////	this.animationTime %= currentAnimation.getLength();
	////}
	//		m_currentAnimationTime += dt;
	//		calculateCurrentPose();
	//	}
}

void AnimatedModel::calculateCurrentPose()
{
	//calculateCurrentAnimationPose
	// 
	////GetpreviousAndNextFrame
	//KeyFrame[] frames =
	// 	  
	// 	   		KeyFrame[] allFrames = currentAnimation.getKeyFrames();
	//KeyFrame previousFrame = allFrames[0];
	//KeyFrame nextFrame = allFrames[0];
	//for (int i = 1; i < allFrames.length; i++) {
	//	nextFrame = allFrames[i];
	//	if (nextFrame.getTimeStamp() > animationTime) {
	//		break;
	//	}
	//	previousFrame = allFrames[i];
	//}
	//return new KeyFrame[]{ previousFrame, nextFrame };
	// 
	// 
	// 
	// Calculate progression
	//float progression = 
	// 	   float totalTime = nextFrame.getTimeStamp() - previousFrame.getTimeStamp();
	//float currentTime = animationTime - previousFrame.getTimeStamp();
	//return currentTime / totalTime;
	// 
	// 
	// 
	
	//return 
	// 
	// 
	// 
	// 	   Interpolate poses
	//Map<String, Matrix4f> currentPose = new HashMap<String, Matrix4f>();
	//for (String jointName : previousFrame.getJointKeyFrames().keySet()) {
	//	JointTransform previousTransform = previousFrame.getJointKeyFrames().get(jointName);
	//	JointTransform nextTransform = nextFrame.getJointKeyFrames().get(jointName);
	//	JointTransform currentTransform = JointTransform.interpolate(previousTransform, nextTransform, progression);
	//	currentPose.put(jointName, currentTransform.getLocalTransform());
	//}
	//return currentPose;


	/*float4x4 currentPose;

	applyTransform(currentPose, m_root, m_root->getBindTransform());*/
}

void AnimatedModel::applyTransform(float4x4 currentPose, Bone* bone, float4x4 parentTransform)
{

	////Apply pose to joints
	//float4x4 currentLocalTransform =  //= currentPose.get(joint.name);
	//float4x4 currentTransform = parentTransform * currentLocalTransform;
	//for (Bone child : bone.getChildren()) 
	//{
	//	applyTransform(currentPose, child, currentTransform);
	//}
	//currentTransform = currentTransform, bone.getBindTransform();
	//bone.setAnimationTransform(currentTransform);

}

bool AnimatedModel::load(std::string fbxAnimationMeshName)
{
	std::string path = "Assets/Models/" + fbxAnimationMeshName;
	if (FbxLoader::loadAnimation(*this, path))
	{
		updateCBufferMatrices();
		setupFromData();
		return true;
	}
	return false;
}

void AnimatedModel::fillPipelineInstance(PipelineInstance& instance)
{
	instance.setVertexBuffer(2, m_boneVertexBuffer);
	instance.setConstantBuffer(2, m_cbuffer_boneMatrices, PipelineStage::Stage_Vertex);

	Mesh::fillPipelineInstance(instance);
}
