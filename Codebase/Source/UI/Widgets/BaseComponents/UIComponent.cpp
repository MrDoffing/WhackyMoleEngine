#include "pch.h"
#include "UIComponent.h"

#define MINIMUM_SCREEN_SIZE_FOR_UI_SCALING float2(1920.f, 1080.f)

void UIComponent::createBrush(UINT32 hexColor, float opacity)
{
	HRESULT check = Graphics2D::CreateSolidColorBrush(D2D1::ColorF(hexColor, opacity), &m_brush);
	if (FAILED(check))
	{
		ErrorLogger::logError("(UIComponent::createBrush) Failed using the renderTarget to create a brush!\n", check);
	}
}

void UIComponent::setBrush(UINT32 hexColor, float opacity)
{
	this->m_brush.Get()->SetColor(D2D1::ColorF(hexColor, opacity));
}

void UIComponent::setBrush(Color color)
{
	this->m_brush.Get()->SetColor(D2D1::ColorF(color.m_color, color.m_opacity));
}

void UIComponent::createHitBox()
{
	Graphics2DFactory::CreateRectangleGeometry(m_gridPosition.getPosition(), m_transformedWidget.ReleaseAndGetAddressOf());
	m_transformedWidget->GetBounds(UITransform::getMatrix(), &m_hitbox);
}

float2 UIComponent::getRelativeMousePosition() const
{
	DirectX::XMINT2 mp = IO::get()->getMouseCoordinates();
	D2D1::Matrix3x2F matrix = UINode::getHierarchyMatrix();
	matrix.Invert();
	D2D1_POINT_2F localMousePos = D2D1::Point2F((float)mp.x, (float)mp.y);
	localMousePos = matrix.TransformPoint(localMousePos);

	return float2(localMousePos.x, localMousePos.y);
}

// We use events to make sure we only update the widgets when a new screen resulotion has been delegated.
// Rendering 2D is not very expensive, but it does not make sense to recreate objects every frame.
void UIComponent::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (DelegateResolutionEvent::getEventID() == id)
	{
		//use position to determinate percentage of the original screen.
		//use percentage to create new position using the new screen resolotion.
		//use the float2() position with the matrixes?

		// Update all widgets
		this->update();

		if (m_isRootParent)
		{
			const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);
			// Keep relative position
			const float ratioHeight = (float)v->clientHeight / (float)v->prevClientHeight;
			const float ratioWidth = (float)v->clientWidth / (float)v->prevClientWidth;
			const float2 newTranslation = getTranslation() * float2(ratioWidth, ratioHeight);
			setTranslation(newTranslation);
			// Handle scaling
			// UI will scale down when below default size.
			const float2 sizeReference = MINIMUM_SCREEN_SIZE_FOR_UI_SCALING;
			const float preScale = std::fmin(std::fmin((float)v->prevClientWidth / sizeReference.x, (float)v->prevClientHeight / sizeReference.y), 1.f);
			const float newScale = std::fmin(std::fmin((float)v->clientWidth / sizeReference.x, (float)v->clientHeight / sizeReference.y), 1.f);
			setScale(getScale() * newScale / preScale);
		}

		// update the transform matrix
		//this->m_translation = D2D1::Matrix3x2F::Translation(this->m_x, this->m_y);
		//this->m_rotation = D2D1::Matrix3x2F::Rotation(this->m_angle, this->m_gridPosition.getAbsolutePosition().m_center);
		//this->m_scale = D2D1::Matrix3x2F::Scale(this->m_percentage, this->m_percentage, this->m_gridPosition.getAbsolutePosition().m_center);
		//this->m_skew = D2D1::Matrix3x2F::Skew(this->m_xAngle, this->m_yAngle, this->m_gridPosition.getAbsolutePosition().m_center);

		// create new hitbox
		this->createHitBox();
	}
	else if (DelegateUIScaleEvent::getEventID() == id)
	{
		// Scale all widgets
		const DelegateUIScaleEvent* v = static_cast<const DelegateUIScaleEvent*>(e);
		this->m_currentScale = v->percentage;
		this->scale();
		this->createHitBox();
	}
}

