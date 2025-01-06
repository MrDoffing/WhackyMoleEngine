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

	struct ColorPickerShard {
		std::shared_ptr<UIGroup> group;
		std::shared_ptr<UIShape> boundingBox;
		std::shared_ptr<UIShape> outlineInner;
		std::shared_ptr<UIShape> outlineOuter;
		float vel = 0;
		float pos = 0;
	};
	std::vector<ColorPickerShard> m_colorPickerShards;
	std::shared_ptr<UIEllipse> m_colorPickerBoundingArea;
	bool m_colorPickerOpen = true;
	float m_colorPickerAnim = 0.f;
	float m_colorPickerAnimMax = 0.4f;
	int m_colorPicker_selected = 0;

	ObjectRoot m_sceneRoot;
	bool m_setupCharacter = false;

	struct PlayerUI {
		std::shared_ptr<UIGroup> group;
		std::shared_ptr<UIRectangle> checkboxRectangle;
		std::shared_ptr<Image> checkboxIcon;
		std::shared_ptr<UIEllipse> colorEllipse;
		std::shared_ptr<Text> nameText;
		std::shared_ptr<UIGroup> addBotButtonGroup;
		std::shared_ptr<UIRectangle> addBotButtonBoundingBox;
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
				colorEllipse->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::Choosing:
				checkboxRectangle->setSolidFillColor(Color(0xf79615, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
				checkboxIcon->load(L"lobby_player_state_not_ready.png"); // only loads if new image
				checkboxIcon->setVisibility(true);
				colorEllipse->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::NotReady:
				checkboxRectangle->setSolidFillColor(Color(0xe83b3b, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
				checkboxIcon->load(L"lobby_player_state_not_ready.png"); // only loads if new image
				checkboxIcon->setVisibility(true);
				colorEllipse->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::Bot:
				checkboxRectangle->setSolidFillColor(Color(0x2d71b7, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
				checkboxIcon->load(L"lobby_player_state_bot.png"); // only loads if new image
				checkboxIcon->setVisibility(true);
				colorEllipse->setVisibility(true);
				nameText->setVisibility(true);
				break;
			case LobbyV2UIState::PlayerUI::State::Empty:
				checkboxRectangle->setSolidFillColor(Color(0x2b212a, 1.f));
				checkboxRectangle->getOutlineBrush().setSolidColor(Color(0x7f708a, 1.f));
				checkboxIcon->setVisibility(false);
				colorEllipse->setVisibility(false);
				nameText->setVisibility(false);
				break;
			}
		}
		void setColor(ShapeLib_Mineral::ColorType colorType) {
			colorEllipse->setSolidFillColor(ShapeLib_Mineral::getPartColor(colorType, ShapeLib_Mineral::PartType::Right));
			colorEllipse->getOutlineBrush().setSolidColor(ShapeLib_Mineral::getPartColor(colorType, ShapeLib_Mineral::PartType::Top));
		}
		void setColor(float3 color) {
			colorEllipse->setSolidFillColor(Color(color, 1.f));
			colorEllipse->getOutlineBrush().setSolidColor(UIPalette::White);
		}
	};
	std::array<PlayerUI, MAX_PLAYERS_LOBBY> m_playerUIs;

	static std::vector<float2> roundify(const std::vector<float2>& points, float radius, size_t quality);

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

