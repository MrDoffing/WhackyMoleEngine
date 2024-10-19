#include "pch.h"
#include "BoomerangPickaxe.h"
#include "scene.h"
#include "Color.h"

#include "DecorationObject.h"
#include "Worm.h"

void BoomerangPickaxe::_draw(const float4x4& matrix)
{
	float3 outlineColor = (isHost() ? float3(1, 1, 1) * 0.5f : m_color);

	m_mesh.draw(matrix);
	m_mesh.renderOutline(true);
	m_mesh.getOutline()->setThickness(0.005f);
	m_mesh.getOutline()->hideBehindDepth(true);
	m_mesh.getOutline()->setColor(outlineColor);

	if (m_linesParticles.size() > 0) {
		for (size_t i = 0; i < m_linesParticles.size() - 1; i++)
		{
			Graphics::getInstance()->debugDraw_line(m_linesParticles[i].position, m_linesParticles[i + 1].position, outlineColor);
		}
		if (m_linesParticles.size() > 0) {
			Graphics::getInstance()->debugDraw_line(m_linesParticles.back().position, getPickHeadPos(), outlineColor);
		}
	}
}

void BoomerangPickaxe::checkCollision(float3 movement)
{
	bool anyHit = false;

	float movDistance = movement.Length();

	{ // Terrain Collision
		float3 intersectionPos, intersectionDir;
		float rayDist = movDistance + 0.01f;
		if (getScene()->m_mc->raycast(getPosition(), m_direction, rayDist, intersectionPos, intersectionDir)) {
			destroySphere(intersectionPos, m_destructionRadius);
			anyHit = true;
		}
	}
	{ // Worm collision
		float3 pos = getPosition();
		float3 dir = m_direction;

		Scene* scene = SceneItem::getScene();
		const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
		for (size_t i = 0; i < worms.size(); i++)
		{
			float distance = movDistance; // pickaxe range
			float3 iPos, iNorm;
			anyHit |= worms[i]->damageRay(pos, dir, distance, iPos, iNorm, m_damageOnHit, Client::getInstance()->getClientId());
		}
	}
	if (anyHit == true)
		onReturn();
}

void BoomerangPickaxe::destroySphere(float3 position, float radius)
{
	if (!SceneItem::isLinked())
		return;
	Scene* scene = SceneItem::getScene();

	// play sound
	m_sound_hit.setPosition(position);
	m_sound_hit.play();

	// particles
	float3 sampledColor = getScene()->m_mc->sampleTerrainColor(position);
	float3 terrainHSV = rgb2hsv(sampledColor);
	if (m_diggingParticles->getCacheCount() > 0) {
		std::vector<float3>& particleColors = m_diggingParticles->getCache(0)->getDescription().colors;
		particleColors.clear();
		particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1)));
		particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1.2f)));
		particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 0.8f)));
	}
	m_diggingParticles->setPosition(position);
	m_diggingParticles->burst();

	// Destroy the terrain
	std::array<float, (UINT8)VoxelSubType::LENGTH> destruction = { 0 };
	scene->m_mc->damageSphere(position, radius, 0.5f, destruction);
	if (isHost()) {
		float3 voxelSize = scene->m_mc->getVoxelSize();
		float voxelVolume = voxelSize.x * voxelSize.y * voxelSize.z;
		float mineralVolumeDestruction = voxelVolume * destruction[(UINT8)VoxelSubType::Mineral] / 255.f;
		float mineralUnits = mineralVolumeDestruction * MINERALS_PER_VOLUME_UNIT;
		int mineralValue = (int)round(mineralUnits);
		if (mineralValue > 0) {
			// Spawn Shards
			int shardsToSpawn = mineralValue;
			for (size_t i = 0; i < shardsToSpawn; i++)
			{
				// spawn mineral shard
				Transformation shardTransform;
				float spawnRadius = max(radius - 0.5f, 0.f);
				shardTransform.setPosition(position + Normalize(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1))) * spawnRadius);
				shardTransform.lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
				shardTransform.setScale(float3(1.f) * 1.5f);
				std::shared_ptr<GameObject> object = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Shard, shardTransform.getPosition(), shardTransform.getRotation(), shardTransform.getScale());
				MineralShard* shardPtr = static_cast<MineralShard*>(object.get());
				float3 color = Mineral::s_mineralColors[rand() % Mineral::s_mineralColors.size()];
				std::string particleMeshName = Mineral::s_mineralParticles[rand() % Mineral::s_mineralParticles.size()];
				shardPtr->init(particleMeshName, color);
				float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
				force.Normalize();
				force *= 2.f;
				shardPtr->addForce(force);
			}
		}
	}

	// wake up mineral shards
	const std::vector<std::shared_ptr<MineralShard>>& shards = *scene->getGameObjects<MineralShard>();
	for (size_t i = 0; i < shards.size(); i++)
	{
		float3 toShard = shards[i]->getPosition() - position;
		float distance = toShard.Length();
		toShard.Normalize();
		if (distance < radius + 0.5f) {
			shards[i]->wakeUp();
		}
	}

	// Destroy decor items
	if (isHost()) {
		const std::vector<std::shared_ptr<DecorationObject>>* decor = scene->getGameObjects<DecorationObject>();
		for (int m = 0; m < decor->size(); m++)
		{
			float dist = DirectX::SimpleMath::Vector3::Distance(decor->at(m)->getPosition(), position);
			if (dist <= radius)
			{
				decor->at(m)->takeDamage(true);
			}
		}
	}

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Destroy, ClientToServer::Clients);
		msg << position << radius;
		msg.send();
	}
}

