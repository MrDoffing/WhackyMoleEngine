#include "pch.h"
#include "Controls.h"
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
	m_brush.Get()->SetColor(D2D1::ColorF(hexColor, opacity));
}

void UIComponent::setBrush(Color color)
{
	m_brush.Get()->SetColor(D2D1::ColorF(color.m_color, color.m_opacity));
}

void UIComponent::createHitBox()
{
	Graphics2DFactory::CreateRectangleGeometry(m_UIPosition.getRect(), m_transformedWidget.ReleaseAndGetAddressOf());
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

		if (m_isRootParent)
		{
			const DelegateResolutionEvent* v = static_cast<const DelegateResolutionEvent*>(e);

			// Keep relative position
			const float ratioHeight = (float)v->clientHeight / (float)v->prevClientHeight;
			const float ratioWidth = (float)v->clientWidth / (float)v->prevClientWidth;
			const float2 newTranslation = getTranslation() * float2(ratioWidth, ratioHeight);
			setTranslation(newTranslation);

			//The player can still control the UI scale in options if they want.
			if (m_dynamicScaling) {
				const float2 sizeReference = MINIMUM_SCREEN_SIZE_FOR_UI_SCALING;
				const float preScale = std::fmin(std::fmin((float)v->prevClientWidth / sizeReference.x, (float)v->prevClientHeight / sizeReference.y), 1.f);
				const float newScale = std::fmin(std::fmin((float)v->clientWidth / sizeReference.x, (float)v->clientHeight / sizeReference.y), 1.f);
				setScale(getScale() * newScale / preScale);
			}
			else {
				if ((float)v->clientHeight <= 720.f) {
					m_globalScale = 0.5f;
				}
				else if ((float)v->clientHeight <= 1080.f) {
					m_globalScale = 0.75f;
				}
				else if ((float)v->clientHeight <= 1600.f) {
					m_globalScale = 1.0f;
				}
				else if ((float)v->clientHeight <= 2160.f) {
					m_globalScale = 1.5f;
				}
				else {
					m_globalScale = 2.0f;
				}

				refreshUI();
			}

			createHitBox();
		}
	}
	else if (DelegateUIScaleEvent::getEventID() == id)
	{
		// Scale all widgets
		const DelegateUIScaleEvent* v = static_cast<const DelegateUIScaleEvent*>(e);
		m_customScale = v->percentage;
		refreshUI();
		createHitBox();
	}
}

// Creates a basic brush, color doesn't matter as it will be written over
UIComponent::UIComponent() noexcept
{
	EventListener::attach<DelegateResolutionEvent>();
	EventListener::attach<DelegateUIScaleEvent>();

	this->createBrush(0xffffff, 0.5f);
	this->m_globalScale = 1.0f;
}

void UIComponent::setDynamicScaling(bool dynamic)
{
	m_dynamicScaling = dynamic;
}

