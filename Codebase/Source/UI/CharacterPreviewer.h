#pragma once
#include "DrawableMesh.h"
#include "ObjectRoot.h"
#include "CommonMenuFoundation.h"
#include "AnimationObject.h"

class CharacterPreviewer
{
private:

	std::shared_ptr<AnimationObject> m_character;

	DrawableMesh m_eyeLeft;
	DrawableMesh m_eyeRight;
	DrawableMesh m_hat;

	DrawableMesh m_meleeTool;
	DrawableMesh m_explosionTool;

	ObjectRoot m_sceneRoot;
	float m_camOrbit = 0;
	bool m_camOrbitEnabled = false;
	bool m_camOrbitLocked = false;
	std::shared_ptr<UIEllipse> m_camOrbitHitbox;

	bool setEyes(const std::string& fbxNameEye_L, const std::string& fbxNameEye_R);

public:
	CharacterPreviewer();
	~CharacterPreviewer();
	
	void draw();
	void update(float dt);

	bool setMeleeTool(MeleeToolType type);
	bool setExplosionTool(ExplosionToolType type);
	bool setMovementTool(MovementToolType type);
	bool setHat(const std::string& fbxName);
	void setColor(Color color);

	void lockCameraOrbit(bool state);
	bool isCameraOrbitLocked() const;
	std::shared_ptr<UIEllipse> getCameraOrbitHitbox();

};

