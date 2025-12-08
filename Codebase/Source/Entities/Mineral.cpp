#include "pch.h"
#include <algorithm>
#include "Mineral.h"
#include "Graphics.h"
#include "Physics.h"
#include "MineralShard.h"
#include "Scene.h"
#include "Palette.h"

const std::vector<float3> Mineral::s_mineralColors = {
	// Purple
	GamePalette::Mineral::Purple::Top.getRGB(),
	GamePalette::Mineral::Purple::Bottom.getRGB(),
	GamePalette::Mineral::Purple::Shine.getRGB(),
	// Pink
	GamePalette::Mineral::Pink::Top.getRGB(),
	GamePalette::Mineral::Pink::Bottom.getRGB(),
	GamePalette::Mineral::Pink::Shine.getRGB(),
	// Red
	GamePalette::Mineral::Red::Top.getRGB(),
	GamePalette::Mineral::Red::Bottom.getRGB(),
	GamePalette::Mineral::Red::Shine.getRGB(),
	// Orange
	GamePalette::Mineral::Orange::Top.getRGB(),
	GamePalette::Mineral::Orange::Bottom.getRGB(),
	GamePalette::Mineral::Orange::Shine.getRGB(),
	// Yellow
	GamePalette::Mineral::Yellow::Top.getRGB(),
	GamePalette::Mineral::Yellow::Bottom.getRGB(),
	GamePalette::Mineral::Yellow::Shine.getRGB(),
	// Green
	GamePalette::Mineral::Green::Top.getRGB(),
	GamePalette::Mineral::Green::Bottom.getRGB(),
	GamePalette::Mineral::Green::Shine.getRGB(),
	// Cyan
	GamePalette::Mineral::Cyan::Top.getRGB(),
	GamePalette::Mineral::Cyan::Bottom.getRGB(),
	GamePalette::Mineral::Cyan::Shine.getRGB(),
	// Blue
	GamePalette::Mineral::Blue::Top.getRGB(),
	GamePalette::Mineral::Blue::Bottom.getRGB(),
	GamePalette::Mineral::Blue::Shine.getRGB()
};

const std::vector<std::vector<std::string>> Mineral::s_mineralSets = {
		   {"Mineral_type0_0.fbx","Mineral_type0_1.fbx", "Mineral_type0_2.fbx"},
		   {"Mineral_type1_0.fbx","Mineral_type1_1.fbx", "Mineral_type1_2.fbx"},
		   {"Mineral_type2_0.fbx","Mineral_type2_1.fbx", "Mineral_type2_2.fbx"},
		   {"Mineral_type3_0.fbx","Mineral_type3_1.fbx", "Mineral_type3_2.fbx"}
};
const std::vector<std::string> Mineral::s_mineralParticles = {
	   "Mineral_type0_particle.fbx",
	   "Mineral_type1_particle.fbx",
	   "Mineral_type2_particle.fbx",
	   "Mineral_type3_particle.fbx"
};

Mineral::Mineral() : GameObject(Identifier::GetClassID<Mineral>(), PhysicsType::Static)
{
	Taggable::attachTag(Tag::Tag_Hitable);
	initConstantBuffer();
}

Mineral::~Mineral()
{

}

void Mineral::_draw(const float4x4& matrix)
{
	if (m_pipelineInstance.get() == nullptr)
	{
		markForDeletion();
		return;
	}

	float4x4 mat = matrix;
	mat = mat * float4x4::CreateTranslation(m_shake);
	// don't use m_mesh.draw(). That will call debug_draw which uses standard model shader. Here we want to use fancy mineralshader
	DrawableObject::updateMatrixBuffer(mat);
	updateConstantBuffer();
	//Graphics::getInstance()->pushPipelineInstance(m_pipelineInstance, RenderingSection::OpaqueRendering);
	float dist = float3::DistanceSquared(Graphics::getInstance()->getActiveCamera().getPosition(), getPosition());
	fillPipelineInstances();
	Graphics::getInstance()->pushPipelineInstance(m_pipelineInstance, -dist, RenderingSection::RefractionRendering);

	if (isLinked())
	{
		float diff = (getScene()->m_player->getPosition() - getPosition()).Length();
		diff = Map(diff, 0.f, 20.f, 0.8f, 1.3f);
		diff = Saturate(diff);
		
		//Graphics::getInstance()->debugDraw_magneticField(m_mesh.getMeshName(), getMatrix(), getColor() * diff);
	}
}

