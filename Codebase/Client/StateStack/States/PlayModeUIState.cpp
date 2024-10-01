#include "pch.h"
#include "PlayModeUIState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Client.h"

class SelectionCard : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<UIRectangle> m_angelRing;

	std::shared_ptr<UIGroup> m_lockGroup;
	bool m_isLocked = false;

	const float ANGEL_RING_DURATION = 1.f;
	const float ANGEL_RING_SIZE = 30.f;

	bool m_hover = false;
	float m_ringTimer = ANGEL_RING_DURATION;

private:
	void draw(const D2D1::Matrix3x2F& transform) override {
		m_group->render(transform);
	}
	void onRectChange(const D2D1_RECT_F& rect) override {

	}

public:

	void setLocked(bool locked) {
		m_isLocked = locked;
		m_lockGroup->setVisibility(locked);
	}
	bool checkMouseClick() const {
		return m_hover && !m_isLocked && (IO::mousePressed(IO::LEFT) || GP::getInstance()->gamePadPressed(GamePadButton::A));
	}

	void updateInteraction(double dt) {
		m_ringTimer = Clamp(m_ringTimer + (float)dt, 0.f, ANGEL_RING_DURATION);
		float animFactor = fmod(m_ringTimer, ANGEL_RING_DURATION) / ANGEL_RING_DURATION;
		m_angelRing->setGridPosition(GridPosition(float2(), float2(300, 450) + float2(1, 1) * ANGEL_RING_SIZE * animFactor));
		m_angelRing->getOutlineBrush().setOpacity(1.f - animFactor);
		m_hover = m_background->checkMouseIntersection();
		if (m_ringTimer >= ANGEL_RING_DURATION && m_hover && !m_isLocked)
			m_ringTimer = 0;
		float currentScale = m_group->getScale().x;
		m_group->setScale(currentScale + ((m_hover ? 1.05f : 1.f) - currentScale) * (1.f - pow(0.00001f, (float)dt)));
	}

	SelectionCard(std::wstring iconName, std::wstring title, std::wstring description) {
		std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
		sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.f);
		smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
		smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

		float2 sectionSize(300, 450);
		std::shared_ptr<UIGroup> section = std::make_shared<UIGroup>();
		m_group = section;
		{ // background
			float2 pos(0, 0);
			float2 size = sectionSize;
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size));
			shape->getFillBrush().setSolidColor(UIPalette::Purple);
			shape->setSolidOutline(UIPalette::White, 2.5f);
			shape->setRoundness(10.f);
			section->addChild(shape);
			m_background = shape;
		}
		{ // angel ring
			float2 pos(0, 0);
			float2 size = sectionSize;
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size));
			shape->getFillBrush().setSolidColor(UIPalette::Transparent);
			shape->setSolidOutline(UIPalette::White, 2.5f);
			shape->setRoundness(10.f);
			section->addChild(shape);
			m_angelRing = shape;
		}
		{ // icon background
			float2 pos(0, -sectionSize.y / 2 + 20);
			float2 size(sectionSize.x - 20 * 2, sectionSize.x - 20 * 2);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
			shape->getFillBrush().setSolidColor(UIPalette::DarkPurple);
			shape->setRoundness(7.5f);
			section->addChild(shape);
		}
		{ // icon
			float2 pos(0, -sectionSize.y / 2 + 20);
			float2 size(sectionSize.x - 20 * 2, sectionSize.x - 20 * 2);
			std::shared_ptr<SVGLoader> shape = std::make_shared<SVGLoader>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top), iconName);
			section->addChild(shape);
		}
		{ // Header
			float2 pos(0, 70);
			float2 size(sectionSize.x, 30);
			std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top), sectionHeaderTextFormat, title);
			section->addChild(shape);
		}
		{ // description background
			float2 pos(0, sectionSize.y / 2 - 20);
			float2 size(sectionSize.x - 20 * 2, 90);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Center, VerAlign::Bottom));
			shape->getFillBrush().setSolidColor(UIPalette::DarkPurple);
			shape->setRoundness(7.5f);
			section->addChild(shape);
		}
		{ // description
			float2 pos(0, sectionSize.y / 2 - 20);
			float2 size(sectionSize.x - 30 * 2, 90);
			std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Bottom), smallDescriptiveTextFormat, description);
			shape->setColor(D2D1::ColorF::Gray);
			section->addChild(shape);
		}
		{ // locked
			m_lockGroup = std::make_shared<UIGroup>();
			section->addChild(m_lockGroup);
			{ // disable background
				float2 pos(0, 0);
				float2 size = sectionSize;
				std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size));
				shape->getFillBrush().setSolidColor(Color(0x000000, 0.9f));
				shape->setSolidOutline(UIPalette::White, 2.5f);
				shape->setRoundness(10.f);
				m_lockGroup->addChild(shape);
			}
			{ // disable Header
				float2 pos(0, 0);
				float2 size(sectionSize.x, 30);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), sectionHeaderTextFormat, L"DISCONNECTED\n[LOCKED]");
				m_lockGroup->addChild(shape);
			}
		}
		setLocked(false);

		setGridPosition(GridPosition(float2(), sectionSize));

		UINode::addChild(m_group, false);
	}
};


