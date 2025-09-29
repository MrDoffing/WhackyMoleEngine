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

	ObjectRoot m_sceneRoot;
	bool m_setupCharacter = true;
	float m_camOrbit = 0;
	bool m_camOrbitEnabled = false;
	std::shared_ptr<UIEllipse> m_camOrbitHitbox;

public:
	CharacterPreviewer();
	~CharacterPreviewer();
	
	void draw();
	void update(float dt);

	void setColor(Color color);
	void setCamOrbitHitbox(std::shared_ptr<UIEllipse> hitbox);

};

