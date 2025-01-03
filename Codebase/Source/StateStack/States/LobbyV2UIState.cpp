#include "pch.h"
#include "LobbyV2UIState.h"
#include "Network.h"
#include "GamePadHandler.h"
#include "UITextFormats.h"
#include "IOHandler.h"

LobbyV2UIState::LobbyV2UIState() : StateItem("LobbyV2UIState")
{

	m_backgroundTexture = TextureRepository::getInstance()->get("mine.png", false);

	// Back Button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), UITextFormats::GetFormat(UITextFormats::Button), L"BACK", 10.0f);

	m_sceneRoot.load_rootScene("CharacterOverview");
}

void LobbyV2UIState::init()
{
}

void LobbyV2UIState::destruct()
{
}

void LobbyV2UIState::update(double dt)
{
	CommonMenuFoundation::update(dt);

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyCom& lobbyCom = lobbyManager.getLobby();

	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		// Request to leave lobby
		lobbyManager.leaveLobby();
		pop_one(false);
	}

	if (!lobbyManager.isConnectedToLobby()) {
		// In wrong state, pop back one.
		pop_one(false);
	}

	m_sceneRoot.update(dt);

	{
		const std::vector<std::shared_ptr<Animation>>& objects = *m_sceneRoot.getGameObjects<Animation>();
		if (objects.size() > 0) {
			//objects[0]
		}
	}
}

void LobbyV2UIState::draw()
{
	// Draw background
	if (m_backgroundTexture.isLoaded()) {
		float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

		float x = (float)Graphics::getInstance()->getClientSize().x / 16;
		float y = (float)Graphics::getInstance()->getClientSize().y / 9;
		float2 fitBackgroundSize = (x > y ?
			float2(1.f, x / y) :
			float2(y / x, 1.f));

		float2 mousePos = float2((float)IO::get()->getMouseCoordinates().x, (float)IO::get()->getMouseCoordinates().y);
		float2 normMouseOffsetToCenter = float2(0.5f, 0.5f) - (mousePos / clientSize);

		const float backgroundPanningScale = 0.01f;
		const float2 backgroundSize = fitBackgroundSize * (1.f + backgroundPanningScale);
		const float2 backgroundOffset = normMouseOffsetToCenter * backgroundPanningScale;
		const float2 topLeftUV = float2(0.5f, 0.5f) - backgroundSize / 2 + backgroundOffset;
		const float2 bottomRightUV = float2(0.5f, 0.5f) + backgroundSize / 2 + backgroundOffset;

		Graphics::getInstance()->debugDraw_srvOnBackground(m_backgroundTexture.get().getSRV(), topLeftUV, bottomRightUV);
	}

	// Setup perspective
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	const float3 cameraPos = float3(-0.204, 0.299, 0.768);
	const Quaternion cameraRot = Quaternion(0.021, 0.930, -0.053, 0.364);
	camera.setPosition(cameraPos);
	camera.setRotation(cameraRot);
	camera.projectionProperties().m_fieldOfView = DegreeToRadian(60.f);

	// Draw character overview
	m_sceneRoot.draw();

}

void LobbyV2UIState::drawUI()
{
	Graphics2D::BeginDraw();

	/*
	* Background needs to be drawn before the deferred rendering stage.
	* Using debugDraw_srvOnBackground.
	*/
	//CommonMenuFoundation::drawUI_background();

	// Stuff to draw
	m_backButton->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void LobbyV2UIState::play()
{
}

void LobbyV2UIState::pause()
{
}

void LobbyV2UIState::restart()
{
}
