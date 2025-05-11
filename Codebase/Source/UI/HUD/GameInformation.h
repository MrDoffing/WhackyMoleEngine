#pragma once

class PlayerInfo : public UIComponent {
private:
	struct block
	{
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> text;
	};
	
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	//Base components of the leaderboard
	ClientID m_id;
	block m_position;
	block m_player;
	block m_bag;
	block m_deposit;
	block m_ping;

	//sizes and margins for editing
	const float2 m_backgroundSize = float2(725.0f, 112.0f); //(W, H)
	const float m_outlineSize = 25.0f;
	const float m_screenPadding = 40.0f;

	const float m_ItemBoxPadding = 11.0f; //between bag, deposit and background outline
	const float m_ItemBoxPaddingInternal = 16.0f; //between the bag and deposit box & Name and position
	const float2 m_itemBackgroundSize = float2(100.0f, 90.0f); //(W, H)
	
	const float m_positionBoxPadding = 6.0f; //between position background and background outline
	const float2 m_positionBackgroundSize = float2(75.0f,100.0f); //(W, H)

	const float m_positionFontSize = 72.0f;
	const float m_playerAndItemFontSize = 48.0f;

	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	PlayerInfo() noexcept;
	virtual ~PlayerInfo() = default;

	const int getLeaderboardPosition();
	void updateID(ClientID id);
	void updatePosition(int position);
	void updateName(std::wstring name);
	void updateBag(int bag);
	void updateDeposit(int deposit);
	void updatePlayerColor(UINT32 color);
	void updatePing(int ping);
};

class GameInformation : public UIComponent
{
private:
	std::vector<PlayerInfo> m_leaderboard;
	PlayerInfo m_localPlayer;

	const float m_padding = 36.6f; //padding between the leaderboard boxes
	const float2 m_backgroundSize = float2(725.0f, 112.0f); //(W, H)
	float m_cellSize = 130.0f;

	std::shared_ptr<TextFormat> m_playerAnditemformat;
	std::shared_ptr<TextFormat> m_positionformat;
	const float m_positionFontSize = 72.0f;
	const float m_playerAndItemFontSize = 48.0f;

	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	GameInformation() noexcept;
	virtual ~GameInformation() = default;


	void updateLeaderboard(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void clearEntries();


	void bagChange(int change, float timer);
	void update() override;
	int getSize() const;
};

/*
TODO:
1. add players to leaderboard
need name, color and ID to create them, rest is 0

*/