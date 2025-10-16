#pragma once
#include "_UIWidgets.h"

class CommonMenuFoundation
{
private:
	// Drawables
	std::unique_ptr<Image> m_background;
	Cursor m_mouse;

public:
	CommonMenuFoundation();
	void loadBackgroundImage(std::wstring imageFile);
	void update(float dt);
	void drawUI_background();
	void drawUI_cursor();

};