#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "GroupMatchmakingWidget.h"
#include "Events.h"

class UpgradeMenuUIState : public StateItem, public CommonMenuFoundation, public EventListener
{
private:

	std::shared_ptr<UIGroup> m_UIRoot;


	std::shared_ptr<Text> m_title;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<TextFormat> m_mainTitleTextFormat;
	std::shared_ptr<TextFormat> m_titleTextFormat;
	std::shared_ptr<TextFormat> m_sliderBodyFormat;
	std::shared_ptr<TextFormat> m_dropDownBodyFormat;
	std::shared_ptr<TextFormat> m_mapButtonFormat;
	std::shared_ptr<TextFormat> m_slotHeaderFormat;

	enum class UpgradeSlotId {
		PickaxeTier, PickaxeRadius,
		BuyBomb, BombStrength, BombCooldown,
		BuyGrapple, LENGTH
	};
	struct UpgradeSlot {
		UpgradeSlotId lockedBy = UpgradeSlotId::LENGTH;
		enum class Type {
			Buy, Upgrade
		} type = Type::Buy;
		std::wstring headerText;
		std::wstring buttonText;
		int cost = 0;
		UpgradeEvent::Upgrade buyUpgrade = UpgradeEvent::Upgrade::LENGTH;
		bool purchased = false;
		std::vector<UpgradeEvent::Upgrade> iterUpgrade;
		size_t upgradeCounter = 0;
	};
	std::array<UpgradeSlot, (size_t)UpgradeSlotId::LENGTH> m_upgradeSlots;

	struct UpgradeSlotUI {
		std::shared_ptr<UIGroup> container;
		std::shared_ptr<UIButton> button;
	};
	std::array<UpgradeSlotUI, (size_t)UpgradeSlotId::LENGTH> m_upgradeSlotUIs;
	std::shared_ptr<UIGroup> m_groupSlots;
	void setupUpgradeSlots();

	void onEvent(const Event* e) override;

public:
	UpgradeMenuUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

