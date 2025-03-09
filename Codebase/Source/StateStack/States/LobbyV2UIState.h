#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "LobbyManager.h"
#include "ObjectRoot.h"
#include "TextureRepository.h"
#include "ShapeLib_Mineral.h"

class LobbyV2UIState : public StateItem, public CommonMenuFoundation
{
private:

	std::shared_ptr<Button> m_backButton;

	Resource<Texture> m_backgroundTexture;

	std::shared_ptr<UIGroup> m_UIRoot;

	std::shared_ptr<UIButton> m_UIReadyButton;
	void updateReadyButton(double dt);

	struct ColorPickerShard {
		std::shared_ptr<UIGroup> shardGroup;
		std::shared_ptr<UIGroup> partGroup;
		std::shared_ptr<UIShape> boundingBox;
		std::shared_ptr<UIEllipse> highlight;
		std::shared_ptr<UIShape> partTop;
		std::shared_ptr<UIShape> partLeft;
		std::shared_ptr<UIShape> partRight;
		float highlightOpacity = 0.f;
		float vel = 0;
		float pos = 0;
	};
	std::vector<ColorPickerShard> m_colorPickerShards;
	std::shared_ptr<UIEllipse> m_colorPickerBoundingArea;
	float m_colorPickerAnim = 0.f;
	const float m_colorPickerAnimMax = 0.4f;
	int m_colorPicker_selected = 0;
	void updateColorPicker(double dt);

	ObjectRoot m_sceneRoot;
	bool m_setupCharacter = false;
	float m_camOrbit = 0;
	bool m_camOrbitEnabled = false;
	std::shared_ptr<UIEllipse> m_camOrbitHitbox;
	void updateCharacterOverview(double dt);

