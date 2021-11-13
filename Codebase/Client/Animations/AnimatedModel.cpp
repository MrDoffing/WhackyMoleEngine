#include "pch.h"
#include "AnimatedModel.h"

AnimatedModel::AnimatedModel()
{
}

AnimatedModel::~AnimatedModel()
{
}

Bone AnimatedModel::getRootBone()
{
	return m_root;
}

void AnimatedModel::addBoneData(BoneData boneWeights, int pos)
{
	m_boneVertexBuffer[pos] = boneWeights;
}

AnimatedModel::BoneData AnimatedModel::getBoneData(int pos)
{
	return m_boneVertexBuffer[pos];
}

Animation AnimatedModel::getAnimation()
{
	return m_animation;
}

void AnimatedModel::setAnimation(Animation animation)
{
	m_animation = animation;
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


	float4x4 currentPose;

	applyTransform(currentPose, m_root, m_root.getBindTransform());
}

void AnimatedModel::applyTransform(float4x4 currentPose, Bone bone, float4x4 parentTransform)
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
