#pragma once
#include "TypedEvent.h"

// This header file is where all UI related events will be stored.
// Examples include: UI button clicks and forwarding of information to the UI.
// As we will have quite few UI states, it improves readability keeping them away from other events.
// input events are NOT part of UI events, they are instead grouped up in "InputEvents.h",
// As they can apply to quite few things outside of UI, even if the UI will use them.

// At the moment this class will not be used, since the UI is not finished.
// But it will be used at a later stage.

struct Delegate2DFactoryEvent : TypedEvent<Delegate2DFactoryEvent>
{
	Microsoft::WRL::ComPtr<ID2D1Factory> m_2Dfactory;
};

struct Delegate2DRenderTargetEvent : TypedEvent<Delegate2DRenderTargetEvent>
{
	Microsoft::WRL::ComPtr<ID2D1RenderTarget> m_2DrenderTarget;
};

struct DelegateTextFactoryEvent : TypedEvent<DelegateTextFactoryEvent>
{
	Microsoft::WRL::ComPtr<IDWriteFactory> m_textFactory;
};