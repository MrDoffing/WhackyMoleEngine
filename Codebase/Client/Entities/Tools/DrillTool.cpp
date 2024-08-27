#include "pch.h"
#include "DrillTool.h"
#include "Scene.h"
#include "Controls.h"

void DrillTool::_draw(const float4x4& matrix)
{
	m_animation.draw(matrix);
}

void DrillTool::_update(double dt)
{
	bool canReach = this->hitWorld(true); // check if hit

	float3 localShake = float3::Zero;

	// Update sound positions
	m_drillMining.setPosition(getPosition());
	m_drillRev.setPosition(getPosition());
	m_drillRunning.setPosition(getPosition());
	m_drillStart.setPosition(getPosition());

	if (m_digActionPressed && m_startRevTimer)
	{
		m_revTimer.update();
		if (m_revTimer.getTimePassed() >= m_revStartTime)
		{
			m_drillRev.play();
			m_drillRunning.play();
			m_startRevTimer = false;
			m_revTimer.reset();
		}
	}
	else
	{
		m_startRevTimer = false;
		m_revTimer.reset();
	}

	// update state
	switch (m_state)
	{
	case State::Idle:
		if (m_digActionPressed) {
			setState(State::DrillBegin);
			setAnimation(AnimationId::DigBegin);
			m_drillStart.play();
			m_startRevTimer = true;
		}
		else if (!m_animation.isOngoing()) {
			setAnimation(AnimationId::Idle);
		}
		break;
	case State::DrillBegin:
		if (!m_animation.isOngoing()) { // if animation done
			setState(State::Digging);
		}
		break;
	case State::DrillEnd:
		if (!m_animation.isOngoing()) { // if animation done
			setState(State::Idle);
			setAnimation(AnimationId::Idle);
			m_drillRunning.stop();
		}
		break;
	case State::Digging:
		if (m_digActionPressed) {

			m_hitTimer.update();

			// destruction logic
			m_drillTimer += (float)dt;
			if (m_drillTimer > m_drillDestructionDuration) {
				m_drillTimer -= m_drillDestructionDuration;
				bool hit = hitWorld();

				if (hit && !m_drillMining.isPlaying())
				{
					m_drillMining.play();
				}
				else if (!hit && m_hitTimer.getTimePassed() >= m_minningResetTime)
				{
					m_hitTimer.reset();
					m_drillMining.stop();
				}
			}
			// shake
			const float shakeIntensity = (canReach ? 0.0025f : 0.0005f);
			const float shakeSpeed = 100.f;
			m_shakeTimer += (float)dt;
			localShake.x = cos(m_shakeTimer * shakeSpeed) * shakeIntensity;
			localShake.y = sin(m_shakeTimer * shakeSpeed) * shakeIntensity;
		}
		else {
			m_drillTimer = 0.f; // reset
			m_shakeTimer = 0.f;
			setState(State::DrillEnd);
			setAnimation(AnimationId::DigEnd);

			m_drillMining.stop();
		}
		break;
	}


	// update animation
	float preAnimationTime = m_animation.getAnimationTime();
	m_animation.setAnimationSpeed(getStats().speed);
	m_animation.update(dt);
	float3 worldShake = float3::Transform(localShake, getRotationMatrix());
	m_animation.setPosition(worldShake);


	//// update strike state
	//if (m_state == State::Digging && preAnimationTime < m_hitThresholdForAnimation && m_animation.getAnimationTime() >= m_hitThresholdForAnimation) {
	//	// hit world
	//	bool anyHits = hitWorld();
	//	// handle hit and miss animation switching
	//	if (m_animation.getCurrentAnimationId() == (int)AnimationId::Hit && !anyHits) {
	//		// switch to miss animation
	//		float animTime = m_animation.getAnimationTime();
	//		setAnimation(AnimationId::Miss);
	//		m_animation.setAnimationTime(animTime);
	//	}
	//}
}

void DrillTool::setAnimation(AnimationId id)
{
	m_animId = id;
	m_animation.setAnimation((int)id, 1.f);
}

void DrillTool::setState(State state)
{
	m_state = state;
}

void DrillTool::onUnequipped()
{
	m_digActionPressed = false;
	setState(State::Idle);
	setAnimation(AnimationId::Idle);
	m_drillTimer = 0.f;
	m_shakeTimer = 0.f;
}

bool DrillTool::isActive() const
{
	return m_state != State::Idle;
}

void DrillTool::updateInteraction(double dt)
{
	m_digActionPressed = (Controls::controlDown(Controls::PRIMARY) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
}

void DrillTool::reset()
{
}

void DrillTool::onInitilization()
{
	MeleeTool::onInitilization();

	m_drillMining.setSound("drillMining");
	m_drillRev.setSound("drillRev");
	m_drillRunning.setSound("drillRunning");
	m_drillStart.setSound("drillStart");

	m_animation.load("drill.fbx");
	m_animation.setAnimation(0);
	m_animation.setRenderingSpace(
		DrawableAnimation::RenderingSpace::WorldSpace |
		DrawableAnimation::RenderingSpace::ViewSpace);
	m_animation.setScale(0.02f);
}

DrillTool::DrillTool()
	: MeleeTool(MeleeToolType::Drill)
{
	MeleeToolSettings toolSettings;
	toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	toolSettings.sweepRange = 0.6f; // sweep distance
	toolSettings.damage = 10.f; // damage per hit
	toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	toolSettings.speed = 1.f; // animation speed
	toolSettings.digRadius = 0.4f; // terrain destruction radius
	toolSettings.knockbackStrength = 1.f;
	MeleeTool::setStats(toolSettings);
}
