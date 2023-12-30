#include "pch.h"
#include "Dynamite.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Physics.h"
#include "Scene.h"
#include "MineralDrop.h"
#include "GamePadHandler.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "Worm.h"
#include "DecorationObject.h"

void Dynamite::setDynamiteNetworkId(NetworkID id)
{
	m_dynamiteNetworkId = id;
}

void Dynamite::setHeld(bool held)
{
	m_held = held;
}

NetworkID Dynamite::getDynamiteNetworkId()
{
	return m_dynamiteNetworkId;
}

Dynamite::Dynamite(float blastForce, float blastRadius, int blastDamage) : GameObject(Identifier::GetClassID<Dynamite>(), PhysicsType::Dynamic)
{
	m_blastForce = blastForce;
	m_blastRadius = blastRadius;
	m_blastDamage = blastDamage;

	m_explosionParticles = nullptr;

	m_ignited = false;
	m_haveExploded = false;
	m_held = false;
	m_flashingWarningColor = false;
	m_detonationCountDown = 0.0;
	m_detonationTime = 0.0;
	m_flashPoint = 0.5f;
	m_flashTime = 0.15f;
	m_curFlashTime = 0.0f;

	m_modelName = "Bomb.fbx";
	m_fuse.load("Bomb_fuse.fbx");
	m_fuse.setPosition(m_fuseOffset);

	m_explosionSound.createSound("small_explosion");
	m_explosionSound.setOcclusionMuffle(0.5f, 0.5f);
	m_fuseSound.createSound("fuse");
	m_fuseSound.setVolume(0.25f);
	m_explosionSound.setSoundAttenuation(negativeExponentialAttenuation, 0.0f, 0.0f, true, 1.0f, 0.0f, 1.0f, 15.0f);
	m_fuseSound.setSoundAttenuation(exponentialAttenuation, 0.57f, 1.0f, true, 1.0f, 0.0f, 0.0f, 15.0f);

	m_color = float3(1);
	m_currentColor = m_color;
	m_flashColor = float3(1.0f, 0.25f, 0.25f);

	setScale(float3(m_scale));

	Taggable::attachTag(Tag::Tag_Pushable);
}

Dynamite::~Dynamite()
{
	if (m_explosionParticles.get())
		m_explosionParticles->markForDeletion();

	if (m_fuseParticles.get()) {
		m_fuseParticles->setEmitingState(false); // stop emitting
		m_fuseParticles->markForDeletion();
	}

	if (m_dynamiteNetworkId != 0)
		Client::getInstance()->freeNetworkId(m_dynamiteNetworkId);
}

void Dynamite::lerpToPos(float3 pos)
{
	m_targetPos = pos;
}

void Dynamite::jumpToPos(float3 pos)
{
	m_targetPos = pos;
	this->setPosition(pos);
}

void Dynamite::setMeshName(std::string name)
{
	m_modelName = name;
}

void Dynamite::setParticleName(std::string name)
{
	m_particleName = name;
}

void Dynamite::setBlastRadius(float blastRadius)
{
	m_blastRadius = blastRadius;
}

void Dynamite::setBlastForce(float blastForce)
{
	m_blastForce = blastForce;
}

void Dynamite::setBlastDamage(int blastDamage)
{
	m_blastDamage = (int)blastDamage;
}

float Dynamite::getBlastRadius() const
{
	return m_blastRadius;
}

float Dynamite::getBlastForce() const
{
	return m_blastForce;
}

int Dynamite::getBlastDamage() const
{
	return m_blastDamage;
}

void Dynamite::InitPhysics()
{
	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), m_scale * 0.1f, material, false, true, filterData, queryFilterData);
	setMass(100);
}

void Dynamite::setExplosionParticles()
{
	if (m_explosionParticles == nullptr)
	{
		m_explosionParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_explosionParticles->loadPreset(m_particleName);
	}
	m_explosionParticles->setPosition(getPosition());
	m_explosionParticles->burst();
}

void Dynamite::_draw(const float4x4& matrix)
{
	Graphics::getInstance()->debugDraw_model(
		m_modelName,
		matrix,
		m_currentColor);

	m_fuse.draw(matrix);

	//{ // DEBUG draw expected path
	//	physx::PxVec3 ph_velocity = static_cast<physx::PxRigidDynamic*>(getActor())->getLinearVelocity();
	//	float3 velocity(ph_velocity.x, ph_velocity.y, ph_velocity.z);
	//	float mass = static_cast<physx::PxRigidDynamic*>(getActor())->getMass();
	//	float3 simPoses[60 * 3];
	//	float dt = 1.f / 60.f;
	//	float time = 0.f;
	//	for (size_t i = 0; i < 60 * 3; i++) {
	//		simPoses[i] = getPosition() + velocity * time + float3(0, -9.82f, 0) * (time * time) / 2.f;
	//		time += dt;
	//	}
	//	for (size_t i = 0; i < 60 * 3 - 1; i++)
	//		Graphics::getInstance()->debugDraw_line(simPoses[i], simPoses[i + 1], float3(1, 1, 1));
	//}
}

