#include "pch.h"
#include "UISlider.h"
#include "UITextFormats.h"
#include "Palette.h"

void UISlider::refreshUI()
{
}

void UISlider::setValue(int value)
{
	if (value >= m_rangeMin && value <= m_rangeMax) {
		m_value = value;
		float factor = (float)(value - m_rangeMin) / (m_rangeMax - m_rangeMin);
		// update handle position
		float2 pos = m_sliderButtonGroup->getTranslation();
		const float movementWidthLimit = UIRect(m_UIPosition.getRect()).width() - UIRect(m_sliderButtonHitbox->getUIPosition().getRect()).width();
		const float stepSize = movementWidthLimit / float(m_rangeMax - m_rangeMin);
		pos.x = movementWidthLimit * factor;
		pos.x = round(pos.x / stepSize) * stepSize;
		m_sliderButtonGroup->setTranslation(pos);
		// update front bar size
		m_sliderFrontBar->setUIPosition(UIRect(m_sliderFrontBar_fullRect.left, m_sliderFrontBar_fullRect.top, m_sliderFrontBar_fullRect.left + pos.x + UIRect(m_sliderButtonHitbox->getUIPosition().getRect()).width() / 2, m_sliderFrontBar_fullRect.bottom));
		// set value box text
		m_valueBoxText->setText(std::to_wstring(m_value));
	}
}

int UISlider::getValue() const
{
	return m_value;
}

void UISlider::setRange(int min, int max)
{
	m_rangeMin = min;
	m_rangeMax = max;
	m_rangeMinText->setText(std::to_wstring(min));
	m_rangeMaxText->setText(std::to_wstring(max));
	setValue((max + min) / 2); // default in middle
}

bool UISlider::updateInteraction(float dt)
{
	bool updated = false;
	float2 relativeMousePos = UIComponent::getRelativeMousePosition();
	if (m_sliderButtonHitbox->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
		m_isDragging = true;
		m_dragMouseStartPos = relativeMousePos;
		m_dragSliderButtonPos = m_sliderButtonGroup->getTranslation();
	}
	if (m_isDragging) {
		// update handle position
		const float movementWidthLimit = UIRect(m_UIPosition.getRect()).width() - UIRect(m_sliderButtonHitbox->getUIPosition().getRect()).width();
		const float stepSize = movementWidthLimit / float(m_rangeMax - m_rangeMin);
		float newPos = Clamp<float>(m_dragSliderButtonPos.x + (relativeMousePos.x - m_dragMouseStartPos.x), 0, movementWidthLimit);
		newPos = round(newPos / stepSize) * stepSize;
		// update value
		m_value = (int)round(Map(newPos / movementWidthLimit, 0, 1, (float)m_rangeMin, (float)m_rangeMax));
		// set value box text
		m_valueBoxText->setText(std::to_wstring(m_value));
		// handle end drag
		if (IO::mouseReleased(IO::LEFT)) {
			m_isDragging = false;
			updated = true; // notify user of value update
		}
	}
	{ // move towards desired value
		float factor = (float)(m_value - m_rangeMin) / (m_rangeMax - m_rangeMin);
		// update handle position
		float2 pos = m_sliderButtonGroup->getTranslation();
		const float movementWidthLimit = UIRect(m_UIPosition.getRect()).width() - UIRect(m_sliderButtonHitbox->getUIPosition().getRect()).width();
		const float stepSize = movementWidthLimit / float(m_rangeMax - m_rangeMin);
		float desiredPosX = movementWidthLimit * factor;
		//float desiredPosX = Clamp<float>(movementWidthLimit * factor, 0, movementWidthLimit);
		desiredPosX = round(desiredPosX / stepSize) * stepSize;
		pos.x = SmoothInterpolate(pos.x, desiredPosX, 8.f, dt);
		m_sliderButtonGroup->setTranslation(pos);
		// update front bar size
		m_sliderFrontBar->setUIPosition(UIRect(m_sliderFrontBar_fullRect.left, m_sliderFrontBar_fullRect.top, m_sliderFrontBar_fullRect.left + pos.x + UIRect(m_sliderButtonHitbox->getUIPosition().getRect()).width() / 2, m_sliderFrontBar_fullRect.bottom));
	}

	return updated;
}

