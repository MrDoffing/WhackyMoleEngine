#include "pch.h"
#include "UIClipRegion.h"

void UIClipRegion::refreshUI()
{
}

void UIClipRegion::draw(const D2D1::Matrix3x2F& transform)
{
#if SHOW_LAYER_OUTLINE
	D2D1_RECT_F rect = m_UIPosition.getRect();
	this->setBrush(0xffffff, 1.f);
	Graphics2D::DrawRectangle(rect, m_brush.Get());
#endif
}

void UIClipRegion::render(const D2D1::Matrix3x2F& parent)
{
	if (!isVisible())
		return;

	// Calc transform
	D2D1::Matrix3x2F transform = UITransform::getMatrix() * parent;

	// Set transformation for the widget before drawing
	Graphics2D::SetTransform(transform);

	D2D1_RECT_F rect = m_UIPosition.getRect();
	Graphics2D::PushAxisAlignedClip(rect, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
	{ // Push Layer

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
	} // Pop Layer
	Graphics2D::PopAxisAlignedClip();
}

UIClipRegion::UIClipRegion(const UIPosition& position)
{
	setUIPosition(position);
}