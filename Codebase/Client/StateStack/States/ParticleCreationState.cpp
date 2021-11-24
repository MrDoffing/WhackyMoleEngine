#include "pch.h"
#include "ParticleCreationState.h"
#include "Graphics.h"

ParticleCreationState::ParticleCreationState() : StateItem("ParticleCreation")
{
}

void ParticleCreationState::init()
{
	m_ps = m_sceneManager.getScene().createGameObject<ParticleSystem>();

	m_sceneManager.createCave();
}

void ParticleCreationState::update(double dt)
{
	if (IO::get()->keyPressed(DirectX::Keyboard::Escape))
	{
		if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
			IO::get()->setMouseModeAbsolute();
		else
			IO::get()->setMouseModeRelative();
	}
	if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		pop_one(false);

	if (ImGui::Begin("PS Desc"))
	{
		if (ImGui::Button("Move To Player"))
		{
			m_ps->setPosition(m_sceneManager.getScene().m_player.getPosition());
			m_ps->setRotation(m_sceneManager.getScene().m_player.getRotation());
		}
		ImGui::Separator();
		m_ps->imgui_properties();
	}
	ImGui::End();

	m_sceneManager.update(dt);
}

void ParticleCreationState::draw()
{
	m_sceneManager.draw();
}

void ParticleCreationState::drawUI()
{
	Graphics::getInstance()->get2DdeviceContext()->BeginDraw();

	m_sceneManager.drawUI();

	Graphics::getInstance()->get2DdeviceContext()->EndDraw();
}

void ParticleCreationState::play()
{
}

void ParticleCreationState::pause()
{
}

void ParticleCreationState::restart()
{
}