void Mineral::fillPipelineInstances()
{
	m_pipelineInstance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	m_pipelineInstance->setConstantBuffer(2, m_objectBuffer, PipelineStage::Stage_Fragment);
	Mesh* mesh = m_mesh.getMesh();
	if (mesh) {
		mesh->fillPipelineInstance(*m_pipelineInstance);
	}
	m_pipelineInstance->setShaderResourceView(4, m_texResource.get().getSRV(), PipelineStage::Stage_Fragment);
}

void Mineral::initConstantBuffer()
{
	m_objectBuffer.init();
	m_objectBuffer.cb_refractionSettings = float4(0.2f, 0.f, 0.f, 0.f);
	updateConstantBuffer();
}

void Mineral::updateConstantBuffer()
{
	bool updated = false;
	if (m_objectBuffer.cb_topColor != float4(m_topColor.x, m_topColor.y, m_topColor.z, 1)) {
		m_objectBuffer.cb_topColor = float4(m_topColor.x, m_topColor.y, m_topColor.z, 1);
		updated = true;
	}
	if (m_objectBuffer.cb_bottomColor != float4(m_bottomColor.x, m_bottomColor.y, m_bottomColor.z, 1)) {
		m_objectBuffer.cb_bottomColor = float4(m_bottomColor.x, m_bottomColor.y, m_bottomColor.z, 1);
		updated = true;
	}
	if (m_objectBuffer.cb_shineColor != float4(m_shineColor.x, m_shineColor.y, m_shineColor.z, 1)) {
		m_objectBuffer.cb_shineColor = float4(m_shineColor.x, m_shineColor.y, m_shineColor.z, 1);
		updated = true;
	}


	if (updated) {
		m_objectBuffer.updateBuffer();
	}
}

void Mineral::read_sceneNode_internal(std::ifstream& file)
{
	fileRead<int>(file, m_editProperties.typeIdx);
	fileRead<int>(file, m_editProperties.colorIdx);

	if (m_editProperties.typeIdx != -1)
		setModelDestructionSteps(s_mineralSets[m_editProperties.typeIdx]);
	if (m_editProperties.colorIdx != -1)
		setColorByIndex(m_editProperties.colorIdx);
	initLight();
}

void Mineral::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite<int>(file, m_editProperties.typeIdx);
	fileWrite<int>(file, m_editProperties.colorIdx);
}

DrawableMesh& Mineral::getMesh()
{
	return m_mesh;
}

void Mineral::setMaxHealth(float health)
{
	m_maxHealth = health;
}

void Mineral::setMineralShardDropCount(int dropCount)
{
	m_mineralShardDropCount = dropCount;
}

float Mineral::getMaxHealth() const
{
	return m_maxHealth;
}

void Mineral::scaleLightIntensity(float scale)
{
	m_light.setIntensity(scale);
}

DirectX::BoundingBox Mineral::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
}

void Mineral::_update(float dt)
{
	if (m_shakeDuration > 0)
	{
		m_shake.x = cos((0.2f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;
		m_shake.y = sin((0.2f - m_shakeDuration) * 100) * m_shakeFade * m_shakeIntensity;

		m_shakeDuration -= dt;
		m_shakeFade = m_shakeDuration * 0.9f;
	}

	m_light.draw();
}

// Temporary function to set hitbox to correct place untile Euler to Quaternian convertion is fixed.
// If Mineral rotation or position is changed after hitbox is created it will most likly be wrong.
void Mineral::setHitbox()
{
	float3 position = getPosition();
	float3 up = this->getForward(); //It should be up but is acutally forward because blender :')
	position += (up * 0.10f);

	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP0 | FilterGroups::GROUP1, FilterGroups::GROUP1, 0, 0);
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), 0.14f, float3(0.5f, 0.5f, 0.5f), true, true, false, filterData, queryFilterData);
	setActorPosition(position);
}

void Mineral::setModelDestructionSteps(std::vector<std::string> meshNames)
{
	m_meshFrameNames = meshNames;
	m_mesh.load(m_meshFrameNames[0]);
}

void Mineral::setColor(float3 topColor, float3 bottomColor, float3 shineColor)
{
	m_topColor = topColor;
	m_bottomColor = bottomColor;
	m_shineColor = shineColor;
}

