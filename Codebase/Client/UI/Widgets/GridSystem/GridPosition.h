#include "GridSystem.h"

// This is the class every widget will need to use to be positioned correctly on the screen.
class GridPosition : EventListener
{
protected:
	GridSystem m_gridSystem;
	GRID_POSITION_TYPE m_positionType;

	RelativePosition m_relativePosition;
	AbsolutePosition m_currentPosition;
	AbsolutePosition m_originalPosition;

	bool m_willAdjust;

	bool checkIfPercentageChange() const;
	bool checkIfLeftSideShouldScale() const;
	bool checkIfRightSideShouldScale() const;
	bool checkIfTopSideShouldScale() const;
	bool checkIfBottomSideShouldScale() const;
	float calculateWidth(AbsolutePosition position);
	float calculateHeight(AbsolutePosition position);
	void onEvent(const Event* e) override;
public:
	GridPosition(GRID_X x, GRID_Y y, float width, float height, GRID_POSITION_TYPE positionType);
	GridPosition(float left = 0.0f, float right = 300.0f, float top = 0.0f, float bottom = 300.0f);
	virtual ~GridPosition() = default;

	void scaleWidget(float percentage);
	D2D1_RECT_F getPosition();

	AbsolutePosition getCurrentPosition();
	RelativePosition getRelativePosition();
	GRID_POSITION_TYPE getGridPositionType();

	void setAdjustable(bool adjustable);
	D2D1_RECT_F changeCurrentPosition(float left, float right, float top, float bottom);
	void changeGridPositionType(GRID_POSITION_TYPE positionType);
};

//class TopLeft : public GridPosition 
//{
//private: 
//public:
//	TopLeft(GRID_X x, GRID_Y y, float width, float height);
//	virtual ~TopLeft() = default;
//
//	void scaleWidget(float percentage) override;
//	D2D1_RECT_F getPosition() override;
//};