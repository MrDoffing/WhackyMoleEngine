#include "pch.h"
#include "UIComponent.h"

void UIComponent::createBrush(UINT32 hexColor, float opacity)
{
	HRESULT check = Graphics::getInstance()->get2DdeviceContext()->CreateSolidColorBrush(D2D1::ColorF(hexColor, opacity), &m_brush);
	if (FAILED(check))
	{
		ErrorLogger::logError("(UIComponent::createBrush) Failed using the renderTarget to create a brush!\n", check);
	}
}

void UIComponent::setBrush(UINT32 hexColor, float opacity)
{
	this->m_brush.Get()->SetColor(D2D1::ColorF(hexColor, opacity));
}

void UIComponent::createHitBox()
{
	Graphics::getInstance()->get2Dfactory()->CreateRectangleGeometry(m_gridPosition.getPosition(), &m_transformedWidget);
	m_transformedWidget->GetBounds((m_skew * m_translation * m_rotation * m_scale), &m_hitbox);
}

void UIComponent::setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type)
{
	//Doesn't have to be implimented, this function mainly exist for when another widget contains an svgLoader widget
}

// We use events to make sure we only update the widgets when a new screen resulotion has been delegated.
// Rendering 2D is not very expensive, but it does not make sense to recreate objects every frame.
void UIComponent::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (DelegateResolutionEvent::getEventID() == id)
	{
		// Update all widgets
		this->update();

		// update the transform matrix
		this->m_translation = D2D1::Matrix3x2F::Translation(this->m_x, this->m_y);
		this->m_rotation = D2D1::Matrix3x2F::Rotation(this->m_angle, this->m_gridPosition.getAbsolutePosition().m_center);
		this->m_scale = D2D1::Matrix3x2F::Scale(this->m_percentage, this->m_percentage, this->m_gridPosition.getAbsolutePosition().m_center);
		this->m_skew = D2D1::Matrix3x2F::Skew(this->m_xAngle, this->m_yAngle, this->m_gridPosition.getAbsolutePosition().m_center);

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
	this->m_rotation = D2D1::Matrix3x2F::Identity();
	this->m_angle = 0.0f;

	this->m_scale = D2D1::Matrix3x2F::Identity();
	this->m_percentage = 1.0f;

	this->m_translation = D2D1::Matrix3x2F::Identity();
	this->m_x = 0.0f;
	this->m_y = 0.0f;

	this->m_skew = D2D1::Matrix3x2F::Identity();
	this->m_xAngle = 0.0f;
	this->m_yAngle = 0.0f;

	this->m_transform = false;
}

// Change gridposition, will continue readjusting with the screen size as long as GRID_X and GRID_Y has been used
// Otherwise widget would have to be manually be readjusted.
// NOTE: if you want to animate a widget you can still use GRID_X and GRID_Y together with the matrix functions as they will be applied on top.
void UIComponent::setGridPosition(GridPosition position)
{
	this->m_gridPosition = position;
	this->createHitBox();
	this->update();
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

D2D1::Matrix3x2F UIComponent::getRotationMatrix()
{
	return this->m_rotation;
}

D2D1::Matrix3x2F UIComponent::getScaleMatrix()
{
	return this->m_scale;
}

D2D1::Matrix3x2F UIComponent::getTranslationMatrix()
{
	return this->m_translation;
}

D2D1::Matrix3x2F UIComponent::getSkewMatrix()
{
	return this->m_skew;
}

void UIComponent::setTranslation(float x, float y)
{
	this->m_x = x;
	this->m_y = y;
	this->m_transform = true;
	this->m_translation = D2D1::Matrix3x2F::Translation(this->m_x, this->m_y);
	this->setSubWidgets(this->m_translation, MATRIX_TYPE::TRANSLATION);
	this->createHitBox();
}

void UIComponent::setRotation(float rotation)
{
	this->m_angle = rotation;
	this->m_transform = true;
	this->m_rotation = D2D1::Matrix3x2F::Rotation(this->m_angle, this->m_gridPosition.getAbsolutePosition().m_center);
	this->setSubWidgets(this->m_rotation, MATRIX_TYPE::ROTATION);
	this->createHitBox();
}

void UIComponent::setScale(float percentage)
{
	this->m_percentage = percentage;
	this->m_transform = true;
	this->m_scale = D2D1::Matrix3x2F::Scale(this->m_percentage, this->m_percentage, this->m_gridPosition.getAbsolutePosition().m_center);
	this->setSubWidgets(this->m_scale, MATRIX_TYPE::SCALE);
	this->createHitBox();
}

void UIComponent::setSkew(float angleX, float angleY)
{
	this->m_xAngle = angleX;
	this->m_yAngle = angleY;
	this->m_transform = true;
	this->m_skew = D2D1::Matrix3x2F::Skew(this->m_xAngle, this->m_yAngle, this->m_gridPosition.getAbsolutePosition().m_center);
	this->setSubWidgets(this->m_skew, MATRIX_TYPE::SKEW);
	this->createHitBox();
}

void UIComponent::setTranslation(D2D1::Matrix3x2F matrix)
{
	this->m_translation = matrix;
}

void UIComponent::setRotation(D2D1::Matrix3x2F matrix)
{
	this->m_rotation = matrix;
}

void UIComponent::setScale(D2D1::Matrix3x2F matrix)
{
	this->m_scale = matrix;
}

void UIComponent::setSkew(D2D1::Matrix3x2F matrix)
{
	this->m_skew = matrix;
}

void UIComponent::render()
{
	if(this->m_transform)
	{
		// Set transformation for the widget before drawing
		Graphics::getInstance()->get2DdeviceContext()->SetTransform(this->m_translation * this->m_skew * this->m_rotation * this->m_scale);
		this->draw();


		// Reset the transformation so it does not affect the other widgets
		Graphics::getInstance()->get2DdeviceContext()->SetTransform(D2D1::Matrix3x2F::Identity());
	}
	else
	{
		this->draw();
	}

}


WidgetColor::WidgetColor(Color baseColor, Color hoverColor, Color clickColor) noexcept
{
	this->m_base = baseColor;
	this->m_hover = hoverColor;
	this->m_click = clickColor;
}

void WidgetColor::setBaseColor(Color baseColor)
{
	this->m_base = baseColor;
}

void WidgetColor::setHoverColor(Color hoverColor)
{
	this->m_hover = hoverColor;
}

void WidgetColor::setClickColor(Color clickColor)
{
	this->m_click = clickColor;
}

Color WidgetColor::getBaseColor()
{
	return this->m_base;
}

Color WidgetColor::getHoverColor()
{
	return this->m_hover;
}

Color WidgetColor::getClickColor()
{
	return this->m_click;
}
