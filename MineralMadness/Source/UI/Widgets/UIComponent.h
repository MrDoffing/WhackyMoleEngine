#pragma once
#include "..\..\Utility\Event\Events.h"

// We do not want this here, we want it in the pch.h file, but we currently do not have a working one
// For 2D rendering
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwrite.h>
// For smart pointers
#include <wrl.h>
// For keeping track of input
#include <Keyboard.h>
#include <Mouse.h>



// This is the starting class for all widgets used for the UI!
// It keeps track of the window size, mouse position and more. 
// It's purpose is the be the commmon ground between all widgets, preventing code repetition.
// If a new widget class had to be created it would have to be based on this class.


// TODO: 
// - How do we deal with creating all the factories?
// - Create events for everything UI related
// - Intigrate all UI events into the engine
class UIComponent : EventListener {
protected:
	// What we will render to
	// May or may not have to be moved based on binding everything to the engine
	Microsoft::WRL::ComPtr<ID2D1RenderTarget> m_renderTarget;

	// For creating or drawing widgets
	Microsoft::WRL::ComPtr<ID2D1Factory> m_2Dfactory;
	Microsoft::WRL::ComPtr<IDWriteFactory> m_textFactory;
	Microsoft::WRL::ComPtr<ID2D1GeometrySink> m_sink;
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush;

	// Window size and mouse coordinates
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
public:
	UIComponent() noexcept;
	virtual ~UIComponent();

	// In case of resulotion change modules need to be able to update
	virtual void update() = 0;
	virtual void render() = 0;
};

