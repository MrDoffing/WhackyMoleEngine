#include "pch.h"
#include "DrawableAnimation.h"
#include "Graphics.h"
#include "AnimationRepository.h"
#include "NetworkUtility.h"

void DrawableAnimation::fillPipelineInstance()
{
	if (!m_renderingResourcesInitialized) {
		m_renderingResourcesInitialized = true;
		m_cbuffer_color.init();
		m_cbuffer_boneMatrices.init();

		m_pipeInstance->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
		m_pipeInstance->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_pipeInstance->setConstantBuffer(2, m_cbuffer_boneMatrices, PipelineStage::Stage_Vertex);

		m_pipeInstance_inViewspace->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
		m_pipeInstance_inViewspace->setConstantBuffer(0, m_cbuffer_color, PipelineStage::Stage_Fragment);
		m_pipeInstance_inViewspace->setConstantBuffer(2, m_cbuffer_boneMatrices, PipelineStage::Stage_Vertex);

		m_pipeInstance_scanning->setConstantBuffer(0, DrawableObject::getMatrixBuffer(), PipelineStage::Stage_Vertex);
		m_pipeInstance_scanning->setConstantBuffer(2, m_cbuffer_boneMatrices, PipelineStage::Stage_Vertex);
	}

	if (m_meshAnimation.isLoaded()) {
		m_meshAnimation.get().fillPipelineInstance(*m_pipeInstance.get());

		m_meshAnimation.get().fillPipelineInstance(*m_pipeInstance_inViewspace.get());

		m_meshAnimation.get().fillPipelineInstance(*m_pipeInstance_scanning.get());
	}
}

void DrawableAnimation::_draw(const float4x4& matrix)
{
	DrawableObject::updateMatrixBuffer(matrix);

	fillPipelineInstance();

	if (m_renderOutline)
	{
		m_outlineRequest->fillPipelineInstances_animation(DrawableObject::getMatrixBuffer(), m_cbuffer_boneMatrices);
		Graphics::getInstance()->pushOutlineRequest(m_outlineRequest);
	}

	if (m_renderingSpace & RenderingSpace::WorldSpace)
		Graphics::getInstance()->pushPipelineInstance(m_pipeInstance, RenderingSection::OpaqueRendering);
	if (m_renderingSpace & RenderingSpace::ViewSpace)
		Graphics::getInstance()->pushPipelineInstance(m_pipeInstance_inViewspace, RenderingSection::ViewspaceRendering);
	if (m_renderingSpace & RenderingSpace::ScanningSpace)
		Graphics::getInstance()->pushPipelineInstance(m_pipeInstance_scanning, RenderingSection::LateRendering);

}

void DrawableAnimation::setColor(float3 color)
{
	m_cbuffer_color.set(float4(color.x, color.y, color.z, 1));
	m_cbuffer_color.updateBuffer();
}

void DrawableAnimation::setColorAlpha(float visibility)
{
	m_cbuffer_color.w = std::clamp(visibility, 0.f, 1.f);	
	m_cbuffer_color.updateBuffer();
}

void DrawableAnimation::setLooping(bool looping)
{
	m_looping = looping;
}

bool DrawableAnimation::isLooping() const
{
	return m_looping;
}

bool DrawableAnimation::isLoaded() const
{
	return m_meshAnimation.isLoaded();
}

void DrawableAnimation::setRenderingSpace(UINT space)
{
	m_renderingSpace = space;
}

