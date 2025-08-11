#include "pch.h"
#include "GrappleTool.h"
#include "Controls.h"
#include "Events.h"
#include "Scene.h"
#include "Localization.h"

void GrappleTool::_draw(const float4x4& matrix)
{
	m_grapple.draw(); // position and rotation are set in update
}

void GrappleTool::_update(double dt)
{
	// Grappling Hook
	if (!m_grapple.isLinked() && isLinked())
		m_grapple.link(getScene());
	m_grapple.setPosition(getPosition());
	m_grapple.setRotation(getRotation());
	m_grapple.update(dt);

	// UI Events
	{ // sendHookReachabilityToHUD
		GrapplingReachabilityEvent event;
		event.reachability = m_grapple.getHookGrabability();
		event.dispatch();
	}
	{ // sendHookCooldownToHUD
		GrapplingCooldownEvent event;
		event.percentage = m_grapple.getCooldown();
		event.dispatch();
	}
	{ // sendHookChargesToHUD
		GrapplingChargeEvent event;
		event.chargesRemaining = m_grapple.getRemainingCharges();
		event.dispatch();
	}

	DrawableAnimation& anim = getScene()->getPlayer().getAnimatedCharacter();
	float4x4 boneMatrix = anim.getBoneMatrix(8) * m_grapple.getMatrix().Invert();
	//float4x4 toolMatrix = float4x4::CreateRotationX(DirectX::XM_PI / 2) * boneMatrix;
	float4x4 toolMatrix = boneMatrix;

	m_grapple.setLocalHookBasePosition(float3::Transform(float3(), toolMatrix));
}

void GrappleTool::updateInteraction(double dt)
{
	// Hook Dash
	bool hookGrabbed = m_grapple.getHookState() == GrapplingHook::HookState::Hook_Grabbed;
	if (hookGrabbed && Controls::controlPressed(Controls::JUMP))
	{
		GameObject& object = MovementTool::getObject();
		CharacterController& controller = getController();
		float3 velocity = controller.getVelocity();
		float3 forward = object.getForward();
		float3 right = object.getRight();
		float3 horizontalMovement = Controls::getHorizontalMovementInput();
		m_grapple.retractHook(); // force to retract hook
		float3 jumpDirection = forward * horizontalMovement.z + right * horizontalMovement.x + float3(0, 1, 0) * 1.f;
		jumpDirection.Normalize();
		float currForceInJumpDir = velocity.Dot(jumpDirection);
		// dash if current force isnt greater than dash force
		if (currForceInJumpDir < m_dashForce)
		{
			controller.addForce(-jumpDirection * currForceInJumpDir); // remove current force in direction
			controller.addForce(jumpDirection * m_dashForce); // add force in direction (dash)
		}
	}
	// Grapple Activation
	if (Controls::getInstance()->controlDown(Controls::ControlFunction::MOVEMENT) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE)
	{
		m_grapple.activate();
		/* OLD CODE TO HANDLE PLAYER ANIMATION */
		//if (m_pickaxeTimer > 0.1 && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Grapple && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Dig)
		//{
		//	changeAnimation(NetShared::AnimationEvent::AnimationType::Grapple, 1.0f);
		//}
	}
}

void GrappleTool::reset()
{
	m_grapple.reset();
}

bool GrappleTool::isMovementActive() const
{
	return m_grapple.getHookState() == GrapplingHook::Hook_Grabbed;
}

GrappleTool::GrappleTool(CharacterController& controller, PlayerState& playerState)
	: MovementTool(MovementToolType::Grapple, controller, playerState),
	m_grapple(&controller)
{
	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MovementTool;
	event.toolName = Localization::getWString(L"ui.tools.grapple");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"grapple.svg",
			Localization::getWString(L"ui.tools.controls.grapple.hook"),
			(int)Controls::ControlFunction::MOVEMENT,
			Localization::getWString(L"ui.tools.controls.grapple.dash_desc")
	});
	event.dispatch();
}
