#include "pch.h"
#include "BenchmarkState.h"
#include "Controls.h"
#include "Profiler.h"
#include "States.h"
#include "Localization.h"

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
		m_benchmarkFinished = true;
		m_showDetails = false;

		const BenchmarkFinishedEvent* v = static_cast<const BenchmarkFinishedEvent*>(e);
		m_gameLoopTimes = v->gameLoop;
		m_updateTimes = v->update;
		m_drawTimes = v->draw;

		calculateResults();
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
	m_blackImage->setUIPosition(UIPosition(0.0f, x, 0.0f, y));
	m_waitingImage->setUIPosition(UIPosition(xLeft, xLeft + x, 0.0f, y));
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
	//m_tipsText->setAbsolutePosition(clientSize.x / 2.f, clientSize.y / 2.f + 60);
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

	//m_svg_pickaxe->setAbsolutePosition(pickaxePosition.x, pickaxePosition.y);
	m_svg_pickaxe->setTranslation(pickaxePosition.x - 0, pickaxePosition.y - 80);
	float pickRot = -(1 - (float)pow(1 - abs(cos(pickAnim)), 6)) * 30 - 30;
	m_svg_pickaxe->setRotation(pickRot);
	m_svg_pickaxe->render();

	float mineralAnim = anim;
	mineralAnim = Map(mineralAnim, 0.5f, 0.7f, 0, 1);
	mineralAnim = Clamp<float>(mineralAnim, 0, 1);

	//m_svg_mineral->setAbsolutePosition(mineralPosition.x, mineralPosition.y);
	m_svg_mineral->setTranslation(mineralPosition.x - 40, mineralPosition.y - 40);
	float mineralRot = sin(mineralAnim * DirectX::XM_PI * 2 * 1) * 10;
	m_svg_mineral->setRotation(mineralRot);
	float mineralScale = Map(-sin(mineralAnim * DirectX::XM_PI * 4), -1, 1, 0.9f, 1.1f);
	m_svg_mineral->setScale(mineralScale);
	m_svg_mineral->render();

	// loading state text
	//m_waitingText->setAbsolutePosition(center.x, center.y + 30);
	m_waitingText->render();

	// mouse
	m_mouse.render();
}

void BenchmarkState::calculateResults()
{
	m_times.clear();
	m_averageFps = 0.0f;
	m_lowFps = 0.0f;
	m_averageUpdate = 0.0f;
	m_lowUpdate = 0.0f;
	m_averageDraw = 0.0f;
	m_lowDraw = 0.0f;

	//Calculate total benchmark time and get x values for graph
	float time = 0.0f;
	for (int i = 0; i < m_gameLoopTimes.size(); i++)
	{
		m_times.push_back(time);
		time += m_gameLoopTimes[i] / 1000.0f;
	}
	
	//Sort vectors to calculate percentiles
	std::vector<float> sortedGameLoop = m_gameLoopTimes;
	std::vector<float> sortedUpdate = m_updateTimes;
	std::vector<float> sortedDraw = m_drawTimes;
	sort(sortedGameLoop.begin(), sortedGameLoop.end());
	sort(sortedUpdate.begin(), sortedUpdate.end());
	sort(sortedDraw.begin(), sortedDraw.end());

	//Variables used to calucate 1% lows
	int counter = 0;
	int percentile = int(sortedGameLoop.size() * 0.99);

	//Loop through vector to get averages
	for (int i = 0; i < sortedGameLoop.size(); i++)
	{
		m_averageFps += sortedGameLoop.at(i);
		if (i >= percentile)
		{
			m_lowFps += sortedGameLoop.at(i);
			counter++;
		}
	}
	//Convert to FPS and update text
	m_averageFps = round(sortedGameLoop.size() / m_averageFps * 1000.0f);
	m_lowFps = round(counter / m_lowFps * 1000.0f);
	m_gameLoopText->setText(L"FPS\t\t" + std::to_wstring((int)m_averageFps) + L"\t\t" + std::to_wstring((int)m_lowFps));

	//Loop through vector to get averages
	counter = 0;
	for (int i = 0; i < sortedUpdate.size(); i++)
	{
		m_averageUpdate += sortedUpdate.at(i);
		if (i >= percentile)
		{
			m_lowUpdate += sortedUpdate.at(i);
			counter++;
		}
	}
	//Convert to FPS and update text
	m_averageUpdate = round(sortedUpdate.size() / m_averageUpdate * 1000.0f);
	m_lowUpdate = round(counter / m_lowUpdate * 1000.0f);
	m_updateText->setText(L"CPU Update\t" + std::to_wstring((int)m_averageUpdate) + L"\t\t" + std::to_wstring((int)m_lowUpdate));

	//Loop through vector to get averages
	counter = 0;
	for (int i = 0; i < sortedDraw.size(); i++)
	{
		m_averageDraw += sortedDraw.at(i);
		if (i >= percentile)
		{
			m_lowDraw += sortedDraw.at(i);
			counter++;
		}
	}
	//Convert to FPS and update text
	m_averageDraw = round(sortedDraw.size() / m_averageDraw * 1000.0f);
	m_lowDraw = round(counter / m_lowDraw * 1000.0f);
	m_drawText->setText(L"CPU Draw\t" + std::to_wstring((int)m_averageDraw) + L"\t\t" + std::to_wstring((int)m_lowDraw));

	m_resultsText->setText(std::to_wstring((int)m_averageFps) + L" " + L"FPS");
}

