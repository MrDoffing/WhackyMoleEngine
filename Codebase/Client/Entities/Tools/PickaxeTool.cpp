#include "pch.h"
#include "PickaxeTool.h"
#include "Scene.h"
#include "Controls.h"
#include "FlyingPickaxe.h"

void PickaxeTool::_draw(const float4x4& matrix)
{
	bool isThrowing = (m_throwedPickaxe != INSTANCE_ID_NULL);
	if (!isThrowing) {
		m_animation.draw(matrix);
	}
}

void PickaxeTool::_update(double dt)
{
	// update animation
	float preAnimationTime = m_animation.getAnimationTime();
	m_animation.update(dt);

	// update state
	switch (m_state)
	{
	case State::Idle: {
		if (m_digActionPressed) {
			setState(State::Digging);
		}
		else if (!m_animation.isOngoing()) {
			setAnimation(getAnimationIdFromState(m_state));
		}
		break;
	}
	case State::Digging: {
		if (!m_animation.isOngoing()) {
			if (m_digActionPressed) {
				setAnimation(getAnimationIdFromState(m_state));
			}
			else {
				setState(State::Idle);
			}
		}
		break;
	}
	case State::Throwing: {
		// update strike state
		if (preAnimationTime < m_hitThresholdForAnimation && m_animation.getAnimationTime() >= m_hitThresholdForAnimation) {
			// hit world
			//hitWorld();
			std::shared_ptr<FlyingPickaxe> obj = getScene()->createGameObject<FlyingPickaxe>();
			float3 dir = float3::Transform(float3(0, 0, 1), float4x4::CreateFromQuaternion(Graphics::getInstance()->getActiveCamera().getRotation()));
			obj->init(Graphics::getInstance()->getActiveCamera().getPosition(), dir, this, Client::getInstance()->getClientId());
			m_throwedPickaxe = obj->getID();
		}

		bool isThrowing = (m_throwedPickaxe != INSTANCE_ID_NULL);
		if (isThrowing) {
			std::shared_ptr<GameObject> obj = getScene()->getGameObject(m_throwedPickaxe);
			if (obj.get() == nullptr) {
				m_throwedPickaxe = INSTANCE_ID_NULL;
				setAnimation(getAnimationIdFromState(State::Throwing));
				m_animation.setAnimationTime(18.f / 60.f);
				m_animation.setAnimationSpeed(getStats().speed * 0.3f);
			}
		}

		if (m_throwedPickaxe == INSTANCE_ID_NULL && !m_animation.isOngoing()) {
			setState(State::Idle);
		}
		break;
	}
	}

	// update strike state
	if (m_state == State::Digging && preAnimationTime < m_hitThresholdForAnimation && m_animation.getAnimationTime() >= m_hitThresholdForAnimation) {
		// hit world
		hitWorld();
	}
}

PickaxeTool::AnimationId PickaxeTool::getAnimationIdFromState(State state) const
{
	switch (state)
	{
	case State::Idle:
		return AnimationId::Idle;
		break;
	case State::Digging:
		return (AnimationId)RandomInt((int)AnimationId::Dig1, (int)AnimationId::LENGTH - 1);
		break;
	case State::Throwing:
		return (AnimationId)RandomInt((int)AnimationId::Dig1, (int)AnimationId::LENGTH - 1);
		break;
	}
	return AnimationId::Idle;
}

void PickaxeTool::setAnimation(AnimationId id)
{
	m_animId = id;
	m_animation.setAnimation((int)id, getStats().speed);
}

void PickaxeTool::setState(State state)
{
	m_state = state;
	setAnimation(getAnimationIdFromState(state));
}

void PickaxeTool::onUnequipped()
{
	m_digActionPressed = false;
	setState(State::Idle);
}

bool PickaxeTool::isActive() const
{
	return m_state != State::Idle;
}

void PickaxeTool::updateInteraction(double dt)
{
	if (m_state == State::Idle || m_state == State::Digging) {
		m_digActionPressed = (Controls::controlDown(Controls::PRIMARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
		if (Controls::controlDown(Controls::SECONDARY)) {
			setState(State::Throwing);
		}
	}
}

void PickaxeTool::reset()
{
}

void PickaxeTool::onInitilization()
{
	MeleeTool::onInitilization();

	m_animation.load("PickaxeAnimated.fbx");
	m_animation.setAnimation(0);
	m_animation.setRenderingSpace(
		DrawableAnimation::RenderingSpace::WorldSpace |
		DrawableAnimation::RenderingSpace::ViewSpace);
}

PickaxeTool::PickaxeTool()
	: MeleeTool(MeleeToolType::Pickaxe)
{
	MeleeToolSettings toolSettings;
	toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	toolSettings.sweepRange = 0.6f; // sweep distance
	toolSettings.damage = 30.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.speed = 1.f; // animation speed
	toolSettings.digRadius = 0.4f; // terrain destruction radius
	toolSettings.knockbackStrength = 2.f;
	MeleeTool::setStats(toolSettings);
}

