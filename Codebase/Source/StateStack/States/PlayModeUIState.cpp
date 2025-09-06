#include "pch.h"
#include "PlayModeUIState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Network.h"
#include "Localization.h"

void PlayModeUIState::updateHover()
{
	for (size_t i = 0; i < m_selectionCards.size(); i++)
	{
		auto selectionCard = m_selectionCards[i];
		const bool isSelected = (m_selectedButton == i);
		selectionCard->setGamepadSelect(isSelected);
	}
}

PlayModeUIState::PlayModeUIState() : StateItem("PlayModeUIState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, Localization::getInstance().getWString(L"ui.common.back"), 10.0f);
	m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, Localization::getInstance().getWString(L"ui.play_mode.title"));
	m_title->setTranslation(screenSize.x / 2, 200);
	m_title->setIsRootParent();


	m_group = std::make_shared<UIGroup>();
	m_group->setIsRootParent();
	m_group->setTranslation(screenSize / 2);

	struct CardItem {
		std::shared_ptr<SelectionCard>& card;
		std::wstring iconSvg;
		std::wstring title;
		std::wstring description;
	};
	const std::array<CardItem, (size_t)SelectionCardEnum::LENGTH> cards = {
		CardItem{ m_selectionCards[(int)SelectionCardEnum::Quickplay], L"Flag.svg", Localization::getInstance().getWString(L"ui.play_mode.quickplay.title"), Localization::getInstance().getWString(L"ui.play_mode.quickplay.description")},
		CardItem{ m_selectionCards[(int)SelectionCardEnum::LobbyList], L"listIcon.svg", Localization::getInstance().getWString(L"ui.play_mode.lobby_list.title"), Localization::getInstance().getWString(L"ui.play_mode.lobby_list.description")},
		CardItem{ m_selectionCards[(int)SelectionCardEnum::Sandbox], L"depositIcon.svg", Localization::getInstance().getWString(L"ui.play_mode.sandbox.title"), Localization::getInstance().getWString(L"ui.play_mode.sandbox.description") },
		CardItem{ m_selectionCards[(int)SelectionCardEnum::Challenge], L"depositIcon.svg", Localization::getInstance().getWString(L"ui.play_mode.challenge.title"), Localization::getInstance().getWString(L"ui.play_mode.challenge.description") }
	};
	const int nrOfCards = (int)cards.size();
	const float2 cardSize(300, 450);
	const float cardOffsetX = 40.f;
	const float2 fullSize = cardSize * nrOfCards + float2(cardOffsetX, 0) * (nrOfCards - 1);
	const float skewRange = 20.f;
	float skewSum = 0.f;
	std::vector<float> skewOffsets;
	for (size_t i = 0; i < cards.size(); i++) {
		float skew = -skewRange / 2 + (skewRange / (nrOfCards - 1)) * i;
		skewOffsets.push_back(tan(DegreeToRadian(skew)) * cardSize.x);
		skewSum += abs(skewOffsets.back());
	}
	float skewOffset = skewSum / 2;
	for (size_t i = 0; i < cards.size(); i++)
	{
		skewOffset += skewOffsets[i] / 2;
		const CardItem& item = cards[i];
		const float skew = -skewRange / 2 + (skewRange / (nrOfCards - 1)) * i;
		item.card = std::make_shared<SelectionCard>(item.iconSvg, item.title, item.description);
		item.card->setSkew(0, skew);
		item.card->setTranslation(-fullSize.x / 2 + (fullSize.x / (2 * nrOfCards)) + (fullSize.x / nrOfCards) * i, skewOffset);
		m_group->addChild(item.card);
		skewOffset += skewOffsets[i] / 2;
	}

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>(GridPosition());
	m_groupMatchmakingWidget->setTranslation(screenSize.x - 300.f, screenSize.y - 50.f);
	m_groupMatchmakingWidget->setIsRootParent();
}

void PlayModeUIState::init()
{
}

void PlayModeUIState::destruct()
{
}

void PlayModeUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);
	m_groupMatchmakingWidget->update(dt);

	if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby()) {
		StateItem::push<LobbyV2UIState>();
	}

	// Handle selection card locking (regarding online play)
	bool multiplayerCardsLocked = !Network::getInstance()->m_steamConnected;
	m_selectionCards[(int)SelectionCardEnum::LobbyList]->setLocked(multiplayerCardsLocked);
	m_selectionCards[(int)SelectionCardEnum::Quickplay]->setLocked(multiplayerCardsLocked);

	// Back button
	if (Controls::controlDown(Controls::BACK))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || Controls::controlReleased(Controls::BACK))
	{
		m_backButton->setGamepadDown(false);
		pop_multi<StartUIState>(false);
	}

	// Handle selection card selection with gamepad
	if (Controls::usingGamePad())
	{
		if (m_selectedButton == -1) {
			m_selectedButton = 1;
			updateHover();
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_RIGHT)) {
			m_selectedButton = Clamp<int>(m_selectedButton + 1, 0, (int)SelectionCardEnum::LENGTH - 1);
			updateHover();
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_LEFT)) {
			m_selectedButton = Clamp<int>(m_selectedButton - 1, 0, (int)SelectionCardEnum::LENGTH - 1);
			updateHover();
		}
	}

	// Handle selection card update and interaction
	for (size_t i = 0; i < m_selectionCards.size(); i++)
	{
		auto selectionCard = m_selectionCards[i];
		bool cardClickedByGamepad = false;
		if (Controls::usingGamePad() && m_selectedButton == i)
		{
			const GamePadButton triggerButton = GamePadButton::A;
			if (GP::getInstance()->gamePadPressed(triggerButton))
				selectionCard->setGamepadSelect(true);
			if (GP::getInstance()->gamePadReleased(triggerButton))
			{
				selectionCard->setGamepadSelect(false);
				cardClickedByGamepad = true;
			}
		}
		selectionCard->updateInteraction(dt);
		if ((selectionCard->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) || cardClickedByGamepad) {
			switch ((SelectionCardEnum)i)
			{
			case SelectionCardEnum::Quickplay:
				StateItem::push<QuickplayUIState>();
				break;
			case SelectionCardEnum::LobbyList:
				StateItem::push<LobbyListUIState>();
				break;
			case SelectionCardEnum::Sandbox:
				// Setup sandbox lobby
				Network::getInstance()->getLobbyManager().createLobby_Sandbox();
				break;
			case SelectionCardEnum::Challenge:
				StateItem::push<ChallengeModeUIState>();
				break;
			}
		}
	}
}

void PlayModeUIState::draw()
{
}

void PlayModeUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_title->render();
	m_backButton->render();

	m_group->render();

	m_groupMatchmakingWidget->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void PlayModeUIState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void PlayModeUIState::pause()
{
}

void PlayModeUIState::restart()
{
}

