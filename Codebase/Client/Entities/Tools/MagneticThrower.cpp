#include "pch.h"
#include "MagneticThrower.h"
#include "MagneticBomb.h"
#include "Controls.h"
#include "Scene.h"

float3 MagneticThrower::calcThrowPos() const
{
	float3 dynamitePos = getPosition() + getUp() * -0.12f;
	float3 intersectionPoint;
	float3 intersectionNormal;
	const float dynamiteHoldRange = 0.301f;
	float dist = dynamiteHoldRange;
	if (getScene())
		getScene()->m_mc->raycast(dynamitePos, getForward(), dist, intersectionPoint, intersectionNormal);

	dynamitePos += getForward() * (min(dist, dynamiteHoldRange) - 0.1f);
	return dynamitePos;
}

bool MagneticThrower::mayThrow() const
{
	return m_throwCooldown.isFull();
}

InstanceID MagneticThrower::createDynamite() const
{
	if (!SceneItem::isLinked())
		return INSTANCE_ID_NULL;

	float3 dynamitePos = calcThrowPos();
	std::shared_ptr<GameObject> bombPtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_MagneticBomb, dynamitePos);
	MagneticBomb* heldDynamitePtr = static_cast<MagneticBomb*>(bombPtr.get());
	heldDynamitePtr->init(Client::getInstance()->getClientId());

	heldDynamitePtr->physicsActive(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->setHeld(true);
	heldDynamitePtr->setColor(Client::getInstance()->m_playerColor);

	heldDynamitePtr->ignite();
	return heldDynamitePtr->getID();
}

void MagneticThrower::updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const
{
	if (heldDynamite.get() == nullptr)
		return;

	heldDynamite->setRotation(getRotation());
	heldDynamite->setPosition(calcThrowPos());

}

void MagneticThrower::throwDynamite(std::shared_ptr<GameObject>& heldDynamite) const
{
	if (heldDynamite.get() == nullptr)
		return;

	MagneticBomb* heldDynamitePtr = static_cast<MagneticBomb*>(heldDynamite.get());
	float3 throwVec = getForward() + float3(0.0f, 0.2f, 0.0f);
	throwVec.Normalize();
	heldDynamitePtr->physicsActive(true);
	heldDynamitePtr->setHeld(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(calcThrowPos());
	heldDynamitePtr->addForce(throwVec * 600.0f);
	heldDynamitePtr->setColor(Client::getInstance()->m_playerColor);
}

void MagneticThrower::_draw(const float4x4& matrix)
{
}

void MagneticThrower::_update(double dt)
{
	m_throwCooldown.update();

	// Dispatch throw cooldown
	const bool holdingDynamite = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL);
	BombCooldownEvent event;
	event.percentage = (holdingDynamite ? 1.f : m_throwCooldown.getFrac());
	event.dispatch();
}

void MagneticThrower::onUnequipped()
{
	reset();
}

void MagneticThrower::updateInteraction(double dt)
{
	if (!SceneItem::isLinked())
		return;

	std::shared_ptr<GameObject> heldDynamite = getScene()->getGameObject(m_heldDynamiteInstanceID);
	const bool isThrown = heldDynamite.get() && Controls::controlReleased(Controls::PRIMARY);
	const bool explodedBeforeThrow = m_heldDynamiteInstanceID != INSTANCE_ID_NULL && heldDynamite.get() == nullptr;	

	// Initiate throw
	if (mayThrow() && Controls::controlPressed(Controls::PRIMARY))
	{
		m_heldDynamiteInstanceID = createDynamite();
	}
	// Cook dynamite
	else if (heldDynamite.get() && Controls::controlDown(Controls::PRIMARY))
	{
		updateHeldDynamite(heldDynamite);
	}
	// Throw dynamite
	else if (isThrown || explodedBeforeThrow)
	{
		// Start throw cooldown
		m_throwCooldown.consume();
		// Throw dynamite
		throwDynamite(heldDynamite);

		// Clear held dynamite
		m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	}
}

void MagneticThrower::reset()
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	if (m_heldDynamiteInstanceID != INSTANCE_ID_NULL) 
	{
		std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(m_heldDynamiteInstanceID);
		if (heldDynamite.get())
			throwDynamite(heldDynamite);
	}
	m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	m_throwCooldown.consume();
}

MagneticThrower::MagneticThrower()
	: ExplosionTool(ExplosionToolType::MagneticBomb)
{
}
