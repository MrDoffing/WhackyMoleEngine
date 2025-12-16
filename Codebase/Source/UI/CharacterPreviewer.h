#pragma once
#include "DrawableMesh.h"
#include "ObjectRoot.h"
#include "CommonMenuFoundation.h"
#include "AnimationObject.h"


class CharacterPreviewer
{
private:
	class ToolPreview
	{
	public:
		DrawableAnimation mesh;
		float4x4 drawMatrix = float4x4::Identity;
		int boneId = 0;
		int animationId = -1;
		bool setAnimation = true;

		ToolPreview() {};

		void draw(std::shared_ptr<AnimationObject>& parent, const float4x4& matrix = float4x4::Identity)
		{
			if (mesh.isLoaded())
				mesh.draw(drawMatrix * parent->getAnimation().getBoneMatrix(boneId) * matrix);
		}

		void update(float dt)
		{
			if (animationId >= 0 && setAnimation && mesh.isLoaded())
			{
				setAnimation = false;
				mesh.setAnimation(animationId);
			}

			if (animationId >= 0 && mesh.isLoaded())
				mesh.update(dt);
		}
	};

private:

	enum CharacterState {
		Idle,
		SwappingTool,
		loading
	};

	enum RightHandToolType {
		Melee,
		Explosive
	};

	std::shared_ptr<AnimationObject> m_character;
	CharacterState m_state = CharacterState::loading;

	ToolPreview m_eyeLeft;
	ToolPreview m_eyeRight;
	ToolPreview m_hat;

	ToolPreview m_meleeTool;
	ToolPreview m_explosionTool;
	ToolPreview m_movementTool;

	RightHandToolType m_currentRightHandTool = RightHandToolType::Melee;
	RightHandToolType m_desiredRightHandTool = RightHandToolType::Melee;

	ObjectRoot m_sceneRoot;
	float m_cameraDistance = 1.0f;
	float m_camOrbit = 0;
	bool m_camOrbitEnabled = false;
	bool m_camOrbitLocked = false;
	std::shared_ptr<UIEllipse> m_camOrbitHitbox;

	bool setEyes(const std::string& fbxNameEye_L, const std::string& fbxNameEye_R);
	void updateInteractions(float dt);

public:
	CharacterPreviewer();
	~CharacterPreviewer();
	
	void draw();
	void update(float dt);

	void swapToolToMelee();
	void swapToolToExplosive();
	bool setMeleeTool(MeleeToolType type);
	bool setExplosionTool(ExplosionToolType type);
	bool setMovementTool(MovementToolType type);
	bool setHat(HatType type);
	void setColor(Color color);

	void setCameraDistance(float distance);
	void lockCameraOrbit(bool state);
	bool isCameraOrbitLocked() const;
	std::shared_ptr<UIEllipse> getCameraOrbitHitbox();

};