void BoomerangPickaxe::onReturn()
{
	m_isReturning = true;

	Transformation tt;
	tt.lookTo(-m_direction);
	float3 forward = tt.getForward();
	float3 right = tt.getRight();
	tt.rotateByAxis(right, DegreeToRadian(35.f));
	tt.rotateByAxis(forward, RandomFloat(0, 1) * DirectX::XM_2PI);
	m_returnDirection = tt.getForward();

	float distToSource = (getSourcePosition() - getPosition()).Length();
	m_returnDist = distToSource;

	m_rotZ = RandomFloat(0, 1) * DirectX::XM_2PI;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Return, ClientToServer::Clients);
		msg << m_returnDirection;
		msg.send();
	}
}

void BoomerangPickaxe::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	if (msgType == Message::Init) {
		float3 pos, dir;
		float3 color;
		ClientID ownerId;
		message >> pos >> dir >> color >> ownerId;
		init(pos, dir, color, ownerId);
	}
	else if (msgType == Message::Return) {
		float3 returnDir;
		message >> returnDir;
		onReturn();
		m_returnDirection = returnDir; // overwrite return dir. Better visuals consistency between clients.
	}
	else if (msgType == Message::Destroy) {
		float3 pos;
		float radius;
		message >> pos >> radius;
		destroySphere(pos, radius);
	}
}

void BoomerangPickaxe::_update(double dt)
{
	NetworkObjectIdentifier::collectMessages();

	float distToSource = (getSourcePosition() - getPosition()).Length();
	float speed = (m_isReturning ? m_speedReturn : m_speedThrow);
	float movDistance = (float)dt * speed;
	float3 movement = m_direction * movDistance;
	if (!m_isReturning) {
		if (isHost()) {
			checkCollision(movement);
		}
	}
	else {
		float3 desiredDir = Normalize(getSourcePosition() - getPosition());
		float f = Clamp<float>(1.f - distToSource / m_returnDist, 0, 1);
		float f2 = pow(f, 1.f / 4.f);
		m_direction = Normalize(Lerp<float3>(m_returnDirection, desiredDir, f2));
		if (distToSource < 0.1f) {
			markForDeletion();
		}
	}
	if (distToSource > 10.f) {
		markForDeletion();
	}
	move(movement);

	// spin mesh
	m_mesh.rotateByAxis(float3(1, 0, 0), (float)dt * m_spinSpeed);
	lookTo(m_direction);
	rotateByAxis(getForward(), m_rotZ);

	// line particles
	m_spawnTimer += (float)dt;
	if (m_spawnTimer > 1.f / m_lineSpawnRate) {
		m_spawnTimer = fmod(m_spawnTimer, 1.f / m_lineSpawnRate);
		//m_spawnTimer -= 1.f / m_lineSpawnRate;
		float3 pos = getPickHeadPos();
		m_linesParticles.push_back({ pos, m_lineLifetime });
	}
	for (int i = (int)m_linesParticles.size() - 1; i >= 0; i--)
	{
		m_linesParticles[i].lifetime -= (float)dt;
		if (m_linesParticles[i].lifetime <= 0.f) {
			m_linesParticles.erase(m_linesParticles.begin() + i);
		}
	}
}

