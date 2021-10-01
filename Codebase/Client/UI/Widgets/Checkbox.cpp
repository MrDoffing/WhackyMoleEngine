#include "pch.h"
#include "Checkbox.h"

bool Checkbox::changeGradientBrush()
{
	// define and set gradient colors
	D2D1_GRADIENT_STOP gradientStops[3];
	gradientStops[0].color = D2D1::ColorF(0x1ebc73, 1.0f);
	gradientStops[0].position = 0.0f;
	gradientStops[1].color = D2D1::ColorF(0x1ebc73, 1.0f);
	gradientStops[1].position = 9.0f;
	gradientStops[1].color = D2D1::ColorF(0xcddf6c, 1.0f);
	gradientStops[1].position = 1.0f;


	HRESULT check = Graphics::getInstance()->get2DRenderTarget()->CreateGradientStopCollection(gradientStops, 3, D2D1_GAMMA_1_0, D2D1_EXTEND_MODE_CLAMP, &m_gradientStops);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Checkbox::changeGradientBrush) Failed creating a gradient stop collection!\n", check);
		return false;
	}
	return true;
}

void Checkbox::createGradientBrush()
{
	HRESULT check = Graphics::getInstance()->get2DRenderTarget()->CreateLinearGradientBrush(
		D2D1::LinearGradientBrushProperties(
			D2D1::Point2F(m_checkBoxPosition.rect.left, m_checkBoxPosition.rect.top),
			D2D1::Point2F(m_checkBoxPosition.rect.left, m_checkBoxPosition.rect.bottom)),
		m_gradientStops.Get(),
		&m_gradientBrush);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Checkbox::createGradientBrush) Failed creating the gradient brush by using the provided gradient stops!\n", check);
	}
}

void Checkbox::createCheckObject()
{
	HRESULT check = Graphics::getInstance()->get2Dfactory()->CreatePathGeometry(&m_checkGeometry);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Checkbox::createCheckObject) Failed using the 2Dfactory to create a pathGeometry!\n", check);
	}
	else {
		HRESULT check = m_checkGeometry->Open(&m_sink);
		if (FAILED(check))
		{
			ErrorLogger::logError("(Checkbox::createCheckObject) Failed opening the geometry sink!\n", check);
		}
		else
		{
			m_sink->SetFillMode(D2D1_FILL_MODE_WINDING);
			
			// Start with the most top right point
			m_sink->BeginFigure(D2D1::Point2F(m_checkBoxPosition.rect.right + (m_checkBoxWidth * 0.45f), m_checkBoxPosition.rect.top + (m_checkBoxHeight * 0.05f)), D2D1_FIGURE_BEGIN_FILLED);

			D2D1_POINT_2F points[] = 
			{
				// Add the point furthest to the top
			   D2D1::Point2F(m_checkBoxPosition.rect.right + (m_checkBoxWidth * 0.35f), m_checkBoxPosition.rect.top - (m_checkBoxHeight * 0.05f)),

				// Add middle top
			   D2D1::Point2F(m_checkBoxPosition.rect.right - (m_checkBoxWidth * 0.7f), m_checkBoxPosition.rect.top + (m_checkBoxHeight * 0.7f)),

			   // Add second left top
			   D2D1::Point2F(m_checkBoxPosition.rect.left - (m_checkBoxWidth * 0.2f), m_checkBoxPosition.rect.bottom - (m_checkBoxHeight * 0.6f)),

			   // Add furthest left
			   D2D1::Point2F(m_checkBoxPosition.rect.left - (m_checkBoxWidth * 0.3f), m_checkBoxPosition.rect.bottom - (m_checkBoxHeight * 0.5f)),

			   //Add bottom
			   D2D1::Point2F(m_checkBoxPosition.rect.right - (m_checkBoxWidth * 0.7f), m_checkBoxPosition.rect.bottom),
			};
			m_sink->AddLines(points, ARRAYSIZE(points));

			m_sink->EndFigure(D2D1_FIGURE_END_CLOSED);



			HRESULT check = m_sink->Close();
			if (FAILED(check))
			{
				ErrorLogger::logError("(Checkbox::createCheckObject) Failed closing the geometry sink!\n", check);
			}
		}
	}
}

