#include "pch.h"
#include "Pickaxe.h"

void Pickaxe::_draw(const float4x4& matrix)
{
	m_animation.draw(matrix);
}

Pickaxe::AnimationId Pickaxe::getAnimationIdFromState(State state) const
{
	switch (state)
	{
	case Pickaxe::State::Idle:
		return AnimationId::Idle;
		break;
	case Pickaxe::State::Digging:
		return (AnimationId)RandomInt((int)AnimationId::Dig1, (int)AnimationId::LENGTH - 1);
		break;
	}
	return AnimationId::Idle;
}

void Pickaxe::setAnimation(AnimationId id)
{
	m_animId = id;
	m_animation.setAnimation((int)id, 1.f);
	m_hasAttacked = false; // may attack after changing  animation
}

void Pickaxe::setState(State state)
{
	m_state = state;
	setAnimation(getAnimationIdFromState(state));
}

Pickaxe::State Pickaxe::getState() const
{
	return m_state;
}

const MeleeWeaponSettings& Pickaxe::getStats() const
{
	return (m_hasPowerup ? m_meleeWeaponSettings_fastPickaxe : m_meleeWeaponSettings_default);
}

void Pickaxe::init()
{
	setPowerupState(false);

	m_animation.setAnimation(0);
	m_animation.setRenderingSpace(
		DrawableAnimation::RenderingSpace::WorldSpace |
		DrawableAnimation::RenderingSpace::ViewSpace);

	m_quickPickIdle.setSound("ChainsawIdle");
	m_quickPickIdle.setCulling(false);
	m_quickPickActive.setSound("ChainsawActive");
	m_quickPickActive.setCulling(false);
	m_quickPickActive.setVolume(0.8f);

	float defaultDamage = m_meleeWeaponSettings_default.damage;
	m_meleeWeaponSettings_fastPickaxe.damage = 1.5f * (defaultDamage / 5); // double damage per sec
	m_meleeWeaponSettings_fastPickaxe.speed = 5.f;
}

void Pickaxe::update(double dt)
{
	// update state
	switch (m_state)
	{
	case Pickaxe::State::Idle:
		if (m_isDigging) {
			setState(State::Digging);
		}
		else if (!m_animation.isOngoing()) {
			setAnimation(getAnimationIdFromState(m_state));
		}
		break;
	case Pickaxe::State::Digging:
		if (!m_animation.isOngoing()) {
			if (m_isDigging) {
				setAnimation(getAnimationIdFromState(m_state));
			}
			else {
				setState(State::Idle);
			}
		}
		break;
	}

	// update animation
	m_animation.setAnimationSpeed(getStats().speed);
	m_animation.update(dt);

	// update audio
	if (m_hasPowerup) {
		if (m_state == State::Digging) {
			if (m_quickPickIdle.isPlaying())
				m_quickPickIdle.stop();
			m_quickPickActive.play(true);
		}
		else {
			if (m_quickPickActive.isPlaying())
				m_quickPickActive.stop();
			m_quickPickIdle.play(true);
		}
	}
	else {
		if (m_quickPickIdle.isPlaying())
			m_quickPickIdle.stop();
		if (m_quickPickActive.isPlaying())
			m_quickPickActive.stop();
	}

	// update strike state
	m_isAttacking = false;
	if (!m_hasAttacked && m_state == State::Digging && m_animation.getAnimationTime() > m_hitThresholdForAnimation) {
		m_hasAttacked = true; // need to change animation to reset
		m_isAttacking = true; // true until next update cycle
	}
}

void Pickaxe::setPowerupState(bool state)
{
	m_hasPowerup = state;
	float preSpeed = m_animation.getAnimationSpeed();
	int preId = m_animation.getCurrentAnimationId();
	if (state)
		m_animation.load("PickaxeGoldAnimated.fbx");
	else
		m_animation.load("PickaxeAnimated.fbx");
	if (preId != -1) {
		m_animation.setAnimationSpeed(preSpeed);
		m_animation.setAnimation(preId);
	}
}

bool Pickaxe::hasPowerup() const
{
	return m_hasPowerup;
}

void Pickaxe::setDigging(bool state)
{
	m_isDigging = state;
}

bool Pickaxe::checkAttack() const
{
	return m_isAttacking;
}

Pickaxe::Pickaxe()
{
}
