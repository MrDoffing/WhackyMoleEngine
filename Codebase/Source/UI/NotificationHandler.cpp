#include "pch.h"
#include "NotificationHandler.h"
#include "Localization.h"



bool NotificationHandler::createNotification(const std::wstring& title, const std::wstring& message, NotificationEvent::NotificationType type)
{
	bool notificationCreated = false;

	std::shared_ptr<Notification> notification = std::make_shared<Notification>(
		GridPosition(
			float2(0.0f, -100.0f),
			float2(200.0f, 100.0f),
			HorAlign::Left, VerAlign::Top),
		title, message, m_visibilityDuration
	);

	if (notification == nullptr)
	{
		ErrorLogger::logError("Failed to create notification.");
		ErrorLogger::log("Notification title: " + wstr2str(title));
		ErrorLogger::log("Notification message: " + wstr2str(message));
	}
	else
	{
		notificationCreated = true;
		notification->setTimeVisiable(m_visibilityDuration);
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
	float desiredPos = m_padding;

	for (int i = size - 1; i >= 0; i--)
	{
		float yPos = m_notifications[i]->getAbsolutePositon().m_top;
		float step = m_movementSpeed * (float)dt;

		yPos += step;
		if (yPos > desiredPos)
		{
			yPos = desiredPos;
		}

		float xPos = m_notifications[i]->getAbsolutePositon().m_left;
		xPos = Lerp(50.0f, 0.0f, m_notifications[i]->getOpacity());

		m_notifications[i]->setGridPosition(
			GridPosition(
				float2(xPos, yPos),
				float2(200.0f, 100.0f),
				HorAlign::Left, VerAlign::Top)
		);

		desiredPos += m_padding + 100.0f;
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
		m_notifications[i]->updateTimeVisiable((float)dt);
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

	/*
	static std::string currentItem = m_selectedPowerupName;
	bool selected = false;

	if (ImGui::BeginCombo("Powerups", currentItem.c_str()))
	{
		for (unsigned int i = 0; i < ; i++)
		{
			selected = (currentItem == powerupNames[i]);
			if (ImGui::Selectable(powerupNames[i].c_str(), selected))
			{
				currentItem = powerupNames[i];
				m_selectedPowerupName = powerupNames[i];
				m_selectedPowerupType = (PowerupType)i;
			}
		}
		ImGui::EndCombo();
	}*/

	ImGui::InputText("Title", &title);
	ImGui::InputText("Message", &message);
	if (ImGui::Button("Send notification"))
	{
		NotificationEvent event;
		event.title = str2wstr(title);
		event.message = str2wstr(message);
		event.type = NotificationEvent::NotificationType::Info;
		event.dispatch();
	}

	ImGui::Text("");
	std::string numberOfNotifications = "Number of notifications: " + std::to_string(m_notifications.size());
	ImGui::Text(numberOfNotifications.c_str());
}
