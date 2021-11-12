#include "pch.h"
#include "DamageFlash.h"

bool DamageFlash::setGradientProperties()
{
	// define and set gradient colors
	D2D1_GRADIENT_STOP gradientStops[2];
	gradientStops[0].color = D2D1::ColorF(0xe83b3b, 0.0f);
	gradientStops[0].position = 0.0f;
	//gradientStops[1].color = D2D1::ColorF(0xe83b3b, 0.0f * this->m_opacity);
	//gradientStops[1].position = 0.5f;
	//gradientStops[2].color = D2D1::ColorF(0xae2334, 0.5f * this->m_opacity);
	//gradientStops[2].position = 0.9f;
	gradientStops[1].color = D2D1::ColorF(0xae2334, 0.75f * this->m_opacity);
	gradientStops[1].position = 1.0f;

	HRESULT check = Graphics::getInstance()->get2DdeviceContext()->CreateGradientStopCollection(gradientStops, 2, D2D1_GAMMA_1_0, D2D1_EXTEND_MODE_CLAMP, &this->m_gradientStops);
	if (FAILED(check))
	{
		ErrorLogger::logError("(DamageFlash::changeGradientBrush) Failed creating a gradient stop collection!\n", check);
		return false;
	}
	return true;

}

void DamageFlash::createGradientBrush()
{
	if (setGradientProperties())
	{
		float radiusX = m_position.right * 0.5f;
		float radiusY = m_position.bottom * 0.5f;

		HRESULT check = Graphics::getInstance()->get2DdeviceContext()->CreateRadialGradientBrush(
			D2D1::RadialGradientBrushProperties(
				D2D1::Point2F(radiusX, radiusY),
				D2D1::Point2F(0, 0),
				radiusX,
				radiusY),
			m_gradientStops.Get(),
			&m_gradientBrush
		);
		if (FAILED(check))
		{
			ErrorLogger::logError("(DamageFlash::createGradientBrush) Failed creating the gradient brush by using the provided gradient stops!\n", check);
		}
	}
}

void DamageFlash::scale()
{
	// This widget should not be scaled
}

void DamageFlash::update()
{
	this->m_position = D2D1::RectF(
		0.0f,
		0.0f,
		static_cast<float>(Graphics::getInstance()->getScreenSize().x),
		static_cast<float>(Graphics::getInstance()->getScreenSize().y));
	this->createGradientBrush();
}

DamageFlash::DamageFlash() noexcept
{
	this->m_position = D2D1::RectF(
		0.0f, 
		0.0f,
		static_cast<float>(Graphics::getInstance()->getScreenSize().x),
		static_cast<float>(Graphics::getInstance()->getScreenSize().y));

	this->createGradientBrush();
}

void DamageFlash::setOpactiy(float alpha)
{
	this->m_opacity = alpha;
	this->createGradientBrush();
}

void DamageFlash::render()
{
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_position, this->m_gradientBrush.Get());
}
