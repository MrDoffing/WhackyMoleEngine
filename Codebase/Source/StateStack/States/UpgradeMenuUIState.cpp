#include "pch.h"
#include "UpgradeMenuUIState.h"
#include "AudioController.h"
#include "Localization.h"
#include "UIEvents.h"
#include "steam_api.h"
#include "UIWidgetFormats.h"

void UpgradeMenuUIState::setupUpgradeSlots()
{
	m_groupSlots->clearChildren();
	int slotStepper = 0;
	for (size_t i = 0; i < m_upgradeSlotUIs.size(); i++)
	{
		UpgradeSlot& data = m_upgradeSlots[i];
		UpgradeSlotUI& ui = m_upgradeSlotUIs[i];
		ui = UpgradeSlotUI(); // reset ui

		const bool isPurchased = (data.type == UpgradeSlot::Type::Buy && data.purchased);
		if (isPurchased)
			continue; // buy slot is consumed
		const bool validLock = (data.lockedBy >= (UpgradeSlotId)0 && data.lockedBy < UpgradeSlotId::LENGTH);
		const bool isLockedBySlot = (validLock && !m_upgradeSlots[(size_t)data.lockedBy].purchased);
		if (isLockedBySlot)
			continue; // slot not available yet
		const bool isFullyUpgraded = (data.type == UpgradeSlot::Type::Upgrade && data.upgradeCounter >= data.iterUpgrade.size());

		ui.container = std::make_shared<UIGroup>();
		ui.container->setTranslation(0.f, slotStepper * 60.f);
		m_groupSlots->addChild(ui.container);
		slotStepper++;
		{ // header
			std::shared_ptr<Text> node = std::make_shared<Text>(
				UIPosition(float2(-15.f, 0.f), float2(), HorAlign::Right, VerAlign::Center),
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				data.headerText);
			node->scaleRectToFitText();
			ui.container->addChild(node);
		}
		{ // divider
			std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(float2(), float2(5.f, 40.f), HorAlign::Center, VerAlign::Center));
			node->setSolidFillColor(UIPalette::White);
			ui.container->addChild(node);
		}
		if (data.type == UpgradeSlot::Type::Upgrade) {
			{ // upgrade tiers
				std::shared_ptr<UIGroup> tierGroup = std::make_shared<UIGroup>();
				ui.container->addChild(tierGroup);
				for (size_t i = 0; i < data.iterUpgrade.size(); i++)
				{
					const bool tierTicked = (i < data.upgradeCounter);
					std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(float2(), float2(15.f), HorAlign::Center, VerAlign::Center));
					node->setTranslation(i * 40.f, 0.f);
					node->setRotation(45.f);
					node->setSolidFillColor(tierTicked ? UIPalette::CarrotOrange : UIPalette::V2::VeryDarkPurple);
					node->setSolidOutline(UIPalette::White, 5.f);
					tierGroup->addChild(node);
				}
				tierGroup->setUIPosition(tierGroup->calcBoundingRectOfChildren());
				tierGroup->setTranslation(-tierGroup->getUIPosition().getRect().edge(HorAlign::Left, VerAlign::Center) + float2(15.f, 0.f));
			}
		}
		{ // button
			float2 pos = static_cast<UIComponent*>(ui.container->getChildren().back().get())->getBoundingRect().edge(HorAlign::Right, VerAlign::Center);
			pos += float2(15.f, 0.f);
			std::shared_ptr<UIButton> node = std::make_shared<UIButton>(UIPosition(pos, float2(), HorAlign::Left, VerAlign::Center));
			node->setFormat(UIWidgetFormat::ButtonFormat::OrangeDefault);
			node->setText(
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				data.buttonText);
			node->scaleRectToFitText();
			node->init();
			node->setVisibility(!isFullyUpgraded && !isPurchased);
			ui.container->addChild(node);
			ui.button = node;
		}
	}
}

void UpgradeMenuUIState::onEvent(const Event* e)
{
	EventID id = e->getID();
}

UpgradeMenuUIState::UpgradeMenuUIState() : StateItem("UpgradeMenuUIState")
{
	const float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_UIRoot = std::make_shared<UIGroup>();
	m_UIRoot->setIsRootParent();

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setSettingsButtonVisibility(false);
	m_groupMatchmakingWidget->setIsRootParent();

	//Create text formats
	m_buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 45.0f);
	m_mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 60.0f);
	m_titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 18.0f);
	m_sliderBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 14.0f);
	m_dropDownBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 16.0f);
	m_mapButtonFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 24.0f);

	m_titleTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_dropDownBodyFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_title = std::make_shared<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.15f), float2(1000.0f, 150.0f), HorAlign::Center, VerAlign::Top), m_mainTitleTextFormat, Localization::getWString(L"ui.adventure.upgrade_menu.title"));

	m_groupSlots = std::make_shared<UIGroup>();
	m_groupSlots->setTranslation(float2(screenSize.x / 2, screenSize.y * 0.15f + m_title->getUIPosition().getHeight() + 20.f));
	m_UIRoot->addChild(m_groupSlots);
}

