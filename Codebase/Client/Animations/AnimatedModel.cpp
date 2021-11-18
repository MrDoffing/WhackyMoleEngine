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

void AnimatedModel::addBoneData(int cpIndex, float weight, float boneId)
{
	std::vector<int> bufferIndex = getControllPointMapping(cpIndex);
	for (int index : bufferIndex)
	{
		VertexBoneData boneData = m_boneVertexBuffer[index];

		//If there is a bone weight that is not set yet, set this bone/cluster
		if (boneData.weights.x == 0)
		{
			boneData.weights.x = weight;
			boneData.boneIds.x = boneId;
		}
		else if (boneData.weights.y == 0)
		{
			boneData.weights.y = weight;
			boneData.boneIds.y = boneId;
		}
		else if (boneData.weights.z == 0)
		{
			boneData.weights.z = weight;
			boneData.boneIds.z = boneId;
		}
		else if (boneData.weights.w == 0)
		{
			boneData.weights.w = weight;
			boneData.boneIds.w = boneId;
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
		boneWeights.boneIds = float4(0.f, 0.f, 0.f, 0.f);
		boneWeights.weights = float4(0.f, 0.f, 0.f, 0.f);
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
