#include "pch.h"
#include "BenchmarkState.h"
#include "Controls.h"
#include "Profiler.h"
#include "States.h"

void BenchmarkState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (FPSEvent::getEventID() == id)
	{
		const FPSEvent* v = static_cast<const FPSEvent*>(e);
		m_fps = (float)v->fps;
	}
	else if (BenchmarkFinishedEvent::getEventID() == id)
	{
		m_showResults = true;
		m_resultsText->setText(L"Average FPS: " + std::to_wstring(Profiler::getInstance()->getBenchmarkResults()));
	}
}

void BenchmarkState::drawLoadingScreen()
{
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	// background image
	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	x = y * 16.0f / 9.0f;
	float xLeft = (float(Graphics::getInstance()->getClientSize().x) - x) * 0.5f;
	m_blackImage->setAbsolutePosition(0.0f, x, 0.0f, y);
	m_waitingImage->setAbsolutePosition(xLeft, xLeft + x, 0.0f, y);
	m_blackImage->render();
	m_waitingImage->render();

	// tips text
	float tipsOpacity = 0;
	float tipsOffset = 0;
	float tipsAnim = 0;
	switch (m_tipsState)
	{
	case BenchmarkState::Tips_FadeIn:
		tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0, 0.5f);
		tipsOpacity = 1 - abs((float)pow(tipsAnim * 2 - 1, 3));
		tipsOffset = (float)pow(tipsAnim * 2 - 1, 3);
		break;
	case BenchmarkState::Tips_Visible:
		tipsOpacity = 1.f;
		tipsOffset = 0.f;
		break;
	case BenchmarkState::Tips_FadeOut:
		tipsAnim = Map(m_tipsTimer, 0, m_tipsFadeTime, 0.5f, 1.f);
		tipsOpacity = 1 - abs((float)pow(tipsAnim * 2 - 1, 3));
		tipsOffset = (float)pow(tipsAnim * 2 - 1, 3);
		break;
	case BenchmarkState::Tips_Hidden:
		tipsOpacity = 0.f;
		tipsOffset = 0.f;
		break;
	default:
		break;
	}
	m_tipsText->setAbsolutePosition(clientSize.x / 2.f, clientSize.y / 2.f + 60);
	m_tipsText->setTranslation(tipsOffset * m_tipsFadeOffset, 0);
	m_tipsText->setOpacity(tipsOpacity);
	m_tipsText->render();

	// icon animation
	float animLoop = 0.5f;
	float anim = Map(fmod(m_loadingScreenAnimationTimer, animLoop), 0, animLoop, 0, 1);

	float2 center = float2(clientSize.x - 150, clientSize.y - 60);
	float2 pickaxePosition = center + float2(-35, 0);
	float2 mineralPosition = center + float2(30, -45);

	float pickSpeed = 1.f;
	float pickAnim = anim * DirectX::XM_PI * 1.f * pickSpeed;

	m_svg_pickaxe->setAbsolutePosition(pickaxePosition.x, pickaxePosition.y);
	m_svg_pickaxe->setTranslation(D2D1::Matrix3x2F::Translation(pickaxePosition.x - 0, pickaxePosition.y - 80));
	float pickRot = -(1 - (float)pow(1 - abs(cos(pickAnim)), 6)) * 30 - 30;
	m_svg_pickaxe->setRotation(pickRot);
	m_svg_pickaxe->render();

	float mineralAnim = anim;
	mineralAnim = Map(mineralAnim, 0.5f, 0.7f, 0, 1);
	mineralAnim = Clamp<float>(mineralAnim, 0, 1);

	m_svg_mineral->setAbsolutePosition(mineralPosition.x, mineralPosition.y);
	m_svg_mineral->setTranslation(D2D1::Matrix3x2F::Translation(mineralPosition.x - 40, mineralPosition.y - 40));
	float mineralRot = sin(mineralAnim * DirectX::XM_PI * 2 * 1) * 10;
	m_svg_mineral->setRotation(mineralRot);
	float mineralScale = Map(-sin(mineralAnim * DirectX::XM_PI * 4), -1, 1, 0.9f, 1.1f);
	m_svg_mineral->setScale(mineralScale);
	m_svg_mineral->render();

	// loading state text
	m_waitingText->setAbsolutePosition(center.x, center.y + 30);
	m_waitingText->render();

	// mouse
	m_mouse.render();
}