void DrawableAnimation::update(double dt)
{
	if (!m_meshAnimation.isLoaded())
		return;

	if (m_currentAnimation == nullptr)
		setAnimation(0, 1.0f); // init current animation

	m_timer += (float)dt;

	//Animator
	if (m_currentAnimation != nullptr)
	{
		const std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
		//------------------- Update animation time ------------------------------------------------
		m_currentAnimationTime += (float)dt * m_animationSpeed;

		if (m_playerSpecificImplementation == false) {
			// loop or clamp animation timer
			if (isLooping()) {
				if (m_currentAnimationTime > keyframes.back().timestamp)
					m_currentAnimationTime -= keyframes.back().timestamp;
				else if (m_currentAnimationTime < keyframes.front().timestamp)
					m_currentAnimationTime += keyframes.back().timestamp;
			}
			else {
				m_currentAnimationTime = Clamp(m_currentAnimationTime, 0.f, keyframes.back().timestamp);
			}
		}

		if (m_playerSpecificImplementation) {
			if (m_currentAnimationTime >= keyframes.back().timestamp)
			{
				if (m_currentAnimation->getId() == 9
					|| m_currentAnimation->getId() == 14
					|| m_currentAnimation->getId() == 5
					|| m_currentAnimation->getId() == 12
					|| m_currentAnimation->getId() == 7
					)// When take damage animation is done, change to idle 
				{
					setNextAnimation(4, 1.f);
				}
				else if (m_currentAnimation->getId() == 1) //Dead animation, freeze animation on last frame
				{
					m_currentAnimationTime -= (float)dt * m_animationSpeed;
					Animation* anim = m_meshAnimation.get().getAnimation(NetShared::AnimationEvent::AnimationType::Die);
					m_currentKeyframeIndex = (int)anim->getKeyframes().size() - 1;
					//m_currentKeyframeIndex--;

				}
				else if (m_currentAnimation->getId() == 8)// start jumping 
				{
					setNextAnimation(2, 1.f); // Falling
				}
				else //Any other animation, loop
				{
					m_currentAnimationTime -= keyframes.back().timestamp;
					m_currentKeyframeIndex = 0;
				}
			}

			if (m_currentAnimation->getId() < 0 || m_currentAnimation->getId() > 16 || m_currentKeyframeIndex < 0)
			{
				setAnimation(NetShared::AnimationEvent::AnimationType::Idle, 1.0f);
				ErrorLogger::log("Error: Non valid animation");
			}
		}

		//------------------- Update current frame ---------------------------------------------
		Keyframe currentFrame = m_currentAnimation->getKeyframes()[m_currentKeyframeIndex];
		int index = m_currentAnimation->getKeyframeIndex(m_currentAnimationTime);
		if (index != -1) {
			Keyframe frame;
			m_currentAnimation->getInterpolatedKeyframe(m_currentAnimationTime, frame);
			//Keyframe frame = m_currentAnimation->getKeyframes()[index];
			m_currentFrameTime = frame.timestamp;

			//For the head movment 
			bool first = false;
			for (int j : m_childIndexes)
			{
				Bone* currentBone = m_meshAnimation.get().getRootBone()->searchChild(j, m_meshAnimation.get().getRootBone());
				if (currentBone != nullptr)
				{
					//Need to get the inverse bind transform for each child
					float4x4 inverseBindTransform = m_meshAnimation.get().m_inverseBinds[j];

					if (first == false)
					{
						//m_boneMatrix.Decompose();
						frame.transforms[j] *= inverseBindTransform.Invert() * m_boneMatrix * inverseBindTransform;
						currentBone->setCurrentTransform(frame.transforms[j]);
						first = true;
					}
					else
					{
						Bone* parent = currentBone->getParent();
						if (parent != nullptr)
						{
							float4x4 parentTransform = parent->getCurrentTransform();

							frame.transforms[j] = /*inverseBindTransform.Invert() * inverseBindTransform **/ parentTransform;
							currentBone->setCurrentTransform(frame.transforms[j]);
						}
					}
				}
			}

			currentFrame = frame;
			m_result = frame;
		}
		else {
			index = 0;
		}

		if (m_playerSpecificImplementation) {
			if (m_currentAnimation->getId() == NetShared::AnimationEvent::AnimationType::Sprint)
			{
				if (m_currentKeyframeIndex != keyframes.size())
				{
					float animWeight = (m_currentAnimationTime - m_currentFrameTime) / (keyframes[m_currentKeyframeIndex + 1].timestamp - m_currentFrameTime);
					interpolateAnimation(m_result, keyframes[m_currentKeyframeIndex + 1], animWeight, m_result);
				}
			}
		}

		//-------------------- Blend animation ---------------------------------------------
		if (m_blendAnimation)
		{
			m_blendAnimationTime += (float)dt * m_animationSpeed;
			int blendIndex = m_blendAnimation->getKeyframeIndex(m_blendAnimationTime);
			Keyframe currentBlendFrame;
			if (m_blendAnimation->getInterpolatedKeyframe(m_blendAnimationTime, currentBlendFrame)) {
				Keyframe* currentBlendFrame = &m_blendAnimation->getKeyframes()[blendIndex];
				m_blendKeyframeIndex = blendIndex;

				float weight = m_blendAnimationTime / m_blendMaxTime;
				blendAnimation(currentFrame, *currentBlendFrame, weight, m_result);

				if (m_blendAnimationTime >= m_blendMaxTime)
				{
					m_currentAnimation = m_blendAnimation;
					m_currentAnimationTime = m_blendAnimationTime;
					m_currentKeyframeIndex = m_blendKeyframeIndex;
					m_blendAnimation = nullptr;
					m_blendAnimationTime = 0.0f;
					m_blendKeyframeIndex = 0;
				}
			}
		}
		//------ If no blend needed, just update current animation -----------------------------------
		else if (m_currentKeyframeIndex != index)
		{
			m_result = currentFrame;
			//m_meshAnimation->updateCBufferMatrices(*currentFrame, m_cbuffer_boneMatrices);
			m_currentKeyframeIndex = index;

		}


		/*if (m_playerSpecificImplementation)*/ {
			//---Mix the current animation with annother animation on the right arm (For now hardcoded)-------------------------------------
			if (m_mixAnimation != nullptr) // If there is a animation to mix with 
			{
				m_mixAnimationTime += (float)dt * m_mixSpeed; //Update the mix animations time
				std::vector<Keyframe>& mixKeyframes = m_mixAnimation->getKeyframes(); // get the keyframes of the mix animation
				if (m_mixAnimationTime >= mixKeyframes[20].timestamp) //Check if the mix animation has ended
				{
					switch (m_rightArmMode)
					{
					case Single: {
						//Reset mix animation to null
						m_mixAnimation = nullptr;
						m_mixAnimationTime = 0.f;
						m_mixKeyframeIndex = 0;
					} break;
					case Looping: {
						if (m_mixAnimationTime > mixKeyframes[20].timestamp)
							m_mixAnimationTime -= mixKeyframes[20].timestamp;
						else if (m_mixAnimationTime < mixKeyframes.front().timestamp)
							m_mixAnimationTime += mixKeyframes[20].timestamp;
					} break;
					case Freeze: {
						m_mixAnimationTime = Clamp(m_mixAnimationTime, 0.f, mixKeyframes[20].timestamp);
					} break;
					}
				}

				if (m_mixAnimation != nullptr)
				{
					//Check if mix animation need to change to next keyframe
					Keyframe* boneKeyframe = &mixKeyframes[m_mixKeyframeIndex];
					int mixIndex = 0;
					for (int i = m_mixKeyframeIndex; i < mixKeyframes.size(); i++)
					{
						Keyframe& frame = mixKeyframes[i];
						if (frame.timestamp <= m_mixAnimationTime)
						{
							mixIndex = i;
							boneKeyframe = &frame;
						}
					}
					m_mixKeyframeIndex = mixIndex;
					std::vector<int> childIndexes = { /*12,13,14,15,16*/ 23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38 };
					for (int i : childIndexes)
					{
						m_result.transforms[i] = boneKeyframe->transforms[i];
					}
				}
			}
		}

		m_meshAnimation.get().updateCBufferMatrices(m_result, m_cbuffer_boneMatrices);
	}
}

