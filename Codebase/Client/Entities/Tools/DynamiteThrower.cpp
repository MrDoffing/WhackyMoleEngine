#include "pch.h"
#include "DynamiteThrower.h"
#include "Dynamite.h"
#include "Controls.h"
#include "Scene.h"

float3 DynamiteThrower::calcThrowPos() const
{
	float3 dynamitePos = getPosition() + getUp() * -0.12f;
	float3 intersectionPoint;
	float3 intersectionNormal;
	float dynamiteHoldRange = 0.301f;
	float dist = dynamiteHoldRange;
	if (getScene())
		getScene()->m_mc->raycast(dynamitePos, getForward(), dist, intersectionPoint, intersectionNormal);
	if (dist <= dynamiteHoldRange)
	{
		dynamitePos += getForward() * (dist - 0.1f);
	}
	else
	{
		dynamitePos += getForward() * (dynamiteHoldRange - 0.01f);
	}
	return dynamitePos;
}

bool DynamiteThrower::mayThrow() const
{
	return m_throwTimer == 0.f;
}

InstanceID DynamiteThrower::createDynamite() const
{
	if (!SceneItem::isLinked())
		return INSTANCE_ID_NULL;

	float3 dynamitePos = calcThrowPos();
	std::shared_ptr<GameObject> bombPtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Bomb, dynamitePos);
	Dynamite* heldDynamitePtr = static_cast<Dynamite*>(bombPtr.get());
	heldDynamitePtr->init(Client::getInstance()->getClientId(), Dynamite::BombType::Bomb);

	heldDynamitePtr->physicsActive(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->setHeld(true);
	heldDynamitePtr->setColor(Client::getInstance()->m_playerColor);
	heldDynamitePtr->ignite(m_fuseTime);

	return heldDynamitePtr->getID();
}

void DynamiteThrower::updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const
{
	if (heldDynamite.get() == nullptr)
		return;

	float3 dynamitePos = calcThrowPos();
	heldDynamite->setRotation(getRotation());
	heldDynamite->setPosition(dynamitePos);
}

void DynamiteThrower::throwDynamite(std::shared_ptr<GameObject>& heldDynamite) const
{
	if (heldDynamite.get() == nullptr)
		return;

	float3 dynamitePos = calcThrowPos();
	float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
	throwVec.Normalize();

	Dynamite* heldDynamitePtr = static_cast<Dynamite*>(heldDynamite.get());
	heldDynamitePtr->physicsActive(true);
	heldDynamitePtr->setHeld(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->addForce(throwVec * 500.0f);
}

void DynamiteThrower::_draw(const float4x4& matrix)
{
}

void DynamiteThrower::_update(double dt)
{
	// Update throw timer
	if (m_throwTimer > 0.0f)
	{
		m_throwTimer = max(m_throwTimer - (float)dt, 0.f);
	}

	// Dispatch throw cooldown
	const bool holdingDynamite = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL);
	BombCooldownEvent event;
	event.percentage = (holdingDynamite ? 1.f : m_throwTimer / m_throwCooldown);
	event.dispatch();
}

void DynamiteThrower::updateInteraction(double dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(m_heldDynamiteInstanceID);
	bool explodedBeforeThrow = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL && heldDynamite.get() == nullptr);

	// Initiate throw
	if (mayThrow() && Controls::controlPressed(Controls::THROW)) {
		m_heldDynamiteInstanceID = createDynamite();
	}
	// Cook dynamite
	else if (heldDynamite.get() && Controls::controlDown(Controls::THROW))
	{
		updateHeldDynamite(heldDynamite);
	}
	// Throw dynamite
	bool isThrown = (heldDynamite.get() && Controls::controlReleased(Controls::THROW));
	if (isThrown || explodedBeforeThrow)
	{
		// Start throw cooldown
		m_throwTimer = m_throwCooldown;

		// Throw dynamite
		throwDynamite(heldDynamite);

		// Clear held dynamite
		m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	}
}

void DynamiteThrower::reset()
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	if (m_heldDynamiteInstanceID != INSTANCE_ID_NULL) {
		std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(m_heldDynamiteInstanceID);
		if (heldDynamite.get()) {
			throwDynamite(heldDynamite);
		}
	}
	m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	m_throwTimer = 0.f;
}

DynamiteThrower::DynamiteThrower()
	: ExplosionTool(ExplosionToolType::Dynamite)
{
}
