#pragma once
#include "Events.h"
#include "Notification.h"

class NotificationHandler : public EventListener
{
private:

	const std::vector<std::wstring> m_notificationIcons = { 
		L"Info_icon.svg", 
		L"Warning_icon.svg", 
		L"Error_icon.svg" 
	};

	const float m_visibilityDuration = 5.0f;
	const float m_upperPadding = 25.0f;
	const float m_leftPadding = 25.0f;
	const float m_movementSpeed = 400.0f;

	std::vector<std::shared_ptr<Notification>> m_notifications;

	bool createNotification(const std::wstring& title, const std::wstring& message, NotificationEvent::NotificationType type);
	void onEvent(const Event* e) override;

	void updateMovement(double dt);

public:
	NotificationHandler();
	~NotificationHandler();

	void draw();
	void update(double dt);

	void imGuiWindow();
};