Checkbox::Checkbox(D2D1_RECT_F checkBoxPosition, IDWriteTextFormat* format, std::wstring text, float textDistanceTocheckBox) noexcept
{
	this->m_checkBoxPosition = D2D1::RoundedRect(checkBoxPosition, 5.0f, 5.0f);
	this->m_textDistanceToCheckBox = textDistanceTocheckBox;
	this->m_checkBoxWidth = m_checkBoxPosition.rect.right - m_checkBoxPosition.rect.left;
	this->m_checkBoxHeight = m_checkBoxPosition.rect.bottom - m_checkBoxPosition.rect.top;

	this->m_text = std::unique_ptr<Text>(new Text(D2D1::RectF(
		m_checkBoxPosition.rect.left - m_textDistanceToCheckBox,
		m_checkBoxPosition.rect.top,
		m_checkBoxPosition.rect.left - 10.0f,
		m_checkBoxPosition.rect.bottom),
		format,
		text)
		);

	if (this->changeGradientBrush()) 
	{
		this->createGradientBrush();
	}
	this->createCheckObject();

	this->m_checked = false;
	this->m_checkBoxColor = std::unique_ptr<WidgetColor>(new WidgetColor(Color(0xc7dcd0, 1.0f), Color(0xffffff, 1.0f), Color(0xc7dcd0, 1.0f)));
	this->m_checkColor.m_color = 0x1ebc73;
	this->m_checkColor.m_opacity = 1.0f;
	this->m_textColor.m_color = 0xffffff;
	this->m_textColor.m_opacity = 1.0f;
}

bool Checkbox::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_checkBoxPosition.rect.left
		&& IO::get()->getMouseCoordinates().x < m_checkBoxPosition.rect.right
		&& IO::get()->getMouseCoordinates().y > m_checkBoxPosition.rect.top
		&& IO::get()->getMouseCoordinates().y < m_checkBoxPosition.rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

bool Checkbox::checkMouseClick()
{
	// The checkBox was clicked
	if (IO::get()->mousePressed(IO::MouseButton::LEFT) && checkMouseHover()) {
		// The check box was filled in, time to uncheck
		if (m_checked) 
		{
			// What happenes when we want to uncheck something?
			//
			//
		}
		// The checkbox was not filled in, time to check it
		else {
			// What happens when we have checked it?
			//
			//
		}
		// Either way no matter it current state, we need to toggle it to the opposite one
		m_checked = !m_checked;
		return true;
	}
	// We failed clicking on the checkbox
	return false;
}

void Checkbox::changeCheckBoxColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_checkBoxColor->setBaseColor(baseColor);
	this->m_checkBoxColor->setHoverColor(hoverColor);
	this->m_checkBoxColor->setClickColor(clickColor);
}

void Checkbox::changeCheckColor(Color baseColor)
{
	this->m_checkColor = baseColor;
}

void Checkbox::changeTextColor(Color baseColor)
{
	this->m_textColor = baseColor;
}

D2D1_RECT_F Checkbox::getPosition() const
{
	return m_checkBoxPosition.rect;
}

// For now we currently do not have scalable UI,
// This will be fixed at a later stage and will happen in this function.
void Checkbox::update()
{

}

void Checkbox::render()
{
	checkMouseClick();

	//If it has been clicked on
	if (m_checked)
	{
		this->updateBrush(m_checkColor.m_color, m_checkColor.m_opacity);
		//Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(m_checkBoxPosition, m_gradientBrush.Get());

		this->updateBrush(m_checkBoxColor->getClickColor().m_color, m_checkBoxColor->getClickColor().m_opacity);
		Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(m_checkBoxPosition, m_brush.Get());
	}
	// If player is hovering
	else if (checkMouseHover())
	{
		this->updateBrush(m_checkBoxColor->getHoverColor().m_color, m_checkBoxColor->getHoverColor().m_opacity);
	}
	// Otherwise base color
	else 
	{
		this->updateBrush(m_checkBoxColor->getBaseColor().m_color, m_checkBoxColor->getBaseColor().m_opacity);
	}
	Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(m_checkBoxPosition, m_brush.Get(), 2.0f);

	if (m_checked) 
	{
		Graphics::getInstance()->get2DRenderTarget()->FillGeometry(m_checkGeometry.Get(), m_gradientBrush.Get());
	}

	this->m_text->changeColor(m_textColor.m_color, m_textColor.m_opacity);
	this->m_text->render();
}