void DrawableAnimation::updateSimple(double dt)
{
	if (!m_meshAnimation.isLoaded())
		return;

	if (m_currentAnimation == nullptr)
		setAnimation(0, 1.0f); // init current animation

	if (m_currentAnimation != nullptr) {
		//------------------- Update animation time ------------------------------------------------
		float deltaDiff = (float)dt * m_animationSpeed;
		if (deltaDiff == 0.f)
			return;
		m_currentAnimationTime += deltaDiff;

		std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
		if (isLooping()) {
			if (m_currentAnimationTime > keyframes.back().timestamp)
				m_currentAnimationTime -= keyframes.back().timestamp;
			else if (m_currentAnimationTime < keyframes.front().timestamp)
				m_currentAnimationTime += keyframes.back().timestamp;
		}
		else {
			m_currentAnimationTime = Clamp(m_currentAnimationTime, 0.f, keyframes.back().timestamp);
		}

		// find keyframe index
		const Keyframe* targetKeyframe = m_currentAnimation->getKeyframe(m_currentAnimationTime);
		if (targetKeyframe != nullptr) {
			m_currentFrameTime = targetKeyframe->timestamp;
			m_result = *targetKeyframe;
			m_meshAnimation.get().updateCBufferMatrices(m_result, m_cbuffer_boneMatrices);
		}
	}
}