float Dynamite::getExplosionDamageByDistance(float distanceToExplosion) const
{
	float radius_inner = m_blastRadius * 0.5f;
	float radius_middle = m_blastRadius * 0.75f;
	float radius_outer = m_blastRadius * 1.f;
	float damage = 0;
	if (distanceToExplosion < radius_inner)
		damage = m_blastDamage * m_blastDamage_fatal;
	else if (distanceToExplosion < radius_middle)
		damage = m_blastDamage * m_blastDamage_heavy;
	else if (distanceToExplosion < radius_outer)
		damage = m_blastDamage * m_blastDamage_light;
	return damage;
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

	if (m_owner == Client::getInstance()->getClientId())
	{
		scene->m_mc->damageSphere(explosionPosition, m_blastRadius, 0.5f);

		//Send the explosion to the server
		NetShared::Explosion exp;
		exp.position = explosionPosition;
		exp.radius = m_blastRadius;
		Client::getInstance()->addExplosion(exp);

		// damage worms
		const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
		for (size_t i = 0; i < worms.size(); i++)
			worms[i]->damageSphere(explosionPosition, m_blastRadius, (float)m_blastDamage, Client::getInstance()->getClientId());
	}

	// wake up mineral shards
	const std::vector<std::shared_ptr<MineralShard>>& shards = *scene->getGameObjects<MineralShard>();
	for (size_t i = 0; i < shards.size(); i++)
	{
		float3 toShard = shards[i]->getPosition() - explosionPosition;
		float distance = toShard.Length();
		toShard.Normalize();
		if (distance < m_blastRadius * 2.f) {
			shards[i]->wakeUp();
			//shards[i]->setVelocity(toShard * 1.f);
		}
	}

	// If player is within explosion radius
	float bombDistanceToPlayer = DirectX::SimpleMath::Vector3::Distance(scene->m_player.getCenterPosition(), explosionPosition);
	GP::getInstance()->startBombVibration(bombDistanceToPlayer);
	if (bombDistanceToPlayer <= m_blastRadius)
	{
		// Player takes damage based on how close they where to the bomb
		float damage = getExplosionDamageByDistance(bombDistanceToPlayer);
		scene->m_player.dealDamage(damage, m_owner, NetShared::DamageType::Dynamite);
		Graphics::getInstance()->getCamera(0).shake(0.1f, 0.3f);
	}
	//Check if any minerals are within blast radius
	float mineralExplosionErrorPadding = 0.02f + 0.1f; // reduces range of explosion to reduce issues regarding mineralshards spawning outside of terrain
	if (m_owner == Client::getInstance()->getClientId())
	{
		Profiler::start("Check Minerals and bomb");
		const std::vector<std::shared_ptr<Mineral>>* minerals = scene->getGameObjects<Mineral>();
		for (int m = 0; m < minerals->size(); m++)
		{
			float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(minerals->at(m)->getPosition(), explosionPosition);
			if (bombDistanceToMineral <= m_blastRadius - mineralExplosionErrorPadding)
			{
				//giveMineralToPlayer(3);

				//int nrMinerals = (int)ceil(minerals->at(m)->getHealth() / 10.0f);
				//Client::getInstance()->createDrop(minerals->at(m)->getPosition(), nrMinerals);
				//minerals->at(m)->takeDamage(40);

				int nrMinerals = minerals->at(m)->getRemainingShards();
				minerals->at(m)->spawnShards(min(nrMinerals, 5));
				//Client::getInstance()->createDrop(minerals->at(m)->getPosition(), nrMinerals); // TODO: replace to spawn mineral shards
				//minerals->at(m)->takeDamage((int)ceil(minerals->at(m)->getHealth())); // kill
				minerals->at(m)->takeDamage(50); // kill
			}
		}
		Profiler::stop();

		Profiler::start("Check powerup boxes");
		const std::vector<std::shared_ptr<PowerupBox>>* powerupBoxes = scene->getGameObjects<PowerupBox>();
		for (int m = 0; m < powerupBoxes->size(); m++)
		{
			float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(powerupBoxes->at(m)->getPosition(), explosionPosition);
			if (bombDistanceToMineral <= m_blastRadius)
			{
				//powerupBoxes->at(m)->takeDamage(m_blastDamage);

				NetworkPowerupBox box;
				box.networkId = powerupBoxes->at(m)->getNetworkId();
				box.dmg = 50; // hardcoded damage
				box.position = powerupBoxes->at(m)->getCenterPosition();
				box.type = powerupBoxes->at(m)->getPowerupType();

				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::DamagePowerupBox, box);
			}
		}
		Profiler::stop();
	}

	Profiler::start("Check decor objects");
	const std::vector<std::shared_ptr<DecorationObject>>* decor = scene->getGameObjects<DecorationObject>();
	for (int m = 0; m < decor->size(); m++)
	{
		float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(decor->at(m)->getPosition(), explosionPosition);
		if (bombDistanceToMineral <= m_blastRadius)
		{
			decor->at(m)->takeDamage(true);
		}
	}
	Profiler::stop();

	{ // Check for bot players
		const std::vector<std::shared_ptr<BotPlayer>>* botPlayers = getScene()->getGameObjects<BotPlayer>();
		for (size_t i = 0; i < botPlayers->size(); i++)
		{
			std::shared_ptr<BotPlayer> bot = botPlayers->at(i);
			// Player takes damage based on how close they where to the bomb
			float distToExplosion = (bot->getBodyPosition() - explosionPosition).Length();
			float damage = getExplosionDamageByDistance(distToExplosion);
			bot->dealDamage(damage, m_owner, NetShared::DamageType::Dynamite);
		}
	}

	float3 explosionDir;
	const std::vector<std::shared_ptr<Dynamite>>* dynamites = scene->getGameObjects<Dynamite>();
	for (size_t iDyn = 0; iDyn < dynamites->size(); iDyn++)
	{
		Dynamite* dynamite = dynamites->at(iDyn).get();
		if (dynamite == this || dynamite->isMarkedForDeletion() || dynamite->getOwner() != m_owner)
			continue; // skip
		explosionDir = dynamite->getPosition() - getPosition();
		if (explosionDir.Length() <= m_blastRadius)
		{
			explosionDir.Normalize();
			dynamite->addForce(explosionDir * m_blastForce);
		}
	}

	m_fuseSound.pause();
	m_explosionSound.setPosition(getPosition());
	m_explosionSound.play();

	setExplosionParticles();
}

