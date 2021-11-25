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
		VertexBoneData boneData = { {-1,-1,-1,-1 }, { 0,0,0,0 }}; //= m_boneVertexBuffer[index];
	
		for (int i = 0; i < MAX_BONE_COUNT; i++)
		{
			boneData.boneIndexes[i] = m_boneVertexBuffer[index].boneIndexes[i];
			boneData.weights[i] = m_boneVertexBuffer[index].weights[i];
			//If there is a bone weight that is not set yet, set this bone/cluster
			if (boneData.boneIndexes[i] == -1)
			{
				boneData.weights[i] = weight;
				boneData.boneIndexes[i] = boneId;
				break;
			}
		}
		connections[index] = boneData;
		m_boneVertexBuffer[index] = boneData;
	}
}

AnimatedModel::VertexBoneData AnimatedModel::getBoneData(int pos)
{
	return m_boneVertexBuffer[pos];
}

void AnimatedModel::reserveBoneVertexBuffer(const int size)
{
	m_boneVertexBuffer.reserve(size);
	connections.reserve(size);

	for (int i = 0; i < size; i++)
	{
		VertexBoneData boneWeights;
		for (int i = 0; i < MAX_BONE_COUNT; i++)
		{
			boneWeights.boneIndexes[i] =  -1;
			boneWeights.weights[i] =  0;
		}
		m_boneVertexBuffer.push_back(boneWeights);
		connections.push_back(boneWeights);

	}
}

Animation AnimatedModel::getAnimation()
{
	return m_animations.back();
}

void AnimatedModel::setAnimation(int index)
{
	m_currentAnimation = &m_animations[index];
	m_currentAnimationTime = 0;
	m_currentKeyframeIndex = 0;
}

void AnimatedModel::addKeyframes(std::vector<Keyframe>& keyframes, float length, std::string name)
{
	Animation animation;
	animation.addKeyframes(keyframes);
	animation.setLength(length);
	animation.setName(name);
	animation.setId(m_animations.size());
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

void AnimatedModel::updateCBufferMatrices(Keyframe& keyframe)
{
	/*Animation animation = m_animations[0];
	std::vector<Keyframe> keyframes = animation.getKeyframes();*/
	
	BoneBuffer boneMatrices;
	//Once matrix per bone in the model
	for (int i = 0; i < m_nrOfbones; i++)
	{
		
		boneMatrices.boneMatrices[i] = keyframe.transforms[i];
		//boneMatrices.boneMatrices[i] = float4x4() ;
	}

	m_cbuffer_boneMatrices.set(boneMatrices);
	setupFromData();
}

void AnimatedModel::setupFromData()
{
	Mesh::setupFromData();
	m_boneVertexBuffer.updateBuffer();
	m_cbuffer_boneMatrices.updateBuffer();
}

void AnimatedModel::checkWeights()
{
	float totalWeight; 
	for (int i= 0; i < m_boneVertexBuffer.size(); i++)
	{
		totalWeight = 0;
		for (int j = 0; j < MAX_BONE_COUNT; j++)
		{
			if(m_boneVertexBuffer[i].weights[j] >= 0)
			totalWeight += m_boneVertexBuffer[i].weights[j];
		}
		
		for (int j = 0; j < MAX_BONE_COUNT; j++)
		{
			if (m_boneVertexBuffer[i].weights[j] >= 0)
			m_boneVertexBuffer[i].weights[j] /= totalWeight;
		}

		totalWeight = 0;
		for (int j = 0; j < MAX_BONE_COUNT; j++)
		{
			if (m_boneVertexBuffer[i].weights[j] >= 0)
				totalWeight += m_boneVertexBuffer[i].weights[j];
		}
		if(totalWeight < 0.99)
			std::cout << totalWeight << std::endl;
	}
}

void AnimatedModel::playAnimation()
{
	//Possibly have a vector of animations and be able to pick which one to play
	//m_play = true;
	//m_currentAnimationTime = 0;
	

}

void AnimatedModel::update(float dt)
{
	//int animationIndex = 0;
	m_currentAnimationTime += dt;
	std::vector<Keyframe> keyframes = m_currentAnimation->getKeyframes();
	if (m_currentAnimationTime >= keyframes.back().timestamp)
	{
		m_currentAnimationTime -= keyframes.back().timestamp;
		//if (animationIndex >= 9)
		//{
		//	animationIndex = -1;
		//}
		//if (animationIndex < 9)
		//{
		//	animationIndex = m_currentAnimation->getId() + 1;
		//	setAnimation(animationIndex);
		//	std::cout << "Currently playing animation nr: " << m_currentAnimation->getId() << std::endl;
		//}
	}

	Keyframe* currentFrame = nullptr;
	//for(Keyframe & frame : keyframes) {
	int index = 0;
	for (int i = 0; i < keyframes.size(); i++)
	{
		Keyframe& frame = keyframes[i];
		if (frame.timestamp <= m_currentAnimationTime)
		{
			index = i;
		}

	}
	if (m_currentKeyframeIndex != index)
	{
		m_currentKeyframeIndex = index;
		updateCBufferMatrices(keyframes[m_currentKeyframeIndex]);

	}

	//m_currentTimeStamp = keyframes[m_currentKeyframeIndex].timestamp;

	//
	//if (m_currentTimeStamp <= m_currentAnimationTime)
	//{
	//	m_currentKeyframeIndex++;
	//	//std::cout << m_currentKeyframeIndex << std::endl;
	//	m_currentTimeStamp = keyframes[m_currentKeyframeIndex].timestamp;

	//	updateCBufferMatrices(keyframes[m_currentKeyframeIndex]);
	//}
	//if (m_currentAnimationTime >=  keyframes.back().timestamp/*m_currentAnimation->getLength()*/)
	//{
	//	float time = keyframes.back().timestamp;
	//	m_currentAnimationTime = 0.f;
	//	m_currentKeyframeIndex = 0;
	//}

	//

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

void AnimatedModel::applyTransform(float4x4& currentPose, Bone* bone, float4x4& parentTransform)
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

bool AnimatedModel::load(std::string& fbxAnimationMeshName)
{
	std::string path = "Assets/Models/" + fbxAnimationMeshName;
	if (FbxLoader::loadAnimation(*this, path))
	{
		setupFromData();
		//checkWeights();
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