std::string DrawableAnimation::getAnimationName() const
{
	return m_fbxName;
}

bool DrawableAnimation::load(std::string fbxAnimationMeshName)
{
	m_renderingResourcesInitialized = false;
	m_fbxName = fbxAnimationMeshName;
	bool asynchronous = true;
	m_meshAnimation = AnimationRepository::getInstance()->get(fbxAnimationMeshName, asynchronous);
	m_outlineRequest->setMesh(m_meshAnimation);
	return true;
}

bool DrawableAnimation::isOngoing() const
{
	if (m_currentAnimation == nullptr)
		return false;
	const std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
	const bool currentIsOngoing = m_currentAnimationTime < keyframes.back().timestamp;
	bool blendIsOngoing = false;
	if (m_blendAnimation) {
		std::vector<Keyframe>& blendKeyframes =  m_blendAnimation->getKeyframes();
		blendIsOngoing = m_blendAnimationTime < keyframes.back().timestamp;
	}
	return currentIsOngoing || blendIsOngoing;
}

DrawableAnimation::DrawableAnimation()
{
	m_cbuffer_color.set(float4(1.f));
}

void DrawableAnimation::setPlayerSpecificImplementation(bool state)
{
	m_playerSpecificImplementation = state;
}

void DrawableAnimation::setAnimation(int id, float speed)
{
	m_animationSpeed = speed;
	setAnimation(id);
}

void DrawableAnimation::setAnimation(int id)
{
	if (m_meshAnimation.isLoaded()) {
		m_currentAnimation = m_meshAnimation.get().getAnimation(id);
		m_currentAnimationTime = 0.f;
		m_currentKeyframeIndex = 0;
		m_currentFrameTime = 0;
	}
}

void DrawableAnimation::setAnimationTime(float time)
{
	if (m_currentAnimation->getKeyframes().size() == 0)
		return;

	m_currentAnimationTime = Clamp<float>(time, m_currentAnimation->getKeyframes().front().timestamp, m_currentAnimation->getKeyframes().back().timestamp);
	m_currentKeyframeIndex = m_currentAnimation->getKeyframeIndex(m_currentAnimationTime);
}

float DrawableAnimation::getAnimationTime() const
{
	return m_currentAnimationTime;
}

void DrawableAnimation::setAnimationSpeed(float speed)
{
	m_animationSpeed = speed;
}

float DrawableAnimation::getAnimationSpeed() const
{
	return m_animationSpeed;
}