void UpgradeMenuUIState::init()
{
	size_t idCounter = 0;
	{ // Pickaxe Tier
		UpgradeSlot& slot = m_upgradeSlots[(size_t)UpgradeSlotId::PickaxeTier];
		slot.type = UpgradeSlot::Type::Upgrade;
		slot.headerText = L"Pickaxe Tier";
		slot.buttonText = L"Upgrade";
		slot.cost = 0;
		slot.iterUpgrade = { UpgradeEvent::PickaxeTier1, UpgradeEvent::PickaxeTier2, UpgradeEvent::PickaxeTier3 };
	}
	{ // Pickaxe radius
		UpgradeSlot& slot = m_upgradeSlots[(size_t)UpgradeSlotId::PickaxeRadius];
		slot.type = UpgradeSlot::Type::Upgrade;
		slot.headerText = L"Pickaxe Radius";
		slot.buttonText = L"Upgrade";
		slot.cost = 0;
		slot.iterUpgrade = { UpgradeEvent::PickaxeRadius1, UpgradeEvent::PickaxeRadius2, UpgradeEvent::PickaxeRadius3 };
	}
	{ // Buy Bomb
		UpgradeSlot& slot = m_upgradeSlots[(size_t)UpgradeSlotId::BuyBomb];
		slot.type = UpgradeSlot::Type::Buy;
		slot.headerText = L"Bomb";
		slot.buttonText = L"Buy";
		slot.cost = 0;
		slot.buyUpgrade = UpgradeEvent::BuyBomb;
	}
	{ // Bomb strength
		UpgradeSlot& slot = m_upgradeSlots[(size_t)UpgradeSlotId::BombStrength];
		slot.lockedBy = UpgradeSlotId::BuyBomb;
		slot.type = UpgradeSlot::Type::Upgrade;
		slot.headerText = L"Bomb Strength";
		slot.buttonText = L"Upgrade";
		slot.cost = 0;
		slot.iterUpgrade = { UpgradeEvent::BombStrength1, UpgradeEvent::BombStrength2, UpgradeEvent::BombStrength3 };
	}
	{ // Bomb cooldown
		UpgradeSlot& slot = m_upgradeSlots[(size_t)UpgradeSlotId::BombCooldown];
		slot.lockedBy = UpgradeSlotId::BuyBomb;
		slot.type = UpgradeSlot::Type::Upgrade;
		slot.headerText = L"Bomb Cooldown";
		slot.buttonText = L"Upgrade";
		slot.cost = 0;
		slot.iterUpgrade = { UpgradeEvent::BombCooldown1, UpgradeEvent::BombCooldown2, UpgradeEvent::BombCooldown3 };
	}
	{ // Buy Grapple
		UpgradeSlot& slot = m_upgradeSlots[(size_t)UpgradeSlotId::BuyGrapple];
		slot.type = UpgradeSlot::Type::Buy;
		slot.headerText = L"Grapple Hook";
		slot.buttonText = L"Buy";
		slot.cost = 0;
		slot.buyUpgrade = UpgradeEvent::BuyGrapple;
	}

	setupUpgradeSlots();

}

void UpgradeMenuUIState::destruct()
{
}

void UpgradeMenuUIState::update(float dt)
{
	m_groupMatchmakingWidget->update(dt);
	CommonMenuFoundation::update(dt);

	m_UIRoot->update(dt);

	if (m_groupMatchmakingWidget->backButtonPressed()) {
		pop_one(false);
	}

	for (size_t i = 0; i < m_upgradeSlotUIs.size(); i++)
	{
		UpgradeSlot& data = m_upgradeSlots[i];
		UpgradeSlotUI& ui = m_upgradeSlotUIs[i];
		if (ui.container == nullptr)
			continue;
		if (ui.button->checkPressed(Controls::CONFIRM)) {
			switch (data.type)
			{
			case UpgradeSlot::Type::Buy: {
				UpgradeEvent ev;
				ev.upgrade = data.buyUpgrade;
				ev.dispatch();
				data.purchased = true;
			} break;
			case UpgradeSlot::Type::Upgrade: {
				if (data.upgradeCounter < data.iterUpgrade.size()) {
					UpgradeEvent ev;
					ev.upgrade = data.iterUpgrade[data.upgradeCounter];
					data.upgradeCounter++;
					ev.dispatch();
				}
			} break;
			}
			setupUpgradeSlots(); // upgrade may be blocked by buy slot
		}
	}
}

void UpgradeMenuUIState::draw()
{
}

void UpgradeMenuUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_title->render();

	m_UIRoot->render();

	m_groupMatchmakingWidget->render();
	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void UpgradeMenuUIState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void UpgradeMenuUIState::pause()
{
}

void UpgradeMenuUIState::restart()
{
}
