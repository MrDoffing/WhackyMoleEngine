#include "pch.h"
#include "Dynamite.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Physics.h"
#include "Scene.h"

void Dynamite::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		this->getPosition(),
		this->getRotation(),
		this->getScale(),
		m_currentColor);
}

void Dynamite::explode()
{
	m_ignited = false;
	m_detonationCountDown = 0.0;
	m_haveExploded = true;

	markForDeletion(); // delete object

	Scene* scene = SceneItem::getScene();

	float3 explosionPosition = getPosition();

	Scene::ExplodingLight expLight;
	expLight.m_expLight.setDiffuseColor(getColor() * 2.0f);
	expLight.m_expLight.setSpecularColor(float3(1.f, 1.f, 1.f));
	expLight.m_expLight.setPosition(explosionPosition);
	expLight.m_expLight.setRadius(5.f);
	scene->m_explodingLights.push_back(expLight);

	if (getOwner() == Client::getInstance()->getId())
	{
		scene->m_mc.destroySphere(explosionPosition, m_blastRadius);

		//Send the explosion to the server
		ExplosionData exp;
		exp.pos = explosionPosition;
		exp.radius = m_blastRadius;
		Client::getInstance()->addExplosion(exp);
	}

	// If player is within explosition raditus
	float bombDistance = DirectX::SimpleMath::Vector3::Distance(scene->m_player.getPosition(), explosionPosition);
	if (bombDistance <= m_blastRadius)
	{
		// Player takes damage based on how close they where to the bomb
		float damage = m_blastRadius - bombDistance;
		scene->m_player.takeDamage(damage * 50.0f);
	}

	Profiler::start("Check Minerals and bomb");
	//Check if any minerals are within blast radius
	const std::vector<std::shared_ptr<Mineral>>* minerals = scene->getGameObjects<Mineral>();
	for (int m = 0; m < minerals->size(); m++)
	{
		 bombDistance = DirectX::SimpleMath::Vector3::Distance(minerals->at(m)->getPosition(), explosionPosition);
		if (bombDistance <= m_blastRadius)
		{
			giveMineralToPlayer();
			minerals->at(m)->takeDamage(40);
			if (minerals->at(m)->getHealth() <= 0)
			{
				minerals->at(m)->markForDeletion();
			}
		}
	}
	Profiler::stop();
	

	float3 explosionDir;
	const std::vector<std::shared_ptr<Dynamite>>* dynamites = scene->getGameObjects<Dynamite>();
	for (size_t iDyn = 0; iDyn < dynamites->size(); iDyn++)
	{
		Dynamite* dynamite = dynamites->at(iDyn).get();
		if (dynamite == this || dynamite->isMarkedForDeletion())
			continue; // skip
		explosionDir = dynamite->getPosition() - getPosition();
		if (explosionDir.Length() <= m_blastRadius)
		{
			explosionDir.Normalize();
			dynamite->addForce(explosionDir * m_blastForce);
		}
	}
	m_explosionSoundID = AudioController::getInstance()->play("small_explosion");
	AudioController::getInstance()->scaleVolumeByDistance(m_explosionSoundID, bombDistance, 1.0f, 20.f);
}

DirectX::BoundingBox Dynamite::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Dynamite::update(double dt)
{
	if (isPhysicsActive())
	{
		Transformation::setPosition(getActorPosition());
		Transformation::setRotation(getActorRotation());
	}

	if (m_ignited)
	{
		float bombDistance = DirectX::SimpleMath::Vector3::Distance(SceneItem::getScene()->m_player.getPosition(), getPosition());
		AudioController::getInstance()->scaleVolumeByDistance(m_fuseSoundID, bombDistance, 1.0f, 5.f);
		m_detonationCountDown -= dt;

		if (m_flashingWarningColor)
		{
			m_curFlashTime += dt;

			if (m_curFlashTime >= m_flashTime)
			{
				m_currentColor = m_color;
				m_curFlashTime = 0.0f;
				m_flashingWarningColor = false;

				m_flashPoint /= 2.0f;
			}
		}
		else if (m_detonationTime != 0.0 && m_detonationCountDown / m_detonationTime <= m_flashPoint)
		{
			m_flashingWarningColor = true;
			m_currentColor = m_flashColor;
		}

		if (m_detonationCountDown <= 0.0)
			explode();
	}
}

