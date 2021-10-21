#include "pch.h"
#include "pch.h"
#include "PlayState.h"
#include "IOHandler.h"

void PlayState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (DelegatePlayerHealthEvent::getEventID() == id)
	{
		const DelegatePlayerHealthEvent* v = static_cast<const DelegatePlayerHealthEvent*>(e);
		m_Healthbar->setCurrentHealth(v->currentHealth, v->maxHealth);
	}
	else if (DelegatePlayerInventoryEvent::getEventID() == id)
	{
		const DelegatePlayerInventoryEvent* v = static_cast<const DelegatePlayerInventoryEvent*>(e);
		m_mineralsAmount->changeText(std::to_wstring(v->mineralAmount));
	}
	else if (PlayerNearDepositStationEvent::getEventID() == id)
	{
		const PlayerNearDepositStationEvent* v = static_cast<const PlayerNearDepositStationEvent*>(e);
		m_renderNearDeposit = v->nearby;
	}
	else if (PlayerDeadEvent::getEventID() == id)
	{
		const PlayerDeadEvent* v = static_cast<const PlayerDeadEvent*>(e);
		m_playerDead = v->dead;
		m_respawnCooldown = v->timer;
	}
	else if (GrapplingCooldownEvent::getEventID() == id)
	{
		const GrapplingCooldownEvent* v = static_cast<const GrapplingCooldownEvent*>(e);
		m_crosshair.updateFeedback(v->percentage);
	}
	else if (GrapplingReachabilityEvent::getEventID() == id)
	{
		const GrapplingReachabilityEvent* v = static_cast<const GrapplingReachabilityEvent*>(e);
		m_crosshair.showCanReachFeedback(v->reachability);
	}
}

PlayState::PlayState() : StateItem("PlayState")
{
	EventListener::attach<DelegatePlayerHealthEvent>();
	EventListener::attach<DelegatePlayerInventoryEvent>();
	EventListener::attach<PlayerNearDepositStationEvent>();
	EventListener::attach<GrapplingCooldownEvent>();
	EventListener::attach<GrapplingReachabilityEvent>();
	EventListener::attach<PlayerDeadEvent>();

	m_renderNearDeposit = false;
	m_playerDead = false;
}

void PlayState::init()
{
	// UI
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> textBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	std::shared_ptr<TextFormat> textDeadMessage = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	textBodyFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	textDeadMessage->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_testButton = std::make_unique<Button>(GridPosition(150.0f, GRID_X::X20, 50.0f, GRID_Y::Y20), textFormat, L"Back", 10.0f);
	m_Healthbar = std::make_unique<Healthbar>(GridPosition(GRID_X::X1, 300.0f, GRID_Y::Y19, 25.0f), 100.0f, 100.0f);
	m_minerals = std::make_unique<Image>(GridPosition(GRID_X::X1, 50.0f, GRID_Y::Y16, 50.0f), L"Minerals.png");
	m_mineralsAmount = std::make_unique<Text>(GridPosition(GRID_X::X2, 100.0f, 25.0f, GRID_Y::Y17), textBodyFormat, L"0");
	m_nearDeposit = std::make_unique<Text>(GridPosition(GRID_X::X9, 200.0f, 25.0f, GRID_Y::Y17), textBodyFormat, L"[F] store minerals");

	m_ps = m_sceneManager.getScene().createGameObject<ParticleSystem>();

	m_dead = std::make_unique<Text>(GridPosition(GRID_X::X9, 300.0f, 25.0f, GRID_Y::Y14), textDeadMessage, L"You are dead!");
	m_sceneManager.update(0.0);
	Client::getInstance()->sendCommand("/loaded");
}

void PlayState::update(double dt)
{
	if (IO::get()->mousePressed(IO::MouseButton::MIDDLE) || IO::get()->keyPressed(DirectX::Keyboard::C))
	{
		if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
			IO::get()->setMouseModeAbsolute();
		else
			IO::get()->setMouseModeRelative();
	}
	if (IO::keyPressed(DirectX::Keyboard::Keys::Back))
		pop_one(false);

	if (m_testButton->checkMouseClick())
		pop_one(false);

	if ((Client::getInstance()->getBruteForceNetwork() || Client::getInstance()->getMatchStarted()) || !Client::getInstance()->getNetworkActive()) //If we are online only run if we have started a match, if not, then hop-and-play
	{
		m_sceneManager.update(dt);

		if (Client::getInstance()->getGameOver())
		{
			pop_one(false);
			Client::getInstance()->resetReadySet();
		}
	}

	if (ImGui::Begin("PS Desc")) {
		m_ps->imgui_properties();
	}
	ImGui::End();
}

void PlayState::draw()
{
	m_sceneManager.draw();
}

void PlayState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_Healthbar->render();
	m_testButton->render();
	m_minerals->render();
	m_mineralsAmount->render();

	if (m_renderNearDeposit)
	{
		m_nearDeposit->render();
	}

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_RELATIVE)
	{
		m_crosshair.render();
	}
	if (m_playerDead)
	{
		int timer = (int)std::ceil(m_respawnCooldown);
		std::wstring message = L"You are dead! \n Respawning in " + std::to_wstring(timer);
		m_dead->changeText(message);
		m_dead->render();
	}

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void PlayState::play()
{
	//IO::get()->setMouseModeAbsolute();
	IO::get()->setMouseModeRelative();
}

void PlayState::pause()
{

}

void PlayState::restart()
{

}
