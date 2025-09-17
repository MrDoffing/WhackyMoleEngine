#include "pch.h"
#include "MagneticThrower.h"
#include "MagneticBomb.h"
#include "Controls.h"
#include "Scene.h"
#include "Localization.h"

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

	heldDynamitePtr->init(Network::getInstance()->getClientId());
	heldDynamitePtr->physicsActive(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->setHeld(true);
	heldDynamitePtr->setColor(getScene()->getPlayer().getPlayerState()->getData().teamColor);

	return heldDynamitePtr->getID();
}

void MagneticThrower::updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const
{
	if (heldDynamite.get() == nullptr)
		return;

	float3 toolOffset{};
	float4x4 boneMatrix = getScene()->getPlayer().getAnimatedCharacter().getBoneMatrix(32);
	float4x4 toolMatrix = float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(toolOffset) * boneMatrix;
	float3 scale, position;
	Quaternion rotation;
	toolMatrix.Decompose(scale, rotation, position);

	heldDynamite->setRotation(rotation);
	heldDynamite->setPosition(position);
}

void MagneticThrower::throwDynamite(std::shared_ptr<GameObject>& heldDynamite)
{
	if (heldDynamite.get() == nullptr)
		return;

	float3 dynamitePos = calcThrowPos();
	MagneticBomb* heldDynamitePtr = static_cast<MagneticBomb*>(heldDynamite.get());
	float3 throwVec = getForward() + float3(0.0f, 0.2f, 0.0f);
	throwVec.Normalize();
	heldDynamitePtr->physicsActive(true);
	heldDynamitePtr->setHeld(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->addForce(throwVec * 600.0f);
	float3 color = (getScene() ? getScene()->getPlayer().getPlayerState()->getData().teamColor : float3::One);
	heldDynamitePtr->setColor(color);

	m_throwSound.setPosition(dynamitePos);
	m_throwSound.play();

	// Clear held dynamite
	m_heldDynamiteInstanceID = INSTANCE_ID_NULL;

	getScene()->getPlayer().triggerDigAnim(NetShared::AnimationEvent::AnimationType::Pickaxe_Mining, 2.f, RightArmAnimMode::Single);
}

void MagneticThrower::igniteDynamite(std::shared_ptr<GameObject>& heldDynamite)
{
	if (heldDynamite.get() == nullptr)
		return;
	MagneticBomb* heldDynamitePtr = static_cast<MagneticBomb*>(heldDynamite.get());
	if (heldDynamitePtr->getState() == MagneticBomb::State::Idle)
	{
		m_heldIgnited = true;
		heldDynamitePtr->ignite();
	}
}

void MagneticThrower::_draw(const float4x4& matrix)
{
}

void MagneticThrower::_update(float dt)
{
	if (!SceneItem::isLinked())
		return;

	m_throwCooldown.update();

	// Dispatch throw cooldown
	const bool holdingDynamite = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL);
	BombCooldownEvent event;
	event.percentage = (holdingDynamite ? 1.f : m_throwCooldown.getFrac());
	event.dispatch();

	// create held bomb if ready to throw
	if (mayThrow() && m_heldDynamiteInstanceID == INSTANCE_ID_NULL)
	{
		m_heldDynamiteInstanceID = createDynamite();
		m_heldIgnited = false;
	}

	// update bomb
	std::shared_ptr<GameObject> heldDynamite = getScene()->getGameObject(m_heldDynamiteInstanceID);
	if (heldDynamite)
	{
		// update bomb
		updateHeldDynamite(heldDynamite);
		heldDynamite->setVisibility(ExplosionTool::isEquipped());
	}
}

void MagneticThrower::onUnequipped()
{
	if (!SceneItem::isLinked())
		return;
	std::shared_ptr<GameObject> heldDynamite = getScene()->getGameObject(m_heldDynamiteInstanceID);

	bool isIgnited = (heldDynamite && m_heldIgnited);
	if (isIgnited) {
		throwDynamite(heldDynamite);
	}
}

void MagneticThrower::updateInteraction(float dt)
{
	if (!SceneItem::isLinked())
		return;
	if (IO::get()->getMouseMode() != DirectX::Mouse::MODE_RELATIVE)  // in menu
		return;

	std::shared_ptr<GameObject> heldDynamite = getScene()->getGameObject(m_heldDynamiteInstanceID);
	const bool isThrown = heldDynamite.get() && Controls::controlReleased(Controls::PRIMARY);
	const bool explodedBeforeThrow = m_heldDynamiteInstanceID != INSTANCE_ID_NULL && heldDynamite.get() == nullptr;

	// Initiate throw
	if (mayThrow() && Controls::controlDown(Controls::PRIMARY))
	{
		igniteDynamite(heldDynamite);
	}
	// Throw dynamite
	else if (isThrown || explodedBeforeThrow)
	{
		// Start throw cooldown
		m_throwCooldown.consume();
		igniteDynamite(heldDynamite);		// in case missed 
		// Throw dynamite
		throwDynamite(heldDynamite);
	}
}

void MagneticThrower::reset()
{
	//if (!SceneItem::isLinked())
	//	return;
	//Scene& scene = *getScene();

	//if (m_heldDynamiteInstanceID != INSTANCE_ID_NULL) 
	//{
	//	std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(m_heldDynamiteInstanceID);
	//	if (heldDynamite.get())
	//		throwDynamite(heldDynamite);
	//}
	//m_heldDynamiteInstanceID = INSTANCE_ID_NULL;
	//m_throwCooldown.consume();
}

MagneticThrower::MagneticThrower()
	: ExplosionTool(ExplosionToolType::MagneticBomb)
{
	m_heldDynamiteInstanceID = createDynamite();
	m_throwSound.setSound("bombThrow");

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::ExplosiveTool;
	event.toolName = Localization::getWString(L"ui.tools.magnetic");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"dynamite.svg",
			Localization::getWString(L"ui.tools.controls.magnetic.throw"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.magnetic.throw_desc")
	});
	event.dispatch();
}
