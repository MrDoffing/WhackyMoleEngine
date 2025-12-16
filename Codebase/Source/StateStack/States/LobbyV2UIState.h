#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "LobbyManager.h"
#include "ObjectRoot.h"
#include "TextureRepository.h"
#include "ShapeLib_Mineral.h"
#include "ConfirmationPopup.h"
#include "GroupMatchmakingWidget.h"
#include "DrawableMesh.h"
#include "CharacterPreviewer.h"
#include "SoundEntity.h"

class PlayerUI : public UIComponent {
public:
	std::shared_ptr<UIGroup> group;
	std::shared_ptr<UIRectangle> cellBoundingArea;
	std::shared_ptr<UIRectangle> colorRectangle;
	std::shared_ptr<UIRectangle> checkboxRectangle;
	std::shared_ptr<Image> checkboxIcon;
	std::shared_ptr<Text> nameText;
	D2D1_RECT_F nameStartRect;
	std::shared_ptr<UIButton> addBotButton;
	std::shared_ptr<SVGLoader> addBotButtonSymbol;
	std::shared_ptr<UIButton> kickButton;
	std::shared_ptr<UIGroup> loadoutSetGroup;
	std::shared_ptr<Image> loadoutDamageIcon;
	std::shared_ptr<Image> loadoutMovementIcon;
	std::shared_ptr<Image> loadoutMeleeIcon;
	std::shared_ptr<SVGLoader> hostSymbol;
	enum class State {
		Ready,
		Choosing,
		NotReady,
		Bot,
		Empty
	};
	void setState(PlayerUI::State state);
	void setColor(ShapeLib::Mineral::ColorType colorType);
	void setHostIcon(bool isHost);
	PlayerUI(UIPosition position = UIPosition());
};

class LobbyStateUI : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<Text> m_titleTextUI;
	std::wstring m_title;
public:
	void setTitle(std::wstring text);
	void refreshUI() override;
	LobbyStateUI(UIPosition position = UIPosition());
};

class LobbyV2UIState : public StateItem, public CommonMenuFoundation
{
private:
	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	Resource<Texture> m_backgroundTexture;

	std::unique_ptr<ConfirmationPopup> m_exitPopup;

	std::shared_ptr<UIGroup> m_UIRoot;

	std::shared_ptr<UIButton> m_UIReadyButton;
	std::shared_ptr<SVGLoader> m_UIReadyButtonSymbol;
	std::shared_ptr<Text> m_UIReadyTextCountdown;

	bool m_isLocalPlayerReady = false;
	const float m_readyButtonInteractionDelay = 1.5f;
	float m_readyButtonInteractionTimer = m_readyButtonInteractionDelay;
	float m_readyButtonAnimationTimer = 0.0f;
	float m_readyButtonAnimationSpeed = 2.0f;
	float m_readyButtonClickAnimationSpeed = 2.0f;
	void updateReadyButton(float dt);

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
	Sound m_colorSelectSound;
	const float m_colorInteractionDelay = 1.5f;
	float m_colorInteractionTimer = m_colorInteractionDelay;
	float m_colorPickerAnim = 0.f;
	const float m_colorPickerAnimMax = 0.4f;
	int m_colorPicker_selected = 0;
	void updateColorPicker(float dt);

	const float2 m_playerLoadoutIconSize = float2(100.f, 100.f);
	const float m_playerLoadoutIconPadding = 30.0f;
	const float m_playerLoadoutIconScreenOffset = 80.0f;
	const float m_playerLoadoutIconInternalPadding = 10.0f;
	std::shared_ptr<Image> m_playerLoadoutDamageIcon;
	std::shared_ptr<Image> m_playerLoadoutMovementIcon;
	std::shared_ptr<Image> m_playerLoadoutMeleeIcon;
	CharacterPreviewer m_characterPreview;
	void updateCharacterOverview(float dt);