void Mineral::setColorBySimilarity(float3 color)
{
	float hue = rgb2hsv(color).x;

	auto mostSimilar = [hue](float3 colorFromArray)
		{
			float hueFromArray = rgb2hsv(colorFromArray).x;
			return min(360.0f - abs(hue - hueFromArray), abs(hue - hueFromArray));
		};

	float mostSimilarValue = 99;
	float mostSimilarIndex = 99;
	int size = s_mineralColors.size();
	//We only want to compare every 3 colors as the rest are complimentary
	for (int i = 0; i < s_mineralColors.size(); i+= 3)
	{
		float hueFromArray = rgb2hsv(s_mineralColors.at(i)).x;
		float similarity = abs(hue - hueFromArray);
		if (similarity < mostSimilarValue)
		{
			mostSimilarValue = similarity;
			mostSimilarIndex = (float)i;
		}
	}

	setColorByIndex(mostSimilarIndex);
}

void Mineral::setColorByIndex(int colorIndex)
{
	int top = colorIndex;
	int bottom = colorIndex + 1;
	int shine = colorIndex + 2;
	//colorIndex -= colorIndex % 2; // round to even
	setColor(s_mineralColors.at(top), s_mineralColors.at(bottom), s_mineralColors.at(shine));

}

void Mineral::setLightIntensity(float intensity)
{
	m_lightIntensity = intensity;
	m_light.setIntensity(intensity);
}

void Mineral::setLightColor(float3 color)
{
	m_light.setColor(color);
}

void Mineral::setParticleMesh(std::string meshName)
{
	m_particleMeshName = meshName;
}

void Mineral::initLight()
{
	m_light.setPosition(getPosition() + getForward() * 0.28f);
	setLightColor(getColor());
	setLightIntensity(RandomFloat(0.2f, 0.3f));
}

float3 Mineral::getColor() const
{
	return m_topColor;
}

PointLight& Mineral::getLight()
{
	return m_light;
}

int Mineral::getRemainingShards() const
{
	float healthFactor = (float)m_health / m_maxHealth;
	int shards = m_mineralShardDropCount - (int)((1 - healthFactor) * m_mineralShardDropCount);
	return shards;
}

void Mineral::spawnShards(int shardsToSpawn)
{
	// Spawn Shards
	for (size_t i = 0; i < shardsToSpawn; i++)
	{
		// spawn mineral shard
		Transformation shardTransform;
		shardTransform.setPosition(getPosition() + getForward() * 0.01f);
		shardTransform.lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
		shardTransform.setScale(float3(1.f) * 1.5f);
		MineralShard* shardPtr = (MineralShard*)getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Shard,
			shardTransform.getPosition(), shardTransform.getRotation(), shardTransform.getScale()).get();
		shardPtr->init(m_particleMeshName, m_topColor);
		float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		force.Normalize();
		force *= 2.f;
		shardPtr->addForce(force);
	}
}

void Mineral::multicast_onDeath()
{
	doDeathParticles();
	getScene()->m_mc->removeProtectedArea(m_protectedAreaId);
}

void Mineral::multicast_onDamage(const float& damage)
{
	doHitSound();

	shake();
	damageMineralModel(damage);

	doHitParticles();
}

// Full damage procedure including sound, particles and model
void Mineral::owner_takeDamage(const float& damage, const ClientID& clientId)
{
	const int shardPre = getRemainingShards();

	onDamage(damage);

	// On Death
	if (m_health <= 0)
	{
		onDeath();
		this->markForDeletion();
	}

	const int shardPost = getRemainingShards();
	const int droppedScore = shardPre - shardPost;
	if (clientId == CLIENT_ID_NULL) {
		// drop shards
		spawnShards(droppedScore);
	}
	else {
		// give score to player
		const std::vector<std::shared_ptr<PlayerState>>& playerStates = *getScene()->getGameObjects<PlayerState>();
		auto iter = std::find_if(playerStates.begin(), playerStates.end(), [=](const auto& item) { return item->getClientId() == clientId; });
		if (iter != playerStates.end()) {
			std::shared_ptr<PlayerState> playerState = *iter;
			playerState->giveBagScore(droppedScore);
		}
	}
}

// Only applies damage and updates model. 
// comment: Mostly private use. Also used by mineralplacer for pre-damage. You probably want TakeDamage
void Mineral::damageMineralModel(float damage)
{
	m_health = Clamp<float>(m_health - damage, 0, m_maxHealth); // reduce health
	float healthFactor = (float)m_health / m_maxHealth;
	m_mesh.setColor(m_topColor * Map(healthFactor, 0, 1, 0.3f, 1));
	scaleLightIntensity(Map(healthFactor, 0, 1, 0.3f, 1) * m_lightIntensity);
	if (m_meshFrameNames.size() > 0) {
		int nrOfFrames = (int)m_meshFrameNames.size();
		int meshIdx = Clamp<int>((int)((1 - healthFactor) * nrOfFrames), 0, nrOfFrames - 1);
		m_mesh.load(m_meshFrameNames[meshIdx]);
	}
}

