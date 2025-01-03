#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "LobbyManager.h"
#include "ObjectRoot.h"
#include "TextureRepository.h"

class LobbyV2UIState : public StateItem, public CommonMenuFoundation
{
private:

	std::shared_ptr<Button> m_backButton;

	Resource<Texture> m_backgroundTexture;

	ObjectRoot m_sceneRoot;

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