BenchmarkState::BenchmarkState() : StateItem("BenchmarkState")
{
	m_sceneManager.load();
	EventListener::attach<FPSEvent>();
	EventListener::attach<BenchmarkFinishedEvent>();

	std::shared_ptr<TextFormat> textLoading = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
	std::shared_ptr<TextFormat> textTips = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> textFPS = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> settingsLeftTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> settingsRightTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> resultsTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 72.0f);
	textLoading->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textTips->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	textFPS->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	settingsLeftTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	settingsRightTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_fpsText = std::make_unique<Text>(UIPosition(float2(0.0f, 0.0f), float2(150.0f, 80.0f), HorAlign::Left, VerAlign::Top), textFPS, L"FPS");

	m_resultsText = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.3f), float2(600.0f, 80.0f), HorAlign::Center, VerAlign::Center), resultsTextFormat, L"");
	m_tableHeadText = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.35f), float2(600.0f, 80.0f), HorAlign::Center, VerAlign::Center), settingsLeftTextFormat, Localization::getWString(L"ui.benchmark.table_header"));
	m_gameLoopText = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.4f), float2(600.0f, 80.0f), HorAlign::Center, VerAlign::Center), settingsLeftTextFormat, L"");
	m_updateText = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.45f), float2(600.0f, 80.0f), HorAlign::Center, VerAlign::Center), settingsLeftTextFormat, L"");
	m_drawText = std::make_unique<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.5f), float2(600.0f, 80.0f), HorAlign::Center, VerAlign::Center), settingsLeftTextFormat, L"");
	
	m_settingsTextLeft = std::make_unique<Text>(UIPosition(float2(0.0f + 50.0f, screenSize.y * 0.7f), float2(300.0f, 80.0f), HorAlign::Left, VerAlign::Bottom), settingsLeftTextFormat, L"");
	m_settingsTextLeft->setText(Localization::getWString(L"ui.common.settings"));
	
	m_settingsTextRight = std::make_unique<Text>(UIPosition(float2(0.0f + 50.0f, screenSize.y * 0.9f), float2(200.0f, 80.0f), HorAlign::Left, VerAlign::Bottom), settingsRightTextFormat, L"");
	m_settingsTextRight->setText(std::to_wstring(Graphics::getInstance()->getScreenSize().x) + L"x" + std::to_wstring(Graphics::getInstance()->getScreenSize().y)
		+ L"\n" + (Graphics::getInstance()->getVsyncEnabled() ? Localization::getWString(L"ui.common.enabled") : Localization::getWString(L"ui.common.disabled"))
		+ L"\n" + (Graphics::getInstance()->getFxaaEnabled() ? Localization::getWString(L"ui.common.enabled") : Localization::getWString(L"ui.common.disabled"))
		+ L"\n" + (Graphics::getInstance()->getBloomEnabled() ? Localization::getWString(L"ui.common.enabled") : Localization::getWString(L"ui.common.disabled"))
		+ L"\n" + (Graphics::getInstance()->getVolymetricLight() ? Localization::getWString(L"ui.common.enabled") : Localization::getWString(L"ui.common.disabled"))
		+ L"\n" + Graphics::getInstance()->getSSAOquality()
		+ L"\n" + std::to_wstring(int(Graphics::getInstance()->getActiveCamera().projectionProperties().m_fieldOfView * 180.0f / 3.14159f)));

	m_leaveButton = std::make_unique<Button>(UIPosition(float2(0.0f + 50.0f, screenSize.y - 50.0f), float2(150.0f, 45.0f), HorAlign::Left, VerAlign::Bottom), buttonTextFormat, Localization::getWString(L"ui.common.back"), 10.0f);
	m_rerunButton = std::make_unique<Button>(UIPosition(float2(screenSize.x - 50.0f, screenSize.y - 50.0f), float2(180.0f, 45.0f), HorAlign::Right, VerAlign::Bottom), buttonTextFormat, Localization::getWString(L"ui.benchmark.run_again"), 10.0f);
	m_showDetailsButton = std::make_unique<Button>(UIPosition(float2(screenSize.x - 230.0f, screenSize.y - 50.0f), float2(200.0f, 45.0f), HorAlign::Right, VerAlign::Bottom), buttonTextFormat, Localization::getWString(L"ui.benchmark.show_graph"), 10.0f);

	// Loading screen
	m_waitingText = std::make_unique<Text>(UIPosition(0, 0, 1000, 50), textLoading, Localization::getWString(L"ui.common.loading"));
	m_tipsText = std::make_unique<Text>(UIPosition(0, 0, 1000, 50), textTips, L"");
	m_blackImage = std::make_unique<Image>(UIPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");
	m_waitingImage = std::make_unique<Image>(UIPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");
	m_svg_pickaxe = std::make_unique<SVGLoader>(UIPosition(0.f, 0.f, 80.0f, 80.0f), L"pickaxe.svg");
	m_svg_mineral = std::make_unique<SVGLoader>(UIPosition(float2(screenSize.x * 0.5f, 0.0f + 50.0f), float2(80.0f, 80.0f), HorAlign::Center, VerAlign::Top), L"minerals.svg");
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_insectivores"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_digging"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_pets"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_miners"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_underground"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.power_ups"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.deposit_stations"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_competitive"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.global_warming"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_stress"));
	m_tipsLibrary.push_back(Localization::getWString(L"ui.game.tips.moles_mystery"));
	m_tipsText->setText(m_tipsLibrary[rand() % m_tipsLibrary.size()]);
}