DirectX::BoundingBox BoomerangPickaxe::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void BoomerangPickaxe::onInitilization()
{
	m_diggingParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_diggingParticles->loadPreset("digging");

	m_sound_hit.setSound("hitRock");
	m_sound_hitmarker.setSound("hitmarker");
	m_sound_throw.setSound("boomerangThrow");
}

void BoomerangPickaxe::init(float3 pos, float3 dir, float3 color, ClientID ownerId)
{
	dir.Normalize();
	setPosition(pos);
	m_direction = dir;
	m_color = color;
	m_clientId = ownerId;

	// find owner object
	const std::vector<ECS_Entity*>& entities = getScene()->getECSEntitiesWithComponent<I_Player>();
	auto entityIter = std::find_if(entities.begin(), entities.end(), [=](ECS_Entity* entity) { return entity->getComponent<I_Player>()->getClientId() == ownerId; });
	if (entityIter != entities.end())
		m_source = (*entityIter._Ptr)->getComponent<I_Player>()->getGameObject();

	// reserve particle lines
	size_t cap = (int)ceil(m_lineSpawnRate * m_lineLifetime);
	m_linesParticles.reserve(cap);

	m_sound_throw.setPosition(getPosition());
	m_sound_throw.play();

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Init, ClientToServer::Clients);
		msg << pos << dir << color << ownerId;
		msg.send();
	}
}

BoomerangPickaxe::BoomerangPickaxe() : GameObject(Identifier::GetClassID<BoomerangPickaxe>(), PhysicsType::Dynamic)
{
	m_mesh.load("Pickaxe.fbx");
	m_mesh.setScale(float3::One);

	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	attachSphere(
		float3(),															// pos
		Quaternion::CreateFromAxisAngle(float3(0, 1, 0), DirectX::XM_PIDIV2),// rot
		0.1f,																// radius 
		material,															// material
		true,																// query shape
		false,																// simulation
		true,																// is trigger shape
		filterData,															// filter data
		queryFilterData);													// query filter data
	setMass(100.f);
}

void BoomerangPickaxe::onCollision(GameObject* object)
{
	bool isHost = NetworkObjectIdentifier::isHost();
	if (isHost && !m_isReturning) {

		onReturn();

		if (object == nullptr)
			return;
		I_Player* playerInterface = object->getComponent<I_Player>();
		if (object->getClassID() == Identifier::GetClassID<Mineral>()) {
			Mineral* mineralObj = static_cast<Mineral*>(object);

			int preNrMinerals = mineralObj->getRemainingShards();
			mineralObj->takeDamage(11);
			int spawnCount = max(0, preNrMinerals - mineralObj->getRemainingShards());
			mineralObj->spawnShards(spawnCount);

		}
		else if (playerInterface != nullptr) {
			float3 knockback = Normalize(object->getPosition() - getPosition()) * 2.f;
			playerInterface->dealDamage(m_damageOnHit, m_clientId, NetShared::DamageType::Pickaxe, knockback);

			// Dispatch hitmarker event
			RenderHitMarkerEvent event;
			event.weapontype = NetShared::DamageType::Pickaxe;
			event.dispatch();
			// Play hit sound
			m_sound_hitmarker.play();
		}
		else if (object->getClassID() == Identifier::GetClassID<DepositStation>()) {
			DepositStation* obj = static_cast<DepositStation*>(object);
		}
		else if (object->getClassID() == Identifier::GetClassID<PowerupBox>()) {
			PowerupBox* obj = static_cast<PowerupBox*>(object);

			NetworkPowerupBox box;
			box.networkId = obj->getNetworkId();
			box.dmg = 11;
			box.position = obj->getCenterPosition();
			box.type = obj->getPowerupType();

			Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::DamagePowerupBox, box);
		}
	}
}