void UIComponent::setIsRootParent(bool parent)
{
	m_isRootParent = parent;
	if (parent) {
		const float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

		if (m_dynamicScaling) {
			const float2 sizeReference = MINIMUM_SCREEN_SIZE_FOR_UI_SCALING;
			const float preScale = 1.f;
			const float newScale = std::fmin(std::fmin((float)screenSize.x / sizeReference.x, (float)screenSize.y / sizeReference.y), 1.f);
			setScale(getScale() * newScale / preScale);
		}
		else {
			if (screenSize.y <= 720.f) {
				m_globalScale = 0.5f;
			}
			else if (screenSize.y <= 1080.f) {
				m_globalScale = 0.75f;
			}
			else if (screenSize.y <= 1600.f) {
				m_globalScale = 1.0f;
			}
			else if (screenSize.y <= 2160.f) {
				m_globalScale = 1.5f;
			}
			else {
				m_globalScale = 2.0f;
			}

			refreshUI();
		}

		//// Keep relative position
		//const float ratioHeight = (float)v->clientHeight / (float)v->prevClientHeight;
		//const float ratioWidth = (float)v->clientWidth / (float)v->prevClientWidth;
		//const float2 newTranslation = getTranslation() * float2(ratioWidth, ratioHeight);
		//setTranslation(newTranslation);

		// Handle scaling
		// UI will scale down when below default size.
		//const float2 sizeReference = MINIMUM_SCREEN_SIZE_FOR_UI_SCALING;
		//const float preScale = 1.f;
		//const float newScale = std::fmin(std::fmin((float)screenSize.x / sizeReference.x, (float)screenSize.y / sizeReference.y), 1.f);
		//setScale(getScale() * newScale / preScale);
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

void UIComponent::checkControllerSelection() {
	/*
	bool PauseMenu::settingsButtonPressed()
{
	if (Controls::usingGamePad() && m_selectedButton == 0)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_settingsButton->setGamepadDown(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_settingsButton->setGamepadDown(false);
			return true;
		}
		return false;
	}
	else
		return m_settingsButton->checkMouseClick();
}
	*/

	if (m_selectedNeighbour != nullptr)
	{
		m_selectedNeighbour->setControllerSelected(true);
		this->setControllerSelected(false);
		m_selectedNeighbour = nullptr;
	}

	if (isControllerSelected()) {
		if (GP::getInstance()->leftStickY() == 0.0f) {
			m_stickInUse = false;
		}
		if (Controls::controlReleased(Controls::LEFT) || (GP::getInstance()->leftStickX() < -0.5f && !m_stickInUse)) {
			if (getNeighbour(UINode::left) != nullptr) {
				m_stickInUse = true;
				m_selectedNeighbour = static_cast<UIComponent*>(getNeighbour(UINode::left).get());
			}
		}
		else if (Controls::controlPressed(Controls::RIGHT) || (GP::getInstance()->leftStickX() > 0.5f && !m_stickInUse)) {
			if (getNeighbour(UINode::right) != nullptr) {
				m_stickInUse = true;
				m_selectedNeighbour = static_cast<UIComponent*>(getNeighbour(UINode::right).get());
			}

		}
		else if (Controls::controlPressed(Controls::DOWN) || (GP::getInstance()->leftStickY() < -0.5f && !m_stickInUse)) {
			if (getNeighbour(UINode::down) != nullptr) {
				m_stickInUse = true;
				m_selectedNeighbour = static_cast<UIComponent*>(getNeighbour(UINode::down).get());
			}

		}
		else if (Controls::controlPressed(Controls::UP) || (GP::getInstance()->leftStickY() > 0.5f && !m_stickInUse)) {
			if (getNeighbour(UINode::up) != nullptr) {
				m_stickInUse = true;
				m_selectedNeighbour = static_cast<UIComponent*>(getNeighbour(UINode::up).get());
			}
		}
	}
}

void UIComponent::setControllerSelected(bool selected)
{
	m_controllerSelected = selected;
}

UIRect UIComponent::getBoundingRect() const
{
	UIRect boundingRect;
	const D2D1::Matrix3x2F objectMatrix = getMatrix();
	const UIRect rect = getUIPosition().getRect();
	const std::vector<float2> edges = {
		float2(rect.left, rect.top),
		float2(rect.right, rect.top),
		float2(rect.left, rect.bottom),
		float2(rect.right, rect.bottom)
	};
	for (size_t i = 0; i < edges.size(); i++)
	{
		float2 point = edges[i];
		D2D1_POINT_2F transformedPoint = objectMatrix.TransformPoint(D2D1::Point2F(point.x, point.y));
		point = float2(transformedPoint.x, transformedPoint.y);
		if (i == 0) {
			boundingRect.left = point.x;
			boundingRect.top = point.y;
			boundingRect.right = point.x;
			boundingRect.bottom = point.y;
		}
		else {
			boundingRect.left = min(boundingRect.left, point.x);
			boundingRect.top = min(boundingRect.top, point.y);
			boundingRect.right = max(boundingRect.right, point.x);
			boundingRect.bottom = max(boundingRect.bottom, point.y);
		}
	}
	return boundingRect;
}

UIRect UIComponent::calcBoundingRectOfChildren() const
{
	const std::vector<std::shared_ptr<UINode>>& children = getChildren();
	if (children.empty())
		return UIRect();
	UIRect boundingRect = static_cast<UIComponent*>(children[0].get())->getUIPosition().getRect();
	for (size_t i = 0; i < children.size(); i++)
	{
		const UIRect childBoundingRect = static_cast<UIComponent*>(children[i].get())->getBoundingRect();
		if (i == 0)
			boundingRect = childBoundingRect;
		else {
			boundingRect.left = min(boundingRect.left, childBoundingRect.left);
			boundingRect.top = min(boundingRect.top, childBoundingRect.top);
			boundingRect.right = max(boundingRect.right, childBoundingRect.right);
			boundingRect.bottom = max(boundingRect.bottom, childBoundingRect.bottom);
		}
	}
	return boundingRect;
}

float UIComponent::getGlobalScale() const
{
	return m_localScale * m_customScale * m_globalScale;
}

bool UIComponent::isControllerSelected() const
{
	return Controls::usingGamePad() && isVisible() && m_controllerSelected;
}

bool UIComponent::checkMouseIntersection()
{
	if (!isVisible())
		return false;

	D2D1_RECT_F rect = m_UIPosition.getRect();
	float2 relativeMP = UIComponent::getRelativeMousePosition();
	return relativeMP.x > rect.left
		&& relativeMP.x < rect.right
		&& relativeMP.y > rect.top
		&& relativeMP.y < rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

//Update UI position, base before matrixes are applied
void UIComponent::setUIPosition(UIPosition position)
{
	m_UIPosition = position;
	refreshUI();
	createHitBox();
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

void UIComponent::update(float dt)
{
	// update self
	_update(dt);
	// update children
	const std::vector<std::shared_ptr<UINode>>& nodes = UINode::getChildren();
	for (size_t i = 0; i < nodes.size(); i++)
	{
		UIComponent* component = static_cast<UIComponent*>(nodes[i].get());
		component->update(dt);
	}
}

UIPosition UIComponent::getUIPosition() const {
	return m_UIPosition;
}