void BenchmarkState::init()
{
}

void BenchmarkState::destruct()
{
}

void BenchmarkState::update(double dt)
{
	if (m_sceneManager.isLoaded())
	{
		if (m_benchmarkFinished)
		{
			IO::get()->setMouseModeAbsolute();

			if (m_leaveButton->checkMouseClick())
			{
				pop_one(false);
			}

			if (m_rerunButton->checkMouseClick())
			{
				m_sceneManager->startBenchmark();
				m_benchmarkFinished = false;
			}

#if DEV_MODE
			if (m_showDetailsButton->checkMouseClick())
			{
				m_showDetails = !m_showDetails;
			}
#endif

			if (m_showDetails)
			{
				ImGui::Begin("Details", &m_showDetails);

				ImGui::BulletText("NR of frames: %d", m_gameLoopTimes.size());

				ImPlot::SetNextPlotLimitsX(0, m_times.at(m_times.size() - 1), ImGuiCond_Always);
				ImPlot::SetNextPlotLimitsY(0, 2000 / m_averageFps);

				if (ImPlot::BeginPlot("Frame time plot", "Time (s)", "Execution time (ms)", ImVec2(600, 600)))
				{
					ImPlot::SetNextMarkerStyle(ImPlotMarker_Circle, 0.2f);
					ImPlot::PlotScatter("GameLoop", &m_times[0], &m_gameLoopTimes[0], (int)m_gameLoopTimes.size());
					ImPlot::SetNextMarkerStyle(ImPlotMarker_Circle, 0.2f);
					ImPlot::PlotScatter("CPU update", &m_times[0], &m_updateTimes[0], (int)m_gameLoopTimes.size());
					ImPlot::SetNextMarkerStyle(ImPlotMarker_Circle, 0.2f);
					ImPlot::PlotScatter("CPU draw", &m_times[0], &m_drawTimes[0], (int)m_gameLoopTimes.size());
					ImPlot::EndPlot();
				}

				ImGui::End();
			}
		}
		else
		{
			IO::get()->setMouseModeRelative();		

			if (Controls::controlPressed(Controls::PAUSE))
				pop_one(false);
		}

		// check if done loading scene this frame
		if (!m_loaded)
		{
			m_loaded = true;
			m_sceneManager->startBenchmark();
		}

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
			bool activated = Controls::controlPressed(Controls::ControlFunction::PRIMARY) ||
				Controls::controlPressed(Controls::ControlFunction::MOVEMENT) ||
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
			m_resultsText->render();
			m_gameLoopText->render();
			m_tableHeadText->render();
			m_updateText->render();
			m_drawText->render();
			m_settingsTextLeft->render();
			m_settingsTextRight->render();
			m_leaveButton->render();
			m_rerunButton->render();
#if DEV_MODE
			m_showDetailsButton->render();
#endif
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