void DrawableAnimation::setNextAnimation(int id, float speed)
{
	if (!m_meshAnimation.isLoaded())
		return;

	if (m_playerSpecificImplementation) {
		if (m_timer > 0.1 && m_mixAnimation == nullptr && id == 9)//Pickaxe/Dig
		{
			m_mixAnimation = m_meshAnimation.get().getAnimation(id);
			m_mixAnimationTime = 0.f;
			m_mixKeyframeIndex = 0;
			m_timer = 0.f;
			m_mixSpeed = speed;
		}
		else if (m_currentAnimation && m_currentAnimation->getId() == NetShared::AnimationEvent::AnimationType::Sprint && id == NetShared::AnimationEvent::AnimationType::Sprint)
		{
			m_animationSpeed = speed;
		}
		else if (id != 9) //Not pickaxe/dig
		{
			if (m_blendAnimation != nullptr && m_blendAnimation->getId() == id)
				return; // blend already active, ignore call

			if (m_blendAnimation != nullptr)
			{
				// replace current animation with blend animation
				m_currentAnimation = m_blendAnimation;
				m_currentAnimationTime = m_blendAnimationTime;
				m_currentKeyframeIndex = m_blendKeyframeIndex;
				m_animationSpeed = speed;
			}
			// set new blend animation
			m_blendAnimation = m_meshAnimation.get().getAnimation(id);
			m_blendAnimationTime = 0.0f;
			m_blendKeyframeIndex = 0;
			m_animationSpeed = speed;
			m_currentFrameTime = 0;
		}
	}
	else {
		if (m_blendAnimation != nullptr && m_blendAnimation->getId() == id)
			return; // blend already active, ignore call

		if (m_blendAnimation != nullptr)
		{
			// replace current animation with blend animation
			m_currentAnimation = m_blendAnimation;
			m_currentAnimationTime = m_blendAnimationTime;
			m_currentKeyframeIndex = m_blendKeyframeIndex;
			m_animationSpeed = speed;
		}
		// set new blend animation
		m_blendAnimation = m_meshAnimation.get().getAnimation(id);
		m_blendAnimationTime = 0.0f;
		m_blendKeyframeIndex = 0;
		m_animationSpeed = speed;
		m_currentFrameTime = 0;
	}
}

int DrawableAnimation::interpolateAnimation(const Keyframe& currentFrame, const Keyframe& blendFrame, float weight, Keyframe& result)
{
	if (!m_meshAnimation.isLoaded())
		return 0;

	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < m_meshAnimation.get().getBoneCount(); i++)
	{
		bool match = false;
		for (int j : m_childIndexes) //Ignore head bones/transforms
		{
			if (i == j)
			{
				match = true;
				break;
			}
		}
		if (match == false)
		{
			resultMat = blendMatrix(currentFrame.transforms[i], blendFrame.transforms[i], weight);
			result.transforms[i] = resultMat;
		}
	}
	return 0;
}

void imGuiRecursiveShow(Bone* bone) {
	std::string name = bone->getName() + " (" + "id: " + std::to_string(bone->getId()) + " index: " + std::to_string(bone->getIndex()) + ")";
	ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_None;
	if (bone->getChildren().empty())
		flags |= ImGuiTreeNodeFlags_Leaf;
	if (ImGui::TreeNodeEx(bone, flags, name.c_str())) {
		for (Bone* bone : bone->getChildren())
		{
			imGuiRecursiveShow(bone);
		}
		ImGui::TreePop();
	}
};
void DrawableAnimation::imgui_properties()
{
	if (!m_meshAnimation.isLoaded())
		return;
	// animations (read only)
	int animCount = m_meshAnimation.get().getAnimationCount();
	if (ImGui::TreeNode("Animations")) {
		for (size_t i = 0; i < animCount; i++)
		{
			Animation* anim = m_meshAnimation.get().getAnimation((int)i);
			if (anim != nullptr) {
				std::string idStr = (i < 10 ? "0" : "") + std::to_string(i);
				std::string animStr = "[" + idStr + "]";
				animStr += " " + anim->getName();
				if (ImGui::TreeNodeEx(anim, ImGuiTreeNodeFlags_None, animStr.c_str())) {
					ImGui::Text("Key Frames: %i", anim->getKeyframes().size());
					ImGui::Text("Length: %f", anim->getLength());
					ImGui::TreePop();
				}
			}
		}
		ImGui::TreePop();
	}
	if (ImGui::TreeNode("Bones")) {
		Bone* rootBone = m_meshAnimation.get().getRootBone();
		imGuiRecursiveShow(rootBone);
		ImGui::TreePop();
	}

	// pick anim
	std::string previewStr = "---";
	if (m_currentAnimation != nullptr)
		previewStr = m_currentAnimation->getName();
	if (ImGui::BeginCombo("Animation", previewStr.c_str())) {
		for (size_t i = 0; i < animCount; i++)
		{
			Animation* anim = m_meshAnimation.get().getAnimation((int)i);
			if (anim != nullptr) {
				bool selectable = false;
				if (ImGui::Selectable(anim->getName().c_str(), &selectable)) {
					setAnimation((int)i, 1.f);
				}
			}
		}
		ImGui::EndCombo();
	}
	ImGui::InputFloat("Speed", &m_animationSpeed);
	ImGui::Checkbox("Looping", &m_looping);

}

