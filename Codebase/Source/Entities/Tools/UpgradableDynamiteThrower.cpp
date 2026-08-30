#include "pch.h"
#include "UpgradableDynamiteThrower.h"
#include "Controls.h"
#include "Scene.h"
#include "UIEvents.h"
#include "Localization.h"

// Yes, I'm bad at naming. Calculate position while held (but in process of throwing). For 1:st person
float3 UpgradableDynamiteThrower::calcThrowPos() const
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

bool UpgradableDynamiteThrower::mayThrow() const
{
	return m_throwTimer == 0.f;
}

InstanceID UpgradableDynamiteThrower::createDynamite()
{
	if (!SceneItem::isLinked())
		return INSTANCE_ID_NULL;

	float3 dynamitePos = calcThrowPos();
	std::shared_ptr<GameObject> bombPtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Bomb, dynamitePos);
	Dynamite* heldDynamitePtr = static_cast<Dynamite*>(bombPtr.get());
	heldDynamitePtr->init(Network::getInstance()->getClientId(), m_throwBombType);

	heldDynamitePtr->physicsActive(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->setHeld(true);
	heldDynamitePtr->setColor(getScene()->getPlayer().getPlayerState()->getData().teamColor);
	getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Bomb_Reload, 2.f, RightArmAnimMode::Single);

	m_heldIgnited = false;

	return heldDynamitePtr->getID();
}

void UpgradableDynamiteThrower::updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const
{
	if (heldDynamite.get() == nullptr)
		return;


	float3 toolOffset{};
	float4x4 boneMatrix = getScene()->getPlayer().getAnimatedCharacter().getBoneMatrix(49);
	float4x4 toolMatrix = float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(toolOffset) * boneMatrix;

	float3 scale, position;
	Quaternion rotation;
	toolMatrix.Decompose(scale, rotation, position);

	heldDynamite->setRotation(rotation);
	heldDynamite->setPosition(position);


	// 1:st person
	//float3 dynamitePos = calcThrowPos();
	//heldDynamite->setRotation(getRotation());
	//heldDynamite->setPosition(dynamitePos);
}

void UpgradableDynamiteThrower::throwDynamite(std::shared_ptr<GameObject>& heldDynamite)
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
	m_throwSound.setPosition(dynamitePos);
	m_throwSound.play();

	// Start throw cooldown
	m_throwTimer = m_throwCooldown;

	m_heldIgnited = false;

	// clear held dynamite
	m_heldDynamiteInstanceID = INSTANCE_ID_NULL;

	getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Bomb_Throwing, 2.f, RightArmAnimMode::Single);

}

void UpgradableDynamiteThrower::igniteDynamite(std::shared_ptr<GameObject>& heldDynamite)
{
	if (heldDynamite.get() == nullptr)
		return;

	Dynamite* heldDynamitePtr = static_cast<Dynamite*>(heldDynamite.get());
	heldDynamitePtr->ignite(m_fuseTime);
	m_heldIgnited = true;
	//getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Bomb_Holding, 1.f, RightArmAnimMode::Looping);

	BombFuseAndExplosionEvent event;
	event.detonationCountDown = m_fuseTime;
	event.dispatch();
}

void UpgradableDynamiteThrower::_draw(const float4x4& matrix)
{
}

void UpgradableDynamiteThrower::_update(float dt)
{
	if (!SceneItem::isLinked())
		return;

	// Update throw timer
	if (m_throwTimer > 0.0f)
	{
		m_throwTimer = max(m_throwTimer - dt, 0.f);
	}

	// Dispatch throw cooldown
	const bool holdingDynamite = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL && m_heldIgnited);
	BombCooldownEvent event;
	event.percentage = (holdingDynamite ? 1.f : m_throwTimer / m_throwCooldown);
	event.dispatch();

	// create held bomb if ready to throw
	if (mayThrow() && m_heldDynamiteInstanceID == INSTANCE_ID_NULL) {
		m_heldDynamiteInstanceID = createDynamite();
	}

	// update bomb
	std::shared_ptr<GameObject> heldDynamite = getScene()->getGameObject(m_heldDynamiteInstanceID);
	if (heldDynamite)
	{
		updateHeldDynamite(heldDynamite);
		heldDynamite->setVisibility(ExplosionTool::isEquipped());
	}

	if (m_heldDynamiteInstanceID != INSTANCE_ID_NULL && heldDynamite.get() == nullptr)
	{
		m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
		m_throwTimer = m_throwCooldown;
	}

}

void UpgradableDynamiteThrower::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (UpgradeEvent::getEventID() == id) {
		const UpgradeEvent* data = static_cast<const UpgradeEvent*>(e);
		switch (data->upgrade)
		{
		case UpgradeEvent::Upgrade::BombStrength1:
			m_throwBombType = Dynamite::BombType::BombUpgrade1;
			break;
		case UpgradeEvent::Upgrade::BombStrength2:
			m_throwBombType = Dynamite::BombType::BombUpgrade2;
			break;
		case UpgradeEvent::Upgrade::BombStrength3:
			m_throwBombType = Dynamite::BombType::BombUpgrade3;
			break;
		case UpgradeEvent::Upgrade::BombCooldown1:
			m_throwCooldown = 3.0f;
			break;
		case UpgradeEvent::Upgrade::BombCooldown2:
			m_throwCooldown = 1.5f;
			break;
		case UpgradeEvent::Upgrade::BombCooldown3:
			m_throwCooldown = 0.75f;
			break;
		}
	}
}

void UpgradableDynamiteThrower::onUnequipped()
{
	if (!SceneItem::isLinked())
		return;
	std::shared_ptr<GameObject> heldDynamite = getScene()->getGameObject(m_heldDynamiteInstanceID);
	bool isIgnited = (heldDynamite && m_heldIgnited);
	if (isIgnited) {
		throwDynamite(heldDynamite);
	}
}

void UpgradableDynamiteThrower::updateInteraction(float dt)
{
	if (!SceneItem::isLinked())
		return;
	if (IO::get()->getMouseMode() != DirectX::Mouse::MODE_RELATIVE)	// in menu
		return;
	Scene& scene = *getScene();

	std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(m_heldDynamiteInstanceID);
	bool explodedBeforeThrow = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL && heldDynamite.get() == nullptr);

	// Initiate throw
	if (mayThrow() && Controls::controlPressed(Controls::PRIMARY) && !m_heldIgnited) {
		igniteDynamite(heldDynamite);
	}
	// Throw dynamite
	bool isThrown = (heldDynamite.get() && Controls::controlReleased(Controls::PRIMARY));
	if ((isThrown || explodedBeforeThrow) && m_heldIgnited)
	{
		// Throw dynamite
		throwDynamite(heldDynamite);
	}
}

void UpgradableDynamiteThrower::reset()
{
	//if (!SceneItem::isLinked())
	//	return;
	//Scene& scene = *getScene();


}

UpgradableDynamiteThrower::UpgradableDynamiteThrower()
	: ExplosionTool(ExplosionToolType::Dynamite)
{
	m_heldDynamiteInstanceID = createDynamite();

	m_throwSound.setSound("bombThrow");

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::ExplosiveTool;
	event.toolName = Localization::getWString(L"ui.tools.dynamite");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"bomb.svg",
			Localization::getWString(L"ui.tools.controls.dynamite.throw"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.dynamite.throw_desc")
		});
	event.dispatch();

	EventListener::attach<UpgradeEvent>();
}