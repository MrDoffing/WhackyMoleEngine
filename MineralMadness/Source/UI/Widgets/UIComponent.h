#pragma once
#include "Events.h"
#include "ErrorLogger.h"
#include "graphics.h"


// This is the starting class for all widgets used for the UI.
// It keeps track of the window size, mouse position and the tools needed to draw UI.
// It's purpose is the be the commmon ground between all widgets, preventing code repetition.
// If a new widget class had to be created it would have to be based on this class.
class UIComponent : EventListener 
{
protected:
	// Widget drawing tools and canvas/rendertarget it will draw on
	Microsoft::WRL::ComPtr<ID2D1RenderTarget> m_renderTarget;
	Microsoft::WRL::ComPtr<ID2D1Factory> m_2Dfactory;
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush;

	// General information all UI components will need
	UINT m_windowWidth;
	UINT m_windowHeight;
	UINT m_mouseX;
	UINT m_mouseY;

	// For setting and editing the color of the created objects
	void createBrush(UINT32 hexColor, float opacity);
	void updateBrush(UINT32 hexColor, float opacity);

	// Mandatory render functions as requried by direct2D
	void beginFrame();
	void endFrame();
	void getGraphicsResources();
	void onEvent(const Event* e) override;
public:
	UIComponent() noexcept;
	virtual ~UIComponent() = default;

	// In case of resulotion change modules need to be able to update
	virtual void update() = 0;
	virtual void render() = 0;
};

