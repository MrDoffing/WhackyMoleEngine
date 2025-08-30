#include "pch.h"
#include "NotificationHandler.h"
#include "Localization.h"



bool NotificationHandler::createNotification(const std::wstring& title, const std::wstring& message, NotificationEvent::NotificationType type)
{
	bool notificationCreated = false;

	std::wstring iconName = m_notificationIcons[(int)type];
	std::shared_ptr<Notification> notification = std::make_shared<Notification>(float2(-1000.0f, -1000.0f), title, message, iconName, m_visibilityDuration);

	if (notification == nullptr)
	{
		ErrorLogger::logError("Failed to create notification.");
		ErrorLogger::log("Notification title: " + wstr2str(title));
		ErrorLogger::log("Notification message: " + wstr2str(message));
	}
	else
	{
		notificationCreated = true;
		notification->setPosition(float2(m_leftPadding, - notification->getUIPosition().getHeight()));
		m_notifications.push_back(notification);
	}

	return notificationCreated;
}

void NotificationHandler::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (NotificationEvent::getEventID() == id)
	{
		const NotificationEvent* notificationEvent = static_cast<const NotificationEvent*>(e);
		createNotification(notificationEvent->title, notificationEvent->message, notificationEvent->type);
	}
	
}

void NotificationHandler::updateMovement(double dt)
{
	const int size = (int)m_notifications.size();
	float desiredPos = m_upperPadding;

	for (int i = size - 1; i >= 0; i--)
	{
		float yPos = m_notifications[i]->getUIPosition().getTopEdge();
		float step = m_movementSpeed * (float)dt;

		yPos += step;
		if (yPos > desiredPos)
		{
			yPos = desiredPos;
		}

		float xPos = m_notifications[i]->getUIPosition().getLeftEdge();
		xPos = Lerp(50.0f, m_leftPadding, m_notifications[i]->getOpacity());

		m_notifications[i]->setPosition(float2(xPos, yPos));

		desiredPos += m_upperPadding + m_notifications[i]->getUIPosition().getHeight();
	}
}



NotificationHandler::NotificationHandler()
{
	EventListener::attach<NotificationEvent>();
}

NotificationHandler::~NotificationHandler()
{
}



void NotificationHandler::draw()
{
	Graphics2D::BeginDraw();

	for (unsigned int i = 0; i < m_notifications.size(); i++)
	{
		m_notifications[i]->render();
	}

	Graphics2D::EndDraw();
}

void NotificationHandler::update(double dt)
{
	updateMovement(dt);

	for (unsigned int i = 0; i < m_notifications.size(); i++)
	{
		m_notifications[i]->update((float)dt);
		if (m_notifications[i]->isFinished())
		{
			m_notifications.erase(m_notifications.begin() + i);
			i--;
		}
	}

}

void NotificationHandler::imGuiWindow()
{
	static std::string title = "Hello";
	static std::string message = "How are you doing?";

	static NotificationEvent::NotificationType selectedType = NotificationEvent::NotificationType::Info;
	static std::wstring currentItem = m_notificationIcons[(int)NotificationEvent::NotificationType::Info];
	bool selected = false;

	if (ImGui::BeginCombo("Notification Icons", wstr2str(currentItem).c_str()))
	{
		for (unsigned int i = 0; i < 3; i++)
		{
			selected = (currentItem == m_notificationIcons[i]);
			if (ImGui::Selectable(wstr2str(m_notificationIcons[i]).c_str(), selected))
			{
				currentItem = m_notificationIcons[i];
				selectedType = (NotificationEvent::NotificationType)i;
			}
		}
		ImGui::EndCombo();
	}

	ImGui::InputText("Title", &title);
	ImGui::InputText("Message", &message);
	if (ImGui::Button("Send notification"))
	{
		NotificationEvent event;
		event.title = str2wstr(title);
		event.message = str2wstr(message);
		event.type = selectedType;
		event.dispatch();
	}

	ImGui::Text("");
	std::string numberOfNotifications = "Number of notifications: " + std::to_string(m_notifications.size());
	ImGui::Text(numberOfNotifications.c_str());
}