void Mineral::doHitParticles()
{
	std::shared_ptr<ParticleSystem> hitParticles = getScene()->createGameObject<ParticleSystem>();
	hitParticles->loadPreset("mineralHit");
	std::shared_ptr<ParticleCache> cache = hitParticles->getCache("Cache");
	if (cache.get()) {
		cache->getDescription().colors[0] = m_topColor; // overwrite particle color
		cache->getDescription().meshName = m_particleMeshName;
		cache->reloadMeshFromDescription();
		cache->getDescription().meshShape.load(m_mesh.getMeshName());
	}
	hitParticles->setPosition(getPosition());
	hitParticles->setRotation(getRotation());
	hitParticles->setScale(getScale());
	hitParticles->burst();
	hitParticles->markForDeletion(); // remove when done
}

void Mineral::doDeathParticles()
{
	std::shared_ptr<ParticleSystem> destructionParticles = getScene()->createGameObject<ParticleSystem>();
	destructionParticles->loadPreset("mineralDestruction");
	std::shared_ptr<ParticleCache> cache = destructionParticles->getCache("Cache");
	if (cache.get()) {
		cache->getDescription().colors[0] = m_topColor; // overwrite particle color
		cache->getDescription().meshName = m_particleMeshName;
		cache->reloadMeshFromDescription();
		cache->getDescription().meshShape.load(m_mesh.getMeshName());
		cache->getDescription().orbitOrigin = getScene()->getPlayer().getPosition();
	}
	destructionParticles->setPosition(getPosition());
	destructionParticles->setRotation(getRotation());
	destructionParticles->setScale(getScale());
	destructionParticles->burst();
	destructionParticles->markForDeletion(); // remove when done
}

void Mineral::doHitSound()
{
	if (m_soundNames.size() > 0) {
		int nrOfSounds = (int)m_soundNames.size();
		float previousHealthFactor = (float)m_health / m_maxHealth;
		int soundIdx = Clamp<int>((int)((1 - previousHealthFactor) * nrOfSounds), 0, nrOfSounds - 1);

		AudioController::getInstance()->quickPlay3D(m_soundNames[soundIdx], getPosition(), 1.0f, 1.0f);
	}
}

float Mineral::getHealth() const
{
	return m_health;
}

bool Mineral::mineralRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return m_mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal, getMatrix());
}

void Mineral::shake()
{
	m_shakeIntensity = 0.15f;
	m_shakeDuration = 0.2f;
	m_shakeFade = m_shakeDuration * 0.9f;
}

void Mineral::multicast_init(const InitParams& params)
{
	setPosition(params.position);
	setRotation(params.rotation);
	setScale(params.scale);
	setColorBySimilarity(params.mineralColor);
	setLightColor(params.lightColor);
	setModelDestructionSteps(s_mineralSets[params.setIndex]);
	setParticleMesh(s_mineralParticles[params.setIndex]);
	damageMineralModel(params.damage);
	setHitbox();
	initLight();

	getScene()->m_mc->updateProtectedArea(m_protectedAreaId, getPosition() + getForward() * 0.1f, 0.4f);
}

void Mineral::imgui_edit()
{
	if (ImGui::BeginTabBar("TabBar")) {
		if (ImGui::BeginTabItem("Transform")) {
			ObjectNode::imgui_properties();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Mineral")) {
			if (ImGui::InputInt("Mineral Type", &m_editProperties.typeIdx)) {
				m_editProperties.typeIdx = Clamp<int>(m_editProperties.typeIdx, 0, (int)s_mineralSets.size() - 1);
				setModelDestructionSteps(s_mineralSets[m_editProperties.typeIdx]);
			}
			if (ImGui::InputInt("Mineral Color", &m_editProperties.colorIdx)) {
				m_editProperties.colorIdx = Clamp<int>(m_editProperties.colorIdx, 0, (int)s_mineralColors.size() - 1);
				setColorByIndex(m_editProperties.colorIdx);
			}
			if (ImGui::Button("Init Light")) {
				initLight();
			}
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
}

