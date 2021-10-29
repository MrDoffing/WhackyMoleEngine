#include "pch.h"
#include "DepositStation.h"
#include "Events.h"
#include "Graphics.h"
#include "Controls.h"
#include "Scene.h"
#include "MeshRepository.h"

void DepositStation::initSpotLights()
{
	float3 offsetPos[] = { float3(-0.11f, 0.555f, 0.f) ,float3(0.11f, 0.555f, 0.f) };
	float3 offsetDir[] = { float3(-1.f,1.f,0.f), float3(1.f,1.f,0.f) };

	for (size_t i = 0; i < 2; i++)
	{
		float3 pos = float3::Transform(offsetPos[i], getMatrix());
		float3 dir = float3::TransformNormal(offsetDir[i], getRotationMatrix());

		m_spotLight[i] = Spotlight(pos, dir, 5, DirectX::XM_PI / 5, 10, float3(1.f), float3(1.f));
	}
}

void DepositStation::sendIneractUIEvent()
{
	PlayerNearDepositStationEvent event;
	event.nearby = m_withinDistance;
	event.dispatch();
}

void DepositStation::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_model,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		m_color
	);
	m_spotLight[0].draw();
	m_spotLight[1].draw();
}

DepositStation::DepositStation(float3 position) : GameObject(Identifier::GetClassID<DepositStation>(), PhysicsType::Static)
{
	m_withinDistance = false;
	m_model = "Bank.fbx";
	m_color = float3(0.49f, 0.44f, 0.54f);

	m_storedMinerals = 0;
	m_stationRadius = 1.0f;
	this->setPosition(position);
	initSpotLights();
	attachBox(float3(0.0f, 0.14f, 0.0f), float3(), float3(0.15f, 0.17f, 0.15f), float3(0.5f, 0.5f, 0.1f));
}

DirectX::BoundingBox DepositStation::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void DepositStation::update(double dt)
{
	// Once game object has been improved with physics then we will update here to make sure that the deposit stations have gravity!

	// Calculate distance from player to deposit
	float depositDistance = DirectX::SimpleMath::Vector3::Distance(SceneItem::getScene()->m_player.getPosition(), this->getPosition());
	if (depositDistance <= m_stationRadius)
	{
		// If player is within range send out UI event
		if (!m_withinDistance)
		{
			m_withinDistance = true;
			this->sendIneractUIEvent();
		}

		// If player presses interact and has minerals, store minerals
		if (Controls::controlPressed(Controls::INTERACT))
		{
			if (Client::getInstance()->getMyScoreInventory() > 0)
			{
				//this->storeMinerals(SceneItem::getScene()->m_player.getMinerals()); //Kan vara kul att ha kvar i framtiden
				//SceneItem::getScene()->m_player.setMinerals(0);
				Client::getInstance()->depositMinerals();
				AudioController::getInstance()->play("deposit");
			}
			else
			{
				// Player could not deposit
				AudioController::getInstance()->play("deposit_denied");
			}
		}
	}
	else
	{
		if (m_withinDistance)
		{
			m_withinDistance = false;
			sendIneractUIEvent();
		}
	}
}

int DepositStation::getMineralAmount() const
{
	return m_storedMinerals;
}

void DepositStation::storeMinerals(int amount)
{
	m_storedMinerals = m_storedMinerals + amount;
}