	struct PlayerUI {
		std::shared_ptr<UIGroup> group;
		std::shared_ptr<UIRectangle> cellBoundingArea;
		std::shared_ptr<UIRectangle> colorRectangle;
		std::shared_ptr<UIRectangle> checkboxRectangle;
		std::shared_ptr<Image> checkboxIcon;
		std::shared_ptr<Text> nameText;
		std::shared_ptr<UIButton> addBotButton;
		std::shared_ptr<UIButton> kickButton;
		std::shared_ptr<UIGroup> loadoutSetGroup;
		std::shared_ptr<Image> loadoutDamageIcon;
		std::shared_ptr<Image> loadoutMovementIcon;
		std::shared_ptr<Image> loadoutMeleeIcon;
		enum class State {
			Ready,
			Choosing,
			NotReady,
			Bot,
			Empty
		};
		void setState(State state) {
			switch (state)
			{
			case LobbyV2UIState::PlayerUI::State::Ready:
				checkboxRectangle->setSolidFillColor(Color(0x72a934, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
				checkboxIcon->load(L"lobby_player_state_ready.png"); // only loads if new image
				checkboxIcon->setVisibility(true);
				colorRectangle->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::Choosing:
				checkboxRectangle->setSolidFillColor(Color(0xf79615, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
				checkboxIcon->load(L"lobby_player_state_not_ready.png"); // only loads if new image
				checkboxIcon->setVisibility(true);
				colorRectangle->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::NotReady:
				checkboxRectangle->setSolidFillColor(Color(0xe83b3b, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
				checkboxIcon->load(L"lobby_player_state_not_ready.png"); // only loads if new image
				checkboxIcon->setVisibility(true);
				colorRectangle->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::Bot:
				checkboxRectangle->setSolidFillColor(Color(0x2d71b7, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
				checkboxIcon->load(L"lobby_player_state_bot.png"); // only loads if new image
				checkboxIcon->setVisibility(true);
				colorRectangle->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::Empty:
				checkboxRectangle->setSolidFillColor(Color(0x2b212a, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(Color(0x7f708a, 1.f));
				checkboxIcon->setVisibility(false);
				colorRectangle->setVisibility(false);
				nameText->setVisibility(false);
				break;
			}
		}
		void setColor(ShapeLib::Mineral::ColorType colorType) {
			Color col1 = ShapeLib::Mineral::getPartColor(colorType, ShapeLib::Mineral::PartType::Right);
			Color col2 = ShapeLib::Mineral::getPartColor(colorType, ShapeLib::Mineral::PartType::Left);
			Color col3 = ShapeLib::Mineral::getPartColor(colorType, ShapeLib::Mineral::PartType::Top);
			D2D1_RECT_F rect = colorRectangle->getLocalRect();
			colorRectangle->getFillBrush().createLinearGradient(float2(rect.left, rect.top), float2(rect.left, rect.bottom), {
				D2D1::GradientStop(0.0f, D2D1::ColorF(col1.m_color, col1.m_opacity)),
				D2D1::GradientStop(0.5f, D2D1::ColorF(col2.m_color, col2.m_opacity)),
				D2D1::GradientStop(1.0f, D2D1::ColorF(col3.m_color, col3.m_opacity)),
				});
		}
	};
	std::array<PlayerUI, MAX_PLAYERS_LOBBY> m_playerUIs;
	void updateLobbyPlayers(double dt);

	enum class SetupTabs {
		Settings,
		Damage,
		Movement,
		Melee,
		LENGTH
	};
	SetupTabs m_activeSetupTab = SetupTabs::Damage;
	std::array<std::shared_ptr<UIButton>, (int)SetupTabs::LENGTH> m_setupTabButtons;
	std::array<std::shared_ptr<UIGroup>, (int)SetupTabs::LENGTH> m_setupTabContent;
	void setActiveSetupTab(SetupTabs tab);
	void updateSetupTabLogic(double dt);
	void updateSetupTab_settings(double dt);
	void updateSetupTab_damage(double dt);
	void updateSetupTab_movement(double dt);
	void updateSetupTab_melee(double dt);

	// Settings tab
	LobbySettings m_lobbySettings_local;
	LobbySettings m_lobbySettings_previousIncoming;
	void updateLobbySettings(double dt);

	struct MineralDensityValue {
		std::wstring text;
		int value;
	};
	const std::vector<MineralDensityValue> m_lobbySettings_mineralDensityValues = {
		{ L"NONE", 0 }, { L"LOW", 6 }, { L"MEDIUM", 12 }, { L"HIGH", 24 }, { L"TOO HIGH", 48 }
	};
	struct MapSizeValue {
		std::wstring text;
		float value;
	};
	const std::vector<MapSizeValue> m_lobbySettings_mapSizeValues = {
		{ L"TINY", 3.f }, { L"SMALL", 10.f }, { L"MEDIUM", 20.f }, { L"LARGE", 30.f }, { L"MASSIVE", 40.f }
	};
	struct HotspotFrequencyValue {
		std::wstring text;
		int value;
	};
	const std::vector<HotspotFrequencyValue> m_lobbySettings_hotspotFrequencyValues = {
		{ L"NONE", 0 }, { L"LOW", 300 }, { L"MEDIUM", 60 }, { L"HIGH", 30 }, { L"TOO HIGH", 15 }
	};
	struct PowerupFrequencyValue {
		std::wstring text;
		int value;
	};
	const std::vector<PowerupFrequencyValue> m_lobbySettings_powerupFrequencyValues = {
		{ L"NONE", 0 }, { L"LOW", 60 }, { L"MEDIUM", 30 }, { L"HIGH", 15 }, { L"TOO HIGH", 5 }
	};

	std::shared_ptr<ScrollableContentList> m_settingsTab_contentList;
	struct SettingsTabElements {
		std::shared_ptr<UIFlipSelector> gamemode;
		std::shared_ptr<UISlider> gameTime;
		std::shared_ptr<UISlider> pointToWin;
		std::shared_ptr<UISlider> larryCount;
		std::shared_ptr<UIFlipSelector> minerals;
		std::shared_ptr<UIFlipSelector> mapSize;
		std::shared_ptr<UIFlipSelector> hotspots;
		std::shared_ptr<UIFlipSelector> powerups;
	} m_settingsTab;
	void setLocalSettings(const LobbySettings& lobbySettings);

	struct ToolListComponents {
		std::shared_ptr<UIRectangle> boundingArea;
		std::shared_ptr<UIRectangle> highlight;
		Color highlightColor;
		std::shared_ptr<Image> icon;
	};
	// Damage tool components
	struct DamageToolDescription {
		ExplosionToolType type = ExplosionToolType::Dynamite;
		std::string name;
		std::string iconName;
		std::string description;
		int damageStat = 0; // out of 5
		std::string statType;
		std::string statMovement;
		std::string statDetonation;
	};
	struct DamageToolDescComponents {
		std::shared_ptr<Text> title;
		std::shared_ptr<Image> icon;
		std::shared_ptr<Text> description;
		std::array<std::shared_ptr<UIShape>, 5> damagePins;
		std::shared_ptr<Text> statType;
		std::shared_ptr<Text> statMovement;
		std::shared_ptr<Text> statDetonation;
	};
	std::shared_ptr<ScrollableContentList> m_damageToolList;
	std::vector<DamageToolDescription> m_damageToolDescriptions;
	std::vector<ToolListComponents> m_damageTools_listComponents;
	DamageToolDescComponents m_damageTools_descComponents;
	size_t m_damageToolVisible = -1;
	void setVisibleDamageTool(size_t index);

	// Movement tool components
	struct MovementToolDescription {
		MovementToolType type = MovementToolType::Grapple;
		std::string name;
		std::string iconName;
		std::string description;
	};
	struct MovementToolDescComponents {
		std::shared_ptr<Text> title;
		std::shared_ptr<Image> icon;
		std::shared_ptr<Text> description;
	};
	std::shared_ptr<ScrollableContentList> m_movementToolList;
	std::vector<MovementToolDescription> m_movementToolDescriptions;
	std::vector<ToolListComponents> m_movementTools_listComponents;
	MovementToolDescComponents m_movementTools_descComponents;
	size_t m_movementToolVisible = -1;
	void setVisibleMovementTool(size_t index);

	// Melee tool components
	struct MeleeToolDescription {
		MeleeToolType type = MeleeToolType::Pickaxe;
		std::string name;
		std::string iconName;
		std::string description;
		int damageStat = 0; // out of 5
		int speedStat = 0; // out of 5
		std::string specialDescription;
	};
	struct MeleeToolDescComponents {
		std::shared_ptr<Text> title;
		std::shared_ptr<Image> icon;
		std::shared_ptr<Text> description;
		std::array<std::shared_ptr<UIShape>, 5> damagePins;
		std::array<std::shared_ptr<UIShape>, 5> speedPins;
	};
	std::shared_ptr<ScrollableContentList> m_meleeToolList;
	std::vector<MeleeToolDescription> m_meleeToolDescriptions;
	std::vector<ToolListComponents> m_meleeTools_listComponents;
	MeleeToolDescComponents m_meleeTools_descComponents;
	size_t m_meleeToolVisible = -1;
	void setVisibleMeleeTool(size_t index);


	static D2D1_RECT_F insetRect(const D2D1_RECT_F& rect, float padding) {
		if (padding == 0.f)
			return rect;
		return D2D1::RectF(rect.left + padding, rect.top + padding, rect.right - padding, rect.bottom - padding);
	}
	static D2D1_RECT_F moveRect(const D2D1_RECT_F& rect, float2 movement) {
		return D2D1::RectF(rect.left + movement.x, rect.top + movement.y, rect.right + movement.x, rect.bottom + movement.y);
	}

public:
	LobbyV2UIState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

