#pragma once

class PlayerInfo : public UIComponent {
private:
	struct block {
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> text;
	};
	
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_root;

	//Base components of the leaderboard
	ClientID m_id;
	block m_position;
	block m_player;
	block m_bag;
	block m_deposit;
	block m_ping;

	//sizes and margins for editing
	const float2 m_backgroundSize = float2(492.0f, 84.0f);
	const float2 m_nameTextBoxSize = float2(415.0f, 68.0f);
	const float m_backgroundRoundness = 9.0f; 

	const float m_outlineSize = 10.0f;

	const float m_ItemBoxPadding = 12.0f; //between bag, deposit and background outline
	const float m_ItemBoxPaddingInternal = 12.0f; //between the bag and deposit box & Name and position
	const float2 m_itemBackgroundSize = float2(65.0f, 60.0f); 

	const float m_item_roundness = 5.0f;
	const float m_positionBoxPadding = 8.0f; //between position background and background outline
	const float2 m_positionBackgroundSize = float2(52.0f, 68.0f); 
	void draw(const D2D1::Matrix3x2F& transform) override {}
public:
	PlayerInfo(
		std::shared_ptr<TextFormat> scoreboardFormat, 
		std::shared_ptr<TextFormat> nameFormat, 
		std::shared_ptr<TextFormat> pingFormat, 
		std::shared_ptr<TextFormat> itemFormat) noexcept;
	virtual ~PlayerInfo() = default;

	void refreshUI() override;
	const ClientID getID();
	const int getLeaderboardPosition();
	void updateID(ClientID id);
	void updatePosition(int position);
	void updateName(std::wstring name);
	void updateBag(int bag);
	void updateDeposit(int deposit);
	void updatePlayerColor(UINT32 color);
	void updatePing(int ping);

	void setFormat(std::shared_ptr<TextFormat> scoreboardFormat,
		std::shared_ptr<TextFormat> nameFormat,
		std::shared_ptr<TextFormat> pingFormat,
		std::shared_ptr<TextFormat> itemFormat);

	const float2 getBackgroundSize();
	const float2 getItemSize();
	const float getItemPaddingInternal();
	const float getItemPadding();
	const float getOutlineSize();
};

class GameInformation : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIGroup> m_leaderboardRoot;
	std::shared_ptr<keyIcon> m_leaderboardInput;

	const float m_iconPadding = 10.0f;
	const float2 m_iconSize = float2(75.0f, 50.0f);
	std::shared_ptr<SVGLoader> m_bagIcon;
	std::shared_ptr<SVGLoader> m_depositIcon;

	std::shared_ptr<TextFormat> m_scoreboardPositionFormat;
	std::shared_ptr<TextFormat> m_playerNameFormat;
	std::shared_ptr<TextFormat> m_pingFormat;
	std::shared_ptr<TextFormat> m_itemFormat;
	std::shared_ptr<TextFormat> m_mineralPickupFormat;

	const float m_positionFontSize = 72.0f;
	const float m_playerFontSize = 36.0f;
	const float m_itemFontSize = 48.0f;
	const float m_pingFontSize = 24.0f;
	const float m_mineralPickupFontSize = 36.0f;

	std::vector<std::shared_ptr<PlayerInfo>> m_leaderboard;
	std::shared_ptr<PlayerInfo> m_localPlayer;

	const float m_scoreboardPadding = 20.0f;

	//const float m_padding = 36.6f; //padding between the leaderboard boxes
	float calculateTranslation(float position);
	int findPositionInLeaderboard(ClientID id);
	void refreshUI() override;
public:
	GameInformation() noexcept;
	virtual ~GameInformation() = default;


	void updateLeaderboard(int i, ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void clearEntries();

	void update(float dt);
	void bagChange(int change, float timer);
	int getSize() const;
};