#pragma once
#include "GridSystem.h"

// This is the class every widget will need to use to be positioned correctly on the screen.
enum class HorAlign {
	Left, Center, Right
};
enum class VerAlign {
	Top, Center, Bottom
};
class GridPosition : EventListener
{
private:
	GridSystem m_gridSystem;
	GRID_POSITION_TYPE m_positionType;

	RelativePosition m_relativePosition;
	AbsolutePosition m_currentPosition;

	// Only used when scaling a widget
	AbsolutePosition m_originalPosition;
	bool m_willAdjust;

	bool checkIfPercentageChange() const;
	bool checkIfLeftSideShouldScale() const;
	bool checkIfRightSideShouldScale() const;
	bool checkIfTopSideShouldScale() const;
	bool checkIfBottomSideShouldScale() const;

	D2D1_POINT_2F calculateCenterPosition(AbsolutePosition position);
	float calculateWidth(AbsolutePosition position);
	float calculateHeight(AbsolutePosition position);

	void onEvent(const Event* e) override;
public:
	GridPosition(GRID_X x, GRID_Y y, float width, float height, GRID_POSITION_TYPE positionType);
	GridPosition(float left = 0.0f, float top = 0.0f, float right = 0.0f, float bottom = 0.0f);
	GridPosition(float2 position, float2 size, HorAlign horAlign = HorAlign::Center, VerAlign verAlign = VerAlign::Center);
	GridPosition(const D2D1_RECT_F& rect);
	virtual ~GridPosition() = default;

	void scaleWidget(float percentage);

	D2D1_RECT_F getPosition();

	AbsolutePosition getAbsolutePosition();
	RelativePosition getRelativePosition();
	GRID_POSITION_TYPE getGridPositionType();

	void setAdjustable(bool adjustable);
	D2D1_RECT_F setAboslutePosition(float x, float y);
	D2D1_RECT_F setAboslutePosition(float left, float right, float top, float bottom);
	void setGridPositionType(GRID_POSITION_TYPE positionType);
};