#include "pch.h"
#include "RocketThrower.h"
#include "Rocket.h"
#include "Controls.h"
#include "Scene.h"
#include "Localization.h"

//static constexpr float c_rocketModelScale{ 0.035f };
float4x4 RocketThrower::calcThrowPosOffset() const
{
	static Transformation transform;

	//transform.setScale(c_rocketModelScale);
	transform.setPosition(float3(0.17f, -0.2f, 0.15f));
	transform.setRotation(Quaternion(0.54f, 0.f, 0.f, 0.843f));

	return transform.getMatrix();
}

float4x4 RocketThrower::calcHandMatrix() const
{
	float3 toolOffset{};
	float4x4 boneMatrix = getScene()->getPlayer().getAnimatedCharacter().getBoneMatrix(49);
	float4x4 toolMatrix = float4x4::CreateRotationX(DirectX::XM_PI / 2) * boneMatrix;
	//float4x4 toolMatrix = float4x4::CreateScale(c_rocketModelScale)* float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(toolOffset) * boneMatrix  ;
	return toolMatrix;
}

void RocketThrower::_draw(const float4x4& matrix)
{
	if (mayFire())
	{
		const float4x4 newMatrix = calcHandMatrix();

		Graphics::getInstance()->debugDraw_model("Firework.fbx", newMatrix, float3{ 1.f,1.f,1.f });
	}
}

void RocketThrower::_update(float dt)
{
	// Update throw timer
	if (m_throwTimer > 0.0f)
	{
		m_throwTimer = max(m_throwTimer - dt, 0.f);
	}

	// Dispatch throw cooldown
	BombCooldownEvent event;
	event.percentage = (m_throwTimer / m_throwCooldown);
	event.dispatch();
}

bool RocketThrower::mayFire() const
{
	return m_throwTimer == 0.f;
}

void RocketThrower::updateInteraction(float dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	if (mayFire() && Controls::controlPressed(Controls::PRIMARY)) {
		m_throwTimer = m_throwCooldown; // start cooldown
		float3 pos = getPosition() + getForward() * 0.2f;
		DirectX::SimpleMath::Quaternion rot = getRotation();
		std::shared_ptr<GameObject> objectPtr = scene.createNetworkGameObject(Scene::NetworkClass::NOT_Rocket, pos, rot);
		Rocket* rocketPtr = static_cast<Rocket*>(objectPtr.get());
		rocketPtr->init(Network::getInstance()->getClientId());

		getScene()->getPlayer().triggerDigAnim(NetShared::AnimationEvent::AnimationType::Pickaxe_Mining, 2.f, RightArmAnimMode::Single);
	}
}

void RocketThrower::reset()
{
}

RocketThrower::RocketThrower()
	: ExplosionTool(ExplosionToolType::RocketLauncher)
{
	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::ExplosiveTool;
	event.toolName = Localization::getWString(L"ui.tools.rocket");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"rocket.svg",
			Localization::getWString(L"ui.tools.controls.rocket.fire"),
			(int)Controls::ControlFunction::PRIMARY,
			Localization::getWString(L"ui.tools.controls.rocket.fire_desc")
		});
	event.dispatch();
}