void Dynamite::setColor(float3 c)
{
	m_color = c;
	m_currentColor = c;
}

float3 Dynamite::getColor() const
{
	return m_color;
}

void Dynamite::setOwner(int id)
{
	m_owner = id;
}

int Dynamite::getOwner() const
{
	return m_owner;
}

void Dynamite::igniteFuse(double detonationTime)
{
	m_detonationTime = detonationTime;
	m_detonationCountDown = detonationTime;
	m_ignited = true;
	m_fuseSoundID = AudioController::getInstance()->play("fuse");
}

bool Dynamite::haveExploded(Explosion& explosion)
{
	if (m_haveExploded)
	{
		explosion.position = getPosition();
		explosion.blastRadius = m_blastRadius;
		explosion.blastForce = m_blastForce;
	}

	return m_haveExploded;
}

physx::PxSweepBuffer Dynamite::hitscanSphere()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxSweepHit hitBuffer[50];
	physx::PxSweepBuffer sweepHit(hitBuffer, 50);
	physx::PxSphereGeometry sweepSphere(m_blastRadius);
	float3 pos = this->getPosition();
	float3 dir = this->getForward();

	physx::PxTransform startPos(physx::PxVec3(pos.x, pos.y, pos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = 0;
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit, physx::PxHitFlags(physx::PxHitFlag::ePOSITION));
	return sweepHit;
}

void Dynamite::checkForMinerals() //Not in use, buggy
{
	physx::PxSweepBuffer hitInfo = hitscanSphere();
	if (hitInfo.hasAnyHits())// If anything was hit
	{
		for (unsigned int i = 0; i < hitInfo.getNbTouches(); i++) //Go through all the hits
		{
			if(hitInfo.getTouch(i).flags & physx::PxHitFlag::ePOSITION)
			{ 
				auto* actor = hitInfo.getTouch(i).actor;
				if (actor != nullptr)
				{
					void* data = actor->userData;
					//std::string name = actor->getName();
					if (data != nullptr) //Get Name of actor for printing 
					{
						GameObject* temp = reinterpret_cast<GameObject*>(data);
						
							if (temp->getClassID() != -1)
							{
								if (temp->getClassID() == Identifier::GetClassID<Mineral>())
								{
									Mineral* tempMineral = (Mineral*)data; //Fetch the pointer to the mineral from userdata.

									if (!tempMineral->isMarkedForDeletion())
									{
										giveMineralToPlayer();
										tempMineral->takeDamage(40);
										if (tempMineral->getHealth() <= 0)
										{
											tempMineral->markForDeletion();
											//return;
										}
									}
								}
							}
					}
				}
			}
		}
	}

}

void Dynamite::giveMineralToPlayer()
{
	Scene* scene = SceneItem::getScene();
	int id = getOwner();

	if (id == Client::getInstance()->getId())
	{
		Client::getInstance()->addScore(1);
		//scene->m_player.addMinerals(1);
		std::cout << "Score";
	}
}

Dynamite::Dynamite(float blastForce, float blastRadius) : GameObject(Identifier::GetClassID<Dynamite>(), PhysicsType::Dynamic)
{
	attachSphere(float3(), float3(), 0.1f, float3(0.5f, 0.5f, 0.5f));
	setMass(10.0f);

	m_blastForce = blastForce;
	m_blastRadius = blastRadius;

	m_ignited = false;
	m_haveExploded = false;
	m_flashingWarningColor = false;
	m_detonationCountDown = 0.0;
	m_detonationTime = 0.0;
	m_flashPoint = 0.5f;
	m_flashTime = 0.15f;
	m_curFlashTime = 0.0f;

	m_modelName = "Bomb.fbx";

	m_color = float3(1);
	m_currentColor = m_color;
	m_flashColor = float3(1.0f, 0.25f, 0.25f);

	Taggable::attachTag(Tag::Tag_Pushable);
}



Dynamite::~Dynamite()
{
}