// Creates a basic brush, color doesn't matter as it will be written over
UIComponent::UIComponent() noexcept
{
	EventListener::attach<DelegateResolutionEvent>();
	EventListener::attach<DelegateUIScaleEvent>();

	this->createBrush(0xffffff, 0.5f);
	this->m_currentScale = 1.0f;
	this->m_percentage = 1.0f;
}

void UIComponent::setIsRootParent(bool parent)
{
	m_isRootParent = parent;
	if (parent) {
		const float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

		//// Keep relative position
		//const float ratioHeight = (float)v->clientHeight / (float)v->prevClientHeight;
		//const float ratioWidth = (float)v->clientWidth / (float)v->prevClientWidth;
		//const float2 newTranslation = getTranslation() * float2(ratioWidth, ratioHeight);
		//setTranslation(newTranslation);
		
		// Handle scaling
		// UI will scale down when below default size.
		const float2 sizeReference = MINIMUM_SCREEN_SIZE_FOR_UI_SCALING;
		const float preScale = 1.f;
		const float newScale = std::fmin(std::fmin((float)screenSize.x / sizeReference.x, (float)screenSize.y / sizeReference.y), 1.f);
		setScale(getScale() * newScale / preScale);
	}
}

void UIComponent::setVisibility(bool visible)
{
	m_visibility = visible;
}

bool UIComponent::isVisible() const
{
	return m_visibility;
}

bool UIComponent::checkMouseIntersection()
{
	if (!isVisible())
		return false;
	D2D1_RECT_F rect = getLocalRect();
	float2 relativeMP = UIComponent::getRelativeMousePosition();
	return relativeMP.x > rect.left
		&& relativeMP.x < rect.right
		&& relativeMP.y > rect.top
		&& relativeMP.y < rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

D2D1_RECT_F UIComponent::getLocalRect()
{
	return m_gridPosition.getPosition();
}

// Change gridposition, will continue readjusting with the screen size as long as GRID_X and GRID_Y has been used
// Otherwise widget would have to be manually be readjusted.
// NOTE: if you want to animate a widget you can still use GRID_X and GRID_Y together with the matrix functions as they will be applied on top.
void UIComponent::setUIPosition(UIPosition position)
{
	this->m_UIPosition = position;
	this->createHitBox();
	this->update();

	onRectChange(m_UIPosition.getPosition());
}

// Useful if you want to position an object manually, 
// will no longer automatically readjust with the screen size!
void UIComponent::setAbsolutePosition(float left, float right, float top, float bottom)
{
	this->m_gridPosition.setAboslutePosition(left, right, top, bottom);
	this->createHitBox();
	this->update();
}

// set the aboslute position using x and y coordinates (in pixels),
// will no longer automatically readjust with the screen size!
void UIComponent::setAbsolutePosition(float x, float y)
{
	this->m_gridPosition.setAboslutePosition(x, y);
	this->createHitBox();
	this->update();
}

void UIComponent::setAbsolutePosition(D2D1_RECT_F position)
{
	this->m_gridPosition.setAboslutePosition(position.left, position.right, position.top, position.bottom);
	this->createHitBox();
	this->update();
}

AbsolutePosition UIComponent::getAbsolutePositon()
{
	return this->m_gridPosition.getAbsolutePosition();
}

void UIComponent::render(const D2D1::Matrix3x2F& parent)
{
	if (!isVisible())
		return;

	// Calc transform
	D2D1::Matrix3x2F transform = UITransform::getMatrix() * parent;

	// Set transformation for the widget before drawing
	Graphics2D::SetTransform(transform);

	// Draw Itself
	this->draw(transform);

	// Reset the transformation so it does not affect the other widgets
	Graphics2D::SetTransform(D2D1::Matrix3x2F::Identity());

	// Draw child nodes
	const std::vector<std::shared_ptr<UINode>>& nodes = UINode::getChildren();
	for (size_t i = 0; i < nodes.size(); i++)
	{
		UIComponent* component = static_cast<UIComponent*>(nodes[i].get());
		component->render(transform);
	}
}