	std::array<std::shared_ptr<PlayerUI>, MAX_PLAYERS_LOBBY> m_playerUIs;
	std::shared_ptr<LobbyStateUI> m_lobbyStateUI;
	std::shared_ptr<UIGroup> m_lobbyStateContentGroup;
	std::shared_ptr<UIButton> m_lobbyState_inviteButton;
	std::vector<LobbyTeamInfo> m_previousTeamsInfo;
	void setupLobbyStateUI();
	void updateLobbyStateUI();
	void updateLobbyPlayers(float dt);

	int getUnlockProgress_damage(ExplosionToolType type);
	int getUnlockProgress_movement(MovementToolType type);
	int getUnlockProgress_melee(MeleeToolType type);
	int getUnlockProgress_hats(HatType type);

	enum class SetupTabs {
		Settings,
		Damage,
		Movement,
		Melee,
		Hats,
		LENGTH
	};
	SetupTabs m_activeSetupTab = SetupTabs::Damage;
	std::array<std::shared_ptr<UIButton>, (int)SetupTabs::LENGTH> m_setupTabButtons;
	std::array<std::shared_ptr<UIGroup>, (int)SetupTabs::LENGTH> m_setupTabContent;
	void setActiveSetupTab(SetupTabs tab);
	void updateSetupTabLogic(float dt);
	void updateSetupTab_settings(float dt);
	void updateSetupTab_damage(float dt);
	void updateSetupTab_movement(float dt);
	void updateSetupTab_melee(float dt);
	void updateSetupTab_hats(float dt);

	// Settings tab
	LobbySettings m_lobbySettings_local;
	LobbySettings m_lobbySettings_previousIncoming;
	void updateLobbySettings(float dt);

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
	std::shared_ptr<UIGroup> m_settingsTab_lockedScreen;
	bool m_settingsTab_firstToolUpdate = true;
	struct SettingsTabElements {
		std::shared_ptr<UIButton> lockSettings;
		std::shared_ptr<UIRectangle> lockSettingsGreyout;
		std::shared_ptr<UIFlipSelector> gamemode;
		std::shared_ptr<UISlider> gameTime;
		std::shared_ptr<UISlider> pointToWin;
		std::shared_ptr<UISlider> numberOfCarts;
		std::shared_ptr<UISlider> pointsPerCart;
		std::shared_ptr<UISlider> cartRespawnTime;
		std::shared_ptr<UISlider> larryCount;
		std::shared_ptr<UIFlipSelector> minerals;
		std::shared_ptr<UIFlipSelector> mapSize;
		std::shared_ptr<UIFlipSelector> hotspots;
		std::shared_ptr<UIFlipSelector> powerups;
		std::shared_ptr<UIButton> resetButton;
		std::shared_ptr<Text> lockSettingsLabel;
	} m_settingsTab;
	void setLocalSettings(const LobbySettings& lobbySettings);

	struct ToolListComponents {
		std::shared_ptr<UIRectangle> boundingArea;
		std::shared_ptr<UIRectangle> highlight;
		Color highlightColor;
		std::shared_ptr<Image> icon;
		std::shared_ptr<SVGLoader> lockIcon;
		std::shared_ptr<UIRectangle> greyout;
		std::shared_ptr<SVGLoader> controlerSelectIcon;
	};
	// Damage tool components
	struct DamageToolDescription {
		ExplosionToolType type = ExplosionToolType::Dynamite;
		std::wstring name;
		std::string iconName;
		std::wstring description;
		int damageStat = 0; // out of 5
		std::wstring statType;
		std::wstring statMovement;
		std::wstring statDetonation;
		std::wstring unlockDescription;
		bool hasAchievementProgressBar = false;
		StatsManager::Achievement unlockAchievement;
		bool isLocked = false;
	};
	struct DamageToolDescComponents {
		std::shared_ptr<UIGroup> lockedGroup;
		std::shared_ptr<UIGroup> unlockedGroup;
		std::shared_ptr<Text> title;
		std::shared_ptr<Image> icon;
		std::shared_ptr<UIGroup> progressGroup;
		std::shared_ptr<UIRectangle> progressBarFill;
		std::shared_ptr<UIRectangle> progressBarFull;
		std::shared_ptr<Text> progressText;
		std::shared_ptr<Text> unlockDescription;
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
		std::wstring name;
		std::string iconName;
		std::wstring description;
		std::wstring unlockDescription;
		bool hasAchievementProgressBar = false;
		StatsManager::Achievement unlockAchievement;
		bool isLocked = false;
	};
	struct MovementToolDescComponents {
		std::shared_ptr<UIGroup> lockedGroup;
		std::shared_ptr<UIGroup> unlockedGroup;
		std::shared_ptr<Text> title;
		std::shared_ptr<Image> icon;
		std::shared_ptr<Text> description;
		std::shared_ptr<UIGroup> progressGroup;
		std::shared_ptr<UIRectangle> progressBarFill;
		std::shared_ptr<UIRectangle> progressBarFull;
		std::shared_ptr<Text> progressText;
		std::shared_ptr<Text> unlockDescription;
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
		std::wstring name;
		std::string iconName;
		std::wstring description;
		int damageStat = 0; // out of 5
		int speedStat = 0; // out of 5
		std::string specialDescription;
		std::wstring unlockDescription;
		bool hasAchievementProgressBar = false;
		StatsManager::Achievement unlockAchievement;
		bool isLocked = false;
	};
	struct MeleeToolDescComponents {
		std::shared_ptr<UIGroup> lockedGroup;
		std::shared_ptr<UIGroup> unlockedGroup;
		std::shared_ptr<Text> title;
		std::shared_ptr<Image> icon;
		std::shared_ptr<Text> description;
		std::array<std::shared_ptr<UIShape>, 5> damagePins;
		std::array<std::shared_ptr<UIShape>, 5> speedPins;
		std::shared_ptr<UIGroup> progressGroup;
		std::shared_ptr<UIRectangle> progressBarFill;
		std::shared_ptr<UIRectangle> progressBarFull;
		std::shared_ptr<Text> progressText;
		std::shared_ptr<Text> unlockDescription;
	};
	std::shared_ptr<ScrollableContentList> m_meleeToolList;
	std::vector<MeleeToolDescription> m_meleeToolDescriptions;
	std::vector<ToolListComponents> m_meleeTools_listComponents;
	MeleeToolDescComponents m_meleeTools_descComponents;
	size_t m_meleeToolVisible = -1;
	void setVisibleMeleeTool(size_t index);

	// Hat components
	struct HatDescription {
		HatType type = HatType::MiningHelmet;
		std::wstring name;
		std::string iconName;
		std::wstring description;
		std::wstring unlockDescription;
		bool hasAchievementProgressBar = false;
		StatsManager::Achievement unlockAchievement;
		AppId_t unlockApp = 0;
		bool isLocked = false;
	};
	struct HatDescComponents {
		std::shared_ptr<UIGroup> lockedGroup;
		std::shared_ptr<UIGroup> unlockedGroup;
		std::shared_ptr<Text> title;
		std::shared_ptr<Image> icon;
		std::shared_ptr<Text> description;
		std::shared_ptr<UIGroup> progressGroup;
		std::shared_ptr<UIRectangle> progressBarFill;
		std::shared_ptr<UIRectangle> progressBarFull;
		std::shared_ptr<Text> progressText;
		std::shared_ptr<Text> unlockDescription;
	};
	std::shared_ptr<ScrollableContentList> m_hatList;
	std::vector<HatDescription> m_hatDescriptions;
	std::vector<ToolListComponents> m_hat_listComponents;
	HatDescComponents m_hats_descComponents;
	size_t m_hatsVisible = -1;
	void setVisibleHat(size_t index);

	SoundEntity m_toolSelectSound;

	// Controller button references
	std::shared_ptr<UIButton> m_lbButtonReference;
	std::shared_ptr<UIButton> m_rbButtonReference;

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
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;

private:
	void applyLocalizedTexts();
};

