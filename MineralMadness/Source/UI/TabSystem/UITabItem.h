#pragma once

class UITabItem
{
protected:
	std::wstring m_title;

public:
	UITabItem();

	virtual void update(double dt) = 0;
	virtual void select() = 0;
	virtual void deselect() = 0;
	virtual void draw() = 0;

	// Add more functions if more attributes are needed to define a button.
	// Alternativly instead of using get functions a TAB_DESC struct 
	// could be created that contain all the info about the tab button.
	std::wstring getTitle() const;
};