UISlider::UISlider(UIPosition position)
{
	setUIPosition(position);

	m_group = std::make_shared<UIGroup>();
	UIComponent::addChild(m_group);

	UIRect rect = m_UIPosition.getRect();
	float sliderHeight = 12.5f;
	UIRect sliderRect(rect.left, rect.center().y - sliderHeight / 2, rect.right, rect.center().y + sliderHeight / 2);
	float2 sliderButtonSize(46.f, 27.f);
	UIRect buttonRect(float2::Zero, sliderButtonSize, HorAlign::Left, VerAlign::Center);

	{ // number box
		const float numbSize = 50.f;
		UIRect numbRect = UIRect(float2::Zero, float2(numbSize), HorAlign::Right, VerAlign::Center).move(rect.left - 50.f, rect.center().y);
		{ // background
			std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(numbRect));
			node->setSolidFillColor(UIPalette::V2::FlipSelectorBackground);
			node->setRoundness(numbSize / 4);
			m_group->addChild(node);
		}
		{ // text
			std::shared_ptr<Text> node = std::make_shared<Text>(
				UIPosition(numbRect),
				UITextFormats::CreateFormat(L"Lilita One", numbSize * 0.5f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				L"");
			m_group->addChild(node);
			m_valueBoxText = node;
		}
	}
	{ // left text
		std::shared_ptr<Text> node = std::make_shared<Text>(
			UIPosition(UIRect(rect.left - 100, rect.top, rect.left, rect.bottom).move(-15.f, 0.f)),
			UITextFormats::CreateFormat(L"Lilita One", 20.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L"<Min>");
		node->setColor(Color(0x625465, 1.f));
		m_group->addChild(node);
		m_rangeMinText = node;
	}
	{ // slider
		{ // background
			std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(sliderRect));
			node->setSolidFillColor(UIPalette::V2::DarkPurple);
			node->setSolidOutline(UIPalette::V2::Purple, 4.f);
			node->setRoundness(3.f);
			m_group->addChild(node);
		}
		{ // front bar
			m_sliderFrontBar_fullRect = sliderRect;
			std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(m_sliderFrontBar_fullRect));
			node->getFillBrush().createLinearGradient(float2(sliderRect.left, 0.f), float2(sliderRect.right, 0.f), Color(0x124e89, 1.f), Color(0x0099db, 1.f));
			node->setRoundness(3.f);
			m_group->addChild(node);
			m_sliderFrontBar = node;
		}
		{ // button
			std::shared_ptr<UIGroup> buttonGroup = std::make_shared<UIGroup>();
			buttonGroup->setTranslation(sliderRect.edge(HorAlign::Left, VerAlign::Center));
			m_group->addChild(buttonGroup);
			std::shared_ptr<UIGroup> handleGroup = std::make_shared<UIGroup>();
			buttonGroup->addChild(handleGroup);
			m_sliderButtonGroup = handleGroup;
			float shadowOffset = 5.f;
			{ // shadow
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(buttonRect));
				node->setSolidFillColor(UIPalette::V2::DarkOrange);
				node->setRoundness(8.f);
				handleGroup->addChild(node);
				m_sliderButtonHitbox = node;
			}
			{ // front
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(buttonRect.inset(0, 0, 0, shadowOffset)));
				node->setSolidFillColor(UIPalette::V2::Orange);
				node->setRoundness(8.f);
				handleGroup->addChild(node);
			}
			{ // dots
				float2 dotSize(5.f, 12.5f);
				UIRect dotRect = UIRect(float2::Zero, dotSize, HorAlign::Center, VerAlign::Center).move(buttonRect.edge(HorAlign::Left, VerAlign::Center));
				{ // left
					std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(dotRect.move(buttonRect.width() / 2 - dotRect.width() - 5.f, -shadowOffset / 2)));
					node->setSolidFillColor(UIPalette::V2::LightOrange);
					node->setRoundness(dotRect.width() / 2);
					handleGroup->addChild(node);
				}
				{ // center
					std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(dotRect.move(buttonRect.width() / 2, -shadowOffset / 2)));
					node->setSolidFillColor(UIPalette::V2::LightOrange);
					node->setRoundness(dotRect.width() / 2);
					handleGroup->addChild(node);
				}
				{ // right
					std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(dotRect.move(buttonRect.width() / 2 + dotRect.width() + 5.f, -shadowOffset / 2)));
					node->setSolidFillColor(UIPalette::V2::LightOrange);
					node->setRoundness(dotRect.width() / 2);
					handleGroup->addChild(node);
				}
			}
		}
	}
	{ // right text
		std::shared_ptr<Text> node = std::make_shared<Text>(
			UIPosition(UIRect(rect.right, rect.top, rect.right + 100, rect.bottom).move(15.f, 0.f)),
			UITextFormats::CreateFormat(L"Lilita One", 20.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L"<Min>");
		node->setColor(Color(0x625465, 1.f));
		m_group->addChild(node);
		m_rangeMaxText = node;
	}

}