PlayModeUIState::PlayModeUIState() : StateItem("PlayModeUIState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, L"Play Selection");
	m_title->setTranslation(screenSize.x / 2, 200);
	m_title->setIsRootParent();

	float2 sectionSize(300, 450);
	m_lobbyListCard = std::make_shared<SelectionCard>(L"listIcon.svg", L"Lobby List", L"Join or create matches with custom settings and play around to your heart's content");
	m_lobbyListCard->setSkew(0, 0);
	m_lobbyListCard->setTranslation(0, 0);
	m_quickplayCard = std::make_shared<SelectionCard>(L"Flag.svg", L"Quickplay", L"Join a match quickly and play with the default match settings");
	m_quickplayCard->setSkew(0, -10);
	m_quickplayCard->setTranslation(-sectionSize.x - 40, tan(10.f * (3.1415f / 180.f)) * sectionSize.x / 2);
	m_sandboxCard = std::make_shared<SelectionCard>(L"depositIcon.svg", L"Sandbox", L"Go in alone to the sandbox mode and explore at your own pace");
	m_sandboxCard->setSkew(0, 10);
	m_sandboxCard->setTranslation(sectionSize.x + 40, tan(10.f * (3.1415f / 180.f)) * sectionSize.x / 2);

	m_group = std::make_shared<UIGroup>();
	m_group->setIsRootParent();
	m_group->setTranslation(screenSize / 2);
	m_group->addChild(m_lobbyListCard);
	m_group->addChild(m_quickplayCard);
	m_group->addChild(m_sandboxCard);
}

void PlayModeUIState::init()
{
}

void PlayModeUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);
	if (!Client::getInstance()->isConnected())
	{
		m_lobbyListCard->setLocked(true);
		m_quickplayCard->setLocked(true);
	}
	else {
		m_lobbyListCard->setLocked(false);
		m_quickplayCard->setLocked(false);
	}

	// Back button
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		Client::getInstance()->disconnect();
		pop_multi<StartUIState>(false);
	}

	m_lobbyListCard->updateInteraction(dt);
	if (m_lobbyListCard->checkMouseClick()) {
		StateItem::push<LobbyListUIState>();
	}

	m_quickplayCard->updateInteraction(dt);
	if (m_quickplayCard->checkMouseClick()) {
		StateItem::push<QuickplayUIState>();
	}

	m_sandboxCard->updateInteraction(dt);
	if (m_sandboxCard->checkMouseClick()) {
		Client::getInstance()->disconnect(); // TODO: find a way to play in sandbox without disconnecting
		StartGameEvent event;
		event.dispatch();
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

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void PlayModeUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
}

void PlayModeUIState::pause()
{
}

void PlayModeUIState::restart()
{
}