BenchmarkState::BenchmarkState() : StateItem("BenchmarkState")
{
	m_sceneManager.load();
	EventListener::attach<FPSEvent>();
	EventListener::attach<BenchmarkFinishedEvent>();

	std::shared_ptr<TextFormat> textLoading = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	std::shared_ptr<TextFormat> textTips = std::make_shared<TextFormat>(L"Blogger Sans", 30.0f);
	std::shared_ptr<TextFormat> textFPS = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	textLoading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textTips->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textFPS->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_fpsText = std::make_unique<Text>(GridPosition(GRID_X::XMIN, GRID_Y::YMIN, 150.0f, 80.0f, GRID_POSITION_TYPE::TOP_LEFT), textFPS, L"FPS");
	m_resultsText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y10, 1000.0f, 80.0f, GRID_POSITION_TYPE::CENTER), textTips, L"");

	// Waiting for players
	m_waitingText = std::make_unique<Text>(GridPosition(0, 1000, 0, 50), textLoading, L"Loading...");
	m_tipsText = std::make_unique<Text>(GridPosition(0, 1000, 0, 50), textTips, L"Tips 101");
	m_blackImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");
	m_waitingImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	// pickaxe & mineral animation
	m_svg_pickaxe = std::make_unique<SVGLoader>(GridPosition(0, 80.0f, 0, 80.0f), L"pickaxe.svg");
	m_svg_mineral = std::make_unique<SVGLoader>(GridPosition(GRID_X::X7, GRID_Y::Y1, 80.0f, 80.0f, GRID_POSITION_TYPE::TOP), L"minerals.svg");

	m_tipsLibrary.push_back(L"Moles are insectivores, eating 70-100% of their weight in worms, grubs and insects each day");
	m_tipsLibrary.push_back(L"Moles can dig up to 18 feet in one hour");
	m_tipsLibrary.push_back(L"Unfortunately, though adorable in appearance, moles should not be kept as pets");
	m_tipsLibrary.push_back(L"With a grappling hook and couple of dynamites, moles become deadly miners");
	m_tipsLibrary.push_back(L"Deep underground, moles mostly live on blood, sweat and tears from their enemies");
	m_tipsLibrary.push_back(L"Power-ups that give moles various boosts can be found underground in geodes");
	m_tipsLibrary.push_back(L"Deposit stations are used to store all minerals collected by moles");
	m_tipsLibrary.push_back(L"Because of moles competitive nature, they have a hard time sharing with others");
	m_tipsLibrary.push_back(L"Because of global warming, unstable mineral deposits may explode and generate a high-density bubble of minerals");
	m_tipsLibrary.push_back(L"Moles are stress sensitive animals which is why mining sessions are done in short intervals");
	m_tipsLibrary.push_back(L"Moles' desire for minerals have always been one of the world's greatest mysteries");

	m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]);
}

void BenchmarkState::init()
{
}

void BenchmarkState::update(double dt)
{
	if (m_sceneManager.isLoaded())
	{
		if (m_inPauseMenu)
		{
			if (m_pauseMenu.settingsButtonPressed())
			{
				if (Client::getInstance()->m_gameState == ClientGameState::inGame)
				{
					if (Client::getInstance()->m_gameTimeLimit > 1.0f)
						push<SettingsUIState>();
				}
				else
				{
					push<SettingsUIState>();
				}
			}

			if (m_pauseMenu.controlsButtonPressed())
			{
				if (Client::getInstance()->m_gameState == ClientGameState::inGame)
				{
					if (Client::getInstance()->m_gameTimeLimit > 1.0f)
						push<ControlsUIState>();
				}
				else
				{
					push<ControlsUIState>();
				}
			}
			if (m_pauseMenu.backButtonPressed())
			{
				Client::getInstance()->resetClientInfo();
				pop_one(false);
			}

			if (GP::getInstance()->gamePadPressed(GamePadButton::B))
				m_inPauseMenu = false;
		}

		// check if done loading scene this frame
		if (!m_loaded)
		{
			m_loaded = true;
			m_sceneManager->startBenchmark();
		}

		if (Controls::controlPressed(Controls::PAUSE))
		{
			m_inPauseMenu = !m_inPauseMenu;
			m_showResults = false;
		}

		if (m_inPauseMenu || m_showResults)
			IO::get()->setMouseModeAbsolute();
		else
			IO::get()->setMouseModeRelative();

		if (m_inLoadingScreen)
			m_inLoadingScreen = false;

		m_sceneManager->update(dt);
	}

	// update loading screen
	if (m_inLoadingScreen)
	{
		m_loadingScreenAnimationTimer += (float)dt;

		switch (m_tipsState)
		{
		case BenchmarkState::Tips_FadeIn: {
			m_tipsTimer += (float)dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Visible;
			}
			break;
		}
		case BenchmarkState::Tips_Visible: {
			bool activated = Controls::controlPressed(Controls::ControlFunction::DIG) ||
				Controls::controlPressed(Controls::ControlFunction::GRAPPLE) ||
				Controls::controlPressed(Controls::ControlFunction::INTERACT) ||
				Controls::controlPressed(Controls::ControlFunction::JUMP);
			if (activated) {
				m_tipsTimer = 0;
				m_tipsState = Tips_FadeOut;
			}
			break;
		}
		case BenchmarkState::Tips_FadeOut: {
			m_tipsTimer += (float)dt;
			if (m_tipsTimer > m_tipsFadeTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_Hidden;
			}
			break;
		}
		case BenchmarkState::Tips_Hidden: {
			m_tipsTimer += (float)dt;
			if (m_tipsTimer > m_tipsHiddenTime) {
				m_tipsTimer = 0;
				m_tipsState = Tips_FadeIn;
				m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]); // pick new tip
			}
			break;
		}
		default:
			break;
		}
	}
}

void BenchmarkState::draw()
{
	if (m_sceneManager.isLoaded() && !m_inLoadingScreen)
		m_sceneManager->draw();
}

void BenchmarkState::drawUI()
{
	Graphics2D::BeginDraw();
	if (m_inLoadingScreen)
	{
		drawLoadingScreen();
	}
	else if (m_sceneManager.isLoaded())
	{
		m_sceneManager->drawUI();

		if (IO::get()->getMouseMode() != DirectX::Mouse::Mode::MODE_RELATIVE)
		{
			if (m_showResults)
			{
				m_resultsText->render();
			}
			else
			{
				m_pauseMenu.drawUI();
			}
			m_mouse.render();
		}

		m_fpsText->setText(L"FPS: " + std::to_wstring((int)std::ceil(m_fps)));
		m_fpsText->render();
	}
	Graphics2D::EndDraw();
}

void BenchmarkState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void BenchmarkState::pause()
{
}

void BenchmarkState::restart()
{
}