DirectX::BoundingBox Dynamite::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Dynamite::update(double dt)
{
	if (m_owner == Client::getInstance()->getClientId())
	{
		if (isPhysicsActive())
		{
			Transformation::setPosition(getActorPosition());
			Transformation::setRotation(getActorRotation());
		}
	}
	else
	{
		float travelSpeed = 30.0f;
		float3 travelDir = m_targetPos - getPosition();
		float dist = travelDir.Length();
		travelDir.Normalize();
		if (dist < 5)
			setPosition(getPosition() + travelDir * dist * travelSpeed * (float)dt);
		else
			setPosition(m_targetPos);
	}

	if (m_ignited)
	{
		m_fuseSound.setPosition(getPosition());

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

			if (m_held)
				GP::getInstance()->startBombFuseVibration();
		}

		if (m_detonationCountDown <= 0.0)
			explode();

		// fuse updating
		float lerpFactor = 1.f - (float)m_detonationCountDown / (float)m_detonationTime;
		m_fuse.setPosition(Lerp(m_fuseOffset, m_fuseOffset2, lerpFactor));
		m_fuse.setRotation(Lerp(DirectX::SimpleMath::Quaternion(), m_fuseRotOffset, lerpFactor));

		// fuse particles
		if (m_fuseParticles.get()) {
			float4x4 fuseTipMatrix = float4x4::CreateScale(0.02f) * float4x4::CreateTranslation(m_fuseTipOffset) * m_fuse.getMatrix() * getMatrix();
			float3 fuseTipPosition = float3::Transform(float3::Zero, fuseTipMatrix);
			float3 fuseTipNormal = float3::TransformNormal(float3(1, 0, 0), fuseTipMatrix.Transpose().Invert());
			fuseTipNormal.Normalize();
			m_fuseParticles->setPosition(fuseTipPosition);
			m_fuseParticles->lookTo(fuseTipNormal);
		}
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

void Dynamite::setOwner(ClientID id)
{
	m_owner = id;
}

ClientID Dynamite::getOwner() const
{
	return m_owner;
}

float Dynamite::getDetonationTime()
{
	return (float)m_detonationTime;
}

void Dynamite::igniteFuse(double detonationTime)
{
	m_detonationTime = detonationTime;
	m_detonationCountDown = detonationTime;
	m_ignited = true;

	m_fuseSound.play();

	m_fuseParticles = getScene()->createGameObject<ParticleSystem>();
	m_fuseParticles->loadPreset("bombFuse");
}

float Dynamite::getFuseTimer() const
{
	return (float)m_detonationCountDown;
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

bool Dynamite::haveExploded() const
{
	return m_haveExploded;
}

void Dynamite::giveMineralToPlayer(int amount)
{
	Scene* scene = SceneItem::getScene();
	ClientID id = getOwner();

	if (id == Client::getInstance()->getClientId())
	{
		Client::getInstance()->addScore(amount);
	}
}


