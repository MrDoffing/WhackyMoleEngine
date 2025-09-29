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

void DrawableAnimation::setMaterialColor(Color color)
{
	if (m_meshAnimation.isLoaded())
	{
		VertexBuffer<AnimatedModel::Material>& matBuffer = m_meshAnimation.get().getMaterialVertexBuffer();
		for (size_t i = 0; i < matBuffer.size(); i++)
		{
			if(matBuffer[i].color == matBuffer[i++].color) {
				matBuffer[i].color = color.getRGBA();
			}
		}
		matBuffer.updateBuffer();
	}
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

void DrawableAnimation::update(float dt)
{
	if (!m_meshAnimation.isLoaded())
		return;

	if (m_currentAnimation == nullptr)
		setAnimation(0, 1.0f); // init current animation

	m_timer += dt;

	//Animator
	if (m_currentAnimation != nullptr)
	{
		const std::vector<Keyframe>& keyframes = m_currentAnimation->getKeyframes();
		//------------------- Update animation time ------------------------------------------------
		m_currentAnimationTime += dt * m_animationSpeed;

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

		//------------------- Update current frame ---------------------------------------------
		Keyframe currentFrame;
		if (m_currentAnimation->getInterpolatedKeyframe(m_currentAnimationTime, currentFrame, m_meshAnimation.get().getBoneCount())) {
			m_result = currentFrame;
		}

		//-------------------- Blend animation ---------------------------------------------
		if (m_blendAnimation)
		{
			m_blendAnimationTime += dt * m_animationSpeed;
			int blendIndex = m_blendAnimation->getKeyframeIndex(m_blendAnimationTime);
			Keyframe currentBlendFrame;
			if (m_blendAnimation->getInterpolatedKeyframe(m_blendAnimationTime, currentBlendFrame, m_meshAnimation.get().getBoneCount())) {

				float weight = m_blendAnimationTime / m_blendMaxTime;
				blendAnimation(currentFrame, currentBlendFrame, weight, m_result);

				if (m_blendAnimationTime >= m_blendMaxTime)
				{
					m_currentAnimation = m_blendAnimation;
					m_currentAnimationTime = m_blendAnimationTime;
					m_blendAnimation = nullptr;
					m_blendAnimationTime = 0.0f;
				}
			}
		}

		//---Mix the current animation with annother animation on the right arm (For now hardcoded)-------------------------------------
		if (m_mixAnimation != nullptr) // If there is a animation to mix with 
		{
			m_mixAnimationTime += dt * m_mixSpeed; //Update the mix animations time
			std::vector<Keyframe>& mixKeyframes = m_mixAnimation->getKeyframes(); // get the keyframes of the mix animation
			if (m_mixAnimationTime >= mixKeyframes.back().timestamp) //Check if the mix animation has ended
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
					if (m_mixAnimationTime > mixKeyframes.back().timestamp)
						m_mixAnimationTime -= mixKeyframes.back().timestamp;
					else if (m_mixAnimationTime < mixKeyframes.front().timestamp)
						m_mixAnimationTime += mixKeyframes.back().timestamp;
				} break;
				case Freeze: {
					m_mixAnimationTime = Clamp(m_mixAnimationTime, 0.f, mixKeyframes.back().timestamp);
				} break;
				}
			}

			// Apply mix animation
			if (m_mixAnimation != nullptr)
			{
				Keyframe mixFrame;
				if (m_mixAnimation->getInterpolatedKeyframe(m_mixAnimationTime, mixFrame, m_meshAnimation.get().getBoneCount())) {
					const std::vector<int> childIndexes = { 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 }; // Left arm bones indexes
					/*childIndexes = {50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74};*/ // Right arm bones indexes
					for (int i : childIndexes)
					{
						m_result.transforms[i] = mixFrame.transforms[i];
					}
				}
			}
		}

		applyCustomBoneMatrix(m_result); // For the head movement 

		m_meshAnimation.get().updateCBufferMatrices(m_result, m_cbuffer_boneMatrices);
	}
}

void DrawableAnimation::updateSimple(float dt)
{
	if (!m_meshAnimation.isLoaded())
		return;

	if (m_currentAnimation == nullptr)
		setAnimation(0, 1.0f); // init current animation

	if (m_currentAnimation != nullptr) {
		//------------------- Update animation time ------------------------------------------------
		float deltaDiff = dt * m_animationSpeed;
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
		std::vector<Keyframe>& blendKeyframes = m_blendAnimation->getKeyframes();
		blendIsOngoing = m_blendAnimationTime < keyframes.back().timestamp;
	}
	return currentIsOngoing || blendIsOngoing;
}

DrawableAnimation::DrawableAnimation()
{
	m_cbuffer_color.set(float4(1.f));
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
	}
}

void DrawableAnimation::setAnimationTime(float time)
{
	if (m_currentAnimation->getKeyframes().size() == 0)
		return;

	m_currentAnimationTime = Clamp<float>(time, m_currentAnimation->getKeyframes().front().timestamp, m_currentAnimation->getKeyframes().back().timestamp);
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
	if (m_blendAnimation != nullptr && m_blendAnimation->getId() == id)
		return; // blend already active, ignore call

	if (m_blendAnimation != nullptr)
	{
		// replace current animation with blend animation
		m_currentAnimation = m_blendAnimation;
		m_currentAnimationTime = m_blendAnimationTime;
		m_animationSpeed = speed;
	}
	// set new blend animation
	m_blendAnimation = m_meshAnimation.get().getAnimation(id);
	m_blendAnimationTime = 0.0f;
	m_animationSpeed = speed;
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

void DrawableAnimation::applyCustomBoneMatrix(Keyframe& keyframe)
{
	//For the head movment 
	bool first = false;
	for (int j : m_childIndexes)
	{
		Bone* currentBone = m_meshAnimation.get().getRootBone()->searchChild(j);
		if (currentBone != nullptr)
		{
			//Need to get the inverse bind transform for each child
			float4x4 inverseBindTransform = m_meshAnimation.get().m_inverseBinds[j];

			if (first == false)
			{
				//m_boneMatrix.Decompose();
				keyframe.transforms[j] *= inverseBindTransform.Invert() * m_boneMatrix * inverseBindTransform;
				currentBone->setCurrentTransform(keyframe.transforms[j]);
				first = true;
			}
			else
			{
				Bone* parent = currentBone->getParent();
				if (parent != nullptr)
				{
					float4x4 parentTransform = parent->getCurrentTransform();

					keyframe.transforms[j] = /*inverseBindTransform.Invert() * inverseBindTransform **/ parentTransform;
					currentBone->setCurrentTransform(keyframe.transforms[j]);
				}
			}
		}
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

	m_childIndexes.clear();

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
	return parentBone->searchChild(index);
}

void DrawableAnimation::getChildIndices(Bone* parentBone, std::vector<int>& indexes)
{
	if (parentBone->getNrOfChildren() == 0)
	{
		return;
	}

	for (auto* child : parentBone->getChildren())
	{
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
	const std::vector <Keyframe>& boneKeyframes = boneAnimation->getKeyframes();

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