void DrawableAnimation::blendAnimation(const Keyframe& currentFrame, const Keyframe& blendFrame, float weight, Keyframe& result)
{
	if (!m_meshAnimation.isLoaded())
		return;

	Keyframe resultingKeyframe;
	float4x4 resultMat;
	for (int i = 0; i < m_meshAnimation.get().getBoneCount(); i++)
	{
		resultMat = blendMatrix(currentFrame.transforms[i], blendFrame.transforms[i], weight);
		result.transforms[i] = resultMat;
	}
}

float4x4 DrawableAnimation::blendMatrix(const float4x4& a, const float4x4& b, float weight)
{
	float4x4 resultMat;
	DirectX::SimpleMath::Matrix::Lerp(a, b, weight, resultMat);
	return resultMat;
}

int DrawableAnimation::getCurrentAnimationId()
{
	if (m_currentAnimation == nullptr)
		return -1;
	int id = m_currentAnimation->getId();
	return id;
}

int DrawableAnimation::getMixAnimationId()
{
	if (m_mixAnimation != nullptr)
	{
		return m_mixAnimation->getId();
	}
	else
	{
		return -1;
	}
}

void DrawableAnimation::moveBone(int index, float4x4 matrix)
{
	if (!m_meshAnimation.isLoaded())
		return;

	if (m_childIndexes.size() > 0)
	{
		m_childIndexes.clear();
	}


	Bone* currentBone = getBone(m_meshAnimation.get().getRootBone(), index);
	float4x4 bindMatrix = currentBone->getInverseBindTransform();

	float4x4 transform = matrix;
	m_boneMatrix = transform;
	std::vector<int> childIndexes;
	m_childIndexes.push_back(currentBone->getIndex());
	getChildIndices(currentBone, m_childIndexes);

}

Bone* DrawableAnimation::getBone(Bone* parentBone, int index)
{
	if (parentBone->getIndex() == index)
	{
		return parentBone;
	}

	for (Bone* child : parentBone->getChildren())
	{
		Bone* result = getBone(child, index);
		if (result != nullptr)
			return result;
	}

	return nullptr;
}

void DrawableAnimation::getChildIndices(Bone* parentBone, std::vector<int>& indexes)
{
	if (parentBone->getNrOfChildren() == 0)
	{
		return;
	}

	for (int i = 0; i < parentBone->getNrOfChildren(); i++)
	{
		Bone* child = parentBone->getChild(i);

		if (child != nullptr)
		{
			indexes.push_back(child->getIndex());
			getChildIndices(child, indexes);
		}
	}

}

float DrawableAnimation::getCurrentAnimationLastFrameTime() const
{
	if (m_currentAnimation)
		return m_currentAnimation->getKeyframes().back().timestamp;
	else
		return 0.f;
}

float DrawableAnimation::getFrameTime() const
{
	return m_currentFrameTime;
}

