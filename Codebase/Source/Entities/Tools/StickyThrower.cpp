#include "pch.h"
#include "StickyThrower.h"
#include "DetonableSticky.h"
#include "Controls.h"
#include "Scene.h"
#include "Localization.h"

float3 StickyThrower::calcThrowPos() const
{
	float3 dynamitePos = getPosition() +getUp() * -0.06f;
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

bool StickyThrower::mayThrow() const
{
	return m_throwTimer == 0.f;
}

InstanceID StickyThrower::createDynamite() const
{
	if (!SceneItem::isLinked())
		return INSTANCE_ID_NULL;

	float3 dynamitePos = calcThrowPos();
	std::shared_ptr<GameObject> bombPtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_DetonableSticky, dynamitePos);
	DetonableSticky* heldDynamitePtr = static_cast<DetonableSticky*>(bombPtr.get());
	heldDynamitePtr->init(Network::getInstance()->getClientId());

	heldDynamitePtr->physicsActive(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->setHeld(true);
	heldDynamitePtr->setColor(getScene()->getPlayer().getPlayerState()->getData().teamColor);
	getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Bomb_Reload, 2.f, RightArmAnimMode::Single);

	return heldDynamitePtr->getID();
}

void StickyThrower::updateHeldDynamite(std::shared_ptr<GameObject>& heldDynamite) const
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
}

void StickyThrower::throwDynamite(std::shared_ptr<GameObject>& heldDynamite)
{
	if (heldDynamite.get() == nullptr)
		return;

	float3 dynamitePos = calcThrowPos();
	float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
	throwVec.Normalize();

	DetonableSticky* heldDynamitePtr = static_cast<DetonableSticky*>(heldDynamite.get());
	heldDynamitePtr->physicsActive(true);
	heldDynamitePtr->setHeld(false);
	heldDynamitePtr->setRotation(getRotation());
	heldDynamitePtr->setPosition(dynamitePos);
	heldDynamitePtr->addForce(throwVec * 500.0f);
	heldDynamitePtr->addTorque(RandomFloat3(-10.f, 10.f));
	heldDynamitePtr->ignite();

	m_throwSound.setPosition(dynamitePos);
	m_throwSound.play();

	m_throwTimer = m_throwCooldown; // start cooldown

	// clear held dynamite
	m_heldDynamiteInstanceID = INSTANCE_ID_NULL;

	getScene()->getPlayer().triggerDigAnim(PlayerStateMachine::Animation::Bomb_Throwing, 2.f, RightArmAnimMode::Single);
}

void StickyThrower::explodeDynamite(std::shared_ptr<GameObject>& heldDynamite) const
{
	if (heldDynamite.get() == nullptr)
		return;

	DetonableSticky* heldDynamitePtr = static_cast<DetonableSticky*>(heldDynamite.get());
	heldDynamitePtr->explode();
}

void StickyThrower::_draw(const float4x4& matrix)
{
}

void StickyThrower::_update(float dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	// Update throw timer
	if (m_throwTimer > 0.0f)
	{
		m_throwTimer = max(m_throwTimer - dt, 0.f);
	}

	// Dispatch throw cooldown
	const bool holdingDynamite = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL);
	BombCooldownEvent event;
	event.percentage = (holdingDynamite ? 1.f : m_throwTimer / m_throwCooldown);
	event.dispatch();

	if (!m_detonateBombs && mayThrow() && m_activeDynamites.size() < m_maxNrOfDynamites && m_heldDynamiteInstanceID == INSTANCE_ID_NULL) {
		m_heldDynamiteInstanceID = createDynamite();
	}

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

void StickyThrower::onUnequipped()
{
}

void StickyThrower::updateInteraction(float dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	//std::vector<std::shared_ptr<GameObject>> heldDynamites;
	//for (InstanceID id : m_heldDynamiteInstanceID)
	//	heldDynamites.push_back(scene.getGameObject(id));

	//bool explodedBeforeThrow = (m_heldDynamiteInstanceID != INSTANCE_ID_NULL && heldDynamite.get() == nullptr);

	if (!m_detonateBombs && Controls::controlPressed(Controls::PRIMARY))
	{
		if (m_heldDynamiteInstanceID != INSTANCE_ID_NULL && mayThrow())
		{
			m_activeDynamites.push_back(m_heldDynamiteInstanceID);
			std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(m_heldDynamiteInstanceID);
			throwDynamite(heldDynamite);
			m_state = BombState::Alive;

			DetonableInfoEvent e;
			e.nrOfDetonablesLeft = static_cast<int>(m_maxNrOfDynamites - m_activeDynamites.size());
			e.dispatch();
		}

		m_buttonDownTimer = m_buttonDownExplodeTimeOriginal;
	}
	
	if (m_activeDynamites.size() > 0 && Controls::controlPressed(Controls::PRIMARY_SPECIAL))
	{
		m_detonateBombs = true;
	}

	// Detonate dynamites
	if (m_detonateBombs)
	{
		m_buttonDownTimer += dt;
		if (m_buttonDownTimer > m_buttonDownExplodeTime)
		{
			std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(m_activeDynamites.front());
			if (m_activeDynamites.size() > 0)
				m_activeDynamites.erase(m_activeDynamites.begin());
			m_buttonDownExplodeTime += m_explosionIntervalTime;
			m_explosionIntervalTime *= 0.92;
			explodeDynamite(heldDynamite);

			if (m_activeDynamites.size() == 0)
			{
				m_buttonDownExplodeTime = m_buttonDownExplodeTimeOriginal;
				m_explosionIntervalTime = m_explosionIntervalTimeOriginal;
				m_detonateBombs = false;

				DetonableInfoEvent e;
				e.nrOfDetonablesLeft = m_maxNrOfDynamites;
				e.dispatch();
			}
		}
	}
}

void StickyThrower::reset()
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	for (InstanceID id : m_activeDynamites)
	{
		std::shared_ptr<GameObject> heldDynamite = scene.getGameObject(id);
		if (heldDynamite.get())
		{
			//explodeDynamite(heldDynamite);
			heldDynamite->markForDeletion();
		}
	}
	m_state = BombState::Inactive;
	m_activeDynamites.clear();
	m_detonateBombs = false;
	m_throwTimer = 0.f;

	DetonableInfoEvent e;
	e.nrOfDetonablesLeft = m_maxNrOfDynamites;
	e.dispatch();
}

StickyThrower::StickyThrower()
	: ExplosionTool(ExplosionToolType::DetonableSticky)
{
	m_throwSound.setSound("bombThrow");

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::ExplosiveTool;
	event.toolName = Localization::getWString(L"ui.tools.detonable");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"detonable.svg",
			Localization::getWString(L"ui.tools.controls.detonable.throw"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.detonable.throw_desc")
		});
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"detonable.svg",
			Localization::getWString(L"ui.tools.controls.detonable.detonate"),
			(int)Controls::ControlFunction::PRIMARY_SPECIAL,
			Localization::getWString(L"ui.tools.controls.detonable.detonate_desc")
		});
	event.dispatch();
}