void DrawableAnimation::setRightArmAnimation(int animId, float speed)
{
	m_mixAnimation = m_meshAnimation.get().getAnimation(animId);
	m_mixAnimationTime = 0.f;
	m_mixKeyframeIndex = 0;
	m_mixSpeed = speed;
}

void DrawableAnimation::setRightArmMode(RightArmAnimMode mode)
{
	m_rightArmMode = mode;
}

void DrawableAnimation::resetRightArmAnimation()
{
	m_mixAnimation = nullptr;
	m_mixAnimationTime = 0.f;
	m_mixKeyframeIndex = 0;
}

void DrawableAnimation::setAnimationOnBone(int boneIndex, int animationIndex)
{
	if (!m_meshAnimation.isLoaded())
		return;

	Animation* boneAnimation = m_meshAnimation.get().getAnimation(animationIndex);
	std::vector <Keyframe> boneKeyframes = boneAnimation->getKeyframes();

	Bone* currentBone = getBone(m_meshAnimation.get().getRootBone(), boneIndex);
	std::vector<int> childIndexes;

	getChildIndices(currentBone, childIndexes);


	for (int frameIndex = 0; frameIndex < m_currentKeyframes.size(); frameIndex++)
	{
		m_currentKeyframes[frameIndex].transforms[boneIndex] = boneKeyframes[frameIndex].transforms[boneIndex];
		for (int i : childIndexes)
		{
			if (m_currentKeyframes.size() >= i)
				m_currentKeyframes[frameIndex].transforms[i] = boneKeyframes[frameIndex].transforms[i];
		}
	}

}

std::shared_ptr<OutlineRequest> DrawableAnimation::getOutline()
{
	return m_outlineRequest;
}

void DrawableAnimation::renderOutline(bool state)
{
	m_renderOutline = state;
}

void DrawableAnimation::getParentIndexes(Bone* childBone, std::vector<int>& indexes)
{
	Bone* parent = childBone->getParent();
	if (parent != nullptr)
	{
		indexes.push_back(parent->getIndex());
		getParentIndexes(parent, indexes);
	}
	else
	{
		return;
	}

	return;
}

void DrawableAnimation::printMatrix(std::string name, float4x4 matrix)
{

	std::cout << name + ": " << std::endl;
	std::cout << std::to_string(matrix.m[0][0]) + "," + std::to_string(matrix.m[0][1]) + "," + std::to_string(matrix.m[0][2]) + "," + std::to_string(matrix.m[0][3]) << std::endl;
	std::cout << std::to_string(matrix.m[1][0]) + "," + std::to_string(matrix.m[1][1]) + "," + std::to_string(matrix.m[1][2]) + "," + std::to_string(matrix.m[1][3]) << std::endl;
	std::cout << std::to_string(matrix.m[2][0]) + "," + std::to_string(matrix.m[2][1]) + "," + std::to_string(matrix.m[2][2]) + "," + std::to_string(matrix.m[2][3]) << std::endl;
	std::cout << std::to_string(matrix.m[3][0]) + "," + std::to_string(matrix.m[3][1]) + "," + std::to_string(matrix.m[3][2]) + "," + std::to_string(matrix.m[3][3]) << std::endl;
}

float4x4 DrawableAnimation::getBoneMatrix(int boneId)
{
	if (!m_meshAnimation.isLoaded())
		return float4x4::Identity;
	Bone* root = m_meshAnimation.get().getRootBone();
	Bone* bone = getBone(root, boneId);
	int index = bone->getIndex();
	float4x4 inverseBind = bone->getInverseBindTransform();
	float4x4 worldMatrix = this->getMatrix();

	float4x4 result = worldMatrix.Transpose() * m_cbuffer_boneMatrices.boneMatrices[index] * inverseBind.Invert();
	result = result.Transpose();
	return result;
}

float3 DrawableAnimation::getBonePosition(int boneId)
{
	float4x4 result = getBoneMatrix(boneId);
	float3 pos = result.Translation();
	return  pos;
}


