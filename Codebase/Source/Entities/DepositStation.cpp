#include "pch.h"
#include "Scene.h"
#include "DepositStation.h"
#include "Mineral.h"
#include "MineralShard.h"
#include "Events.h"
#include "Graphics.h"
#include "Controls.h"
#include "MeshRepository.h"
#include "PlayerState.h"
#include "Network.h"


void DepositStation::initSpotLights()
{
	float2 animRange[2] = { float2(0.1f, 1.f), float2(-1.f, -0.1f) };
	for (size_t i = 0; i < 2; i++)
	{
		float3 pos = float3::Transform(float3(powf(-1.0f, static_cast<float>(i)) * 0.1f, 0.53f, 0.f), getMatrix());
		float3 dir = float3::TransformNormal(float3(powf(-1.0f, static_cast<float>(i)), 1.f, 0.f), getRotationMatrix());
		m_spotLights[i].initSpotLight(pos, dir, animRange[i]);
	}
}

void DepositStation::updateSpotlights(float dt)
{
	if (!m_active || m_animationState == Descending || m_animationState == Ascending)
	{
		for (int i = 0; i < 2; i++)
		{
			m_spotLights[i].setState(DepositStationSpotlight::SpotlightState::Inactive);
		}
	}
	else if (isPlayerDepositing())
	{
		for (int i = 0; i < 2; i++)
		{
			m_spotLights[i].setState(DepositStationSpotlight::SpotlightState::Depositing);
		}
	}
	else if (isContestedByOpponents())
	{
		for (int i = 0; i < 2; i++)
		{
			m_spotLights[i].setState(DepositStationSpotlight::SpotlightState::Contested);
		}
	}
	else
	{
		for (int i = 0; i < 2; i++)
		{
			m_spotLights[i].setState(DepositStationSpotlight::SpotlightState::Available);
		}
	}

	for (int i = 0; i < 2; i++)
	{
		m_spotLights[i].update(dt);
	}
}

void DepositStation::updateSpotLightsPosition()
{
	for (size_t i = 0; i < 2; i++)
	{
		float3 pos = float3::Transform(float3(powf(-1, (float)i) * 0.1f, 0.53f, 0.f), getMatrix());
		m_spotLights[i].setPosition(pos);
	}
}

void DepositStation::multicast_closeStation()
{
	m_active = false;
	DepositActiveEvent UIevent;
	UIevent.stationId = this->getStationId();
	UIevent.active = m_active;
	UIevent.inactiveDuration = m_inactiveDuration;
	UIevent.dispatch();

	m_inactiveTimer = 0.0;
	//this->setPosition(float3(-5.0f));
	startInactiveAnimation();

	if (m_withinDistance)
		m_depositCloseSound.play();

	if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host)
		m_nrOfDroppedShards = 0;


	m_isOpen = false;
	DepositOpenEvent openEvent;
	openEvent.stationId = this->getStationId();
	openEvent.isOpen = m_isOpen;
	openEvent.dispatch();
}

void DepositStation::multicast_onInventoryChange(const int& inventory)
{
	m_stationInventory = inventory;

	DepositInfoEvent ev;
	ev.stationId = m_stationId;
	ev.stationInventory = inventory;
	ev.stationCapacity = m_stationCapacity;
	ev.dispatch();
}

void DepositStation::owner_depositScore(const int& score, const ClientID& depositer)
{
	int newInventory = m_stationInventory + score;
	onInventoryChange(newInventory);
	if (newInventory >= m_stationCapacity) {
		closeStation();
	}

	// Give score to player
	const auto& playerStates = *getScene()->getGameObjects<PlayerState>();
	auto playerIter = std::ranges::find(playerStates, depositer, &PlayerState::getClientId);
	if (playerIter != playerStates.end())
	{
		(*playerIter)->giveBankScore(score);
	}
}

bool DepositStation::isPositionEligibleForDeposit(const float3& position) const
{
	return position.y + m_depositVerticalTolerance >= getPosition().y;
}

bool DepositStation::isPlayerWithinDepositVolume(const PlayerState& player) const
{
	if (!player.isInitialized() || !player.isAlive())
		return false;

	PlayerObject* playerObject = player.getPlayerObject();
	if (playerObject == nullptr)
		return false;

	const float3 playerPosition = playerObject->getPosition();
	if (!isPositionEligibleForDeposit(playerPosition))
		return false;

	float dist = DirectX::SimpleMath::Vector3::Distance(playerPosition, getPosition());
	return dist < m_stationRadius;
}

int DepositStation::getNrOfPlayersInStationRange()
{
	const std::vector<std::shared_ptr<PlayerState>>& players = *getScene()->getGameObjects<PlayerState>();
	int playersInRange = 0;
	for (const auto& player : players)
	{
		if (player && isPlayerWithinDepositVolume(*player))
		{
			playersInRange++;
		}
	}
	return playersInRange;
}

bool DepositStation::isContestedByOpponents() const
{
	const std::vector<std::shared_ptr<PlayerState>>& players = *getScene()->getGameObjects<PlayerState>();
	std::vector<int> teamsInRange;
	teamsInRange.reserve(players.size());
	for (const auto& player : players)
	{
		if (player && isPlayerWithinDepositVolume(*player))
		{
			teamsInRange.push_back(player->getData().teamIndex);
		}
	}

	if (teamsInRange.size() <= 1)
		return false;

	const auto& lobbySettings = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings();
	if (!lobbySettings.isTeams())
		return true;

	bool primaryTeamSet = false;
	int primaryTeam = -1;
	for (int teamIndex : teamsInRange)
	{
		if (!primaryTeamSet)
		{
			if (teamIndex < 0)
				return true;
			primaryTeam = teamIndex;
			primaryTeamSet = true;
		}
		else if (teamIndex < 0 || teamIndex != primaryTeam)
		{
			return true;
		}
	}

	return false;
}

bool DepositStation::isPlayerDepositing()
{
	bool depositing = false;

	const std::vector<std::shared_ptr<PlayerState>>& players = *getScene()->getGameObjects<PlayerState>();
	std::vector<std::shared_ptr<PlayerState>> playersInRange;
	for (const auto& player : players)
	{
		if (player && isPlayerWithinDepositVolume(*player))
		{
			playersInRange.push_back(player);
		}
	}

	depositing = playersInRange.size() == 1 && playersInRange[0]->getBagScore() > 0;

	return depositing;
}

std::wstring DepositStation::getInventoryPercentage()
{
	return std::to_wstring(100 * m_stationInventory / m_stationCapacity) + L"%";
}

void DepositStation::setTargetPosition(float3 target)
{
	m_targetPosition = target;
	m_activeAnimationStartPosition = target + m_activeAnimationStartOffset;
}

bool DepositStation::getActive() const
{
	return m_active;
}

bool DepositStation::isOpen() const
{
	return m_isOpen;
}

int DepositStation::getStationId() const
{
	return m_stationId;
}


void DepositStation::updatePileAnimation(float dt)
{
	int maxGems = m_stationCapacity;

	float totalFrameTime = m_pileAnimation.getCurrentAnimationLastFrameTime();

	float gemsDiff = m_stationInventory - m_depositedAmountTotalAnimated;

	float increaseThisFrame = dt * gemsDiff;
	float partOfWhole = increaseThisFrame / static_cast<float>(maxGems);
	float updateAmount = partOfWhole * totalFrameTime;

	m_pileAnimation.updateSimple(updateAmount);

	m_depositedAmountTotalAnimated += increaseThisFrame;
}

void DepositStation::sendInteractUIEvent()
{
	PlayerNearDepositStationEvent event;
	event.nearby = m_withinDistance;
	event.depositing = m_depositing;
	event.contested = m_contested;
	event.depositNumber = m_depositNumber;
	event.depositStationPosition = getPosition();
	event.speed = Map(m_depositRate, m_minDepositRate, m_maxDepositRate, 0, 1); // value between [0, 1], 0 = min speed, 1 = max speed
	event.stationInventory = m_stationInventory;
	event.stationCapacity = m_stationCapacity;
	event.dispatch();
}

void DepositStation::startActiveAnimation()
{
	m_activeAnimationTimer = 0.f;
	m_animationState = Descending;
}

void DepositStation::startInactiveAnimation()
{
	m_activeAnimationTimer = 0.f;
	m_animationState = Ascending;

	m_foamActive = false;
}

void DepositStation::updateAnimation(float dt)
{
	if (m_animationState == AnimationStateEnum::Idle || m_animationState == AnimationStateEnum::Inactive)
		return;

	m_activeAnimationTimer += dt;
	if (m_activeAnimationTimer > m_activeAnimationDuration)
	{
		switch (m_animationState)
		{
		case AnimationStateEnum::Descending: {
			m_animationState = AnimationStateEnum::Idle;
			m_foamActive = true;

			m_isOpen = true;
			DepositOpenEvent openEvent;
			openEvent.stationId = this->getStationId();
			openEvent.isOpen = m_isOpen;
			openEvent.dispatch();
		} break;
		case AnimationStateEnum::Ascending:
			m_animationState = AnimationStateEnum::Inactive;
			break;
		}
		return;
	}

	auto easeInOutCubic = [](float x)
		{
			return x < 0.5 ?
				4 * x * x * x :
				float(1 - pow(-2 * x + 2, 3) / 2);
		};

	auto easeBounceMain = [](float x)
		{
			return float(1 - pow(2, -10 * x));
		};

	auto bounceDetail = [easeInOutCubic, easeBounceMain](float x)
		{
			// visualize https://www.desmos.com/calculator/nkajspdh4h (not totaly acturate anymore may adjust when done)

			const float a = 13.3f, b = -4.1f, s = 15.f;
			float y = easeBounceMain(x);
			return (sin(a * x + b) * (1 - y) * s) * easeInOutCubic(x);
		};


	// idea: will linearly ascend/descend untill 10 m over target, then smoother curved animation will play.
	float middleOffset = 10; //over target
	float3 middlePos = m_targetPosition + float3(0, middleOffset, 0);
	float middleTime = 2.f;

	float3 pos = float3(-1, -1, -1);

	if (m_animationState == Descending)
	{
		if (m_activeAnimationTimer < middleTime)
		{
			// linear
			float lerpVal = m_activeAnimationTimer / middleTime;
			pos = Lerp(m_activeAnimationStartPosition, middlePos, lerpVal);
		}
		else
		{
			// curve

			// Get overall movement

			float lerpVal = (m_activeAnimationTimer - middleTime) / (m_activeAnimationDuration - middleTime);
			pos = Lerp(middlePos, m_targetPosition, easeBounceMain(lerpVal));

			// Add "detail" with bumps. Want to add and not multiply since I wanted the bounce to be a set size and not dependent on the start offset
			const float amp = 3.f;
			float offset = bounceDetail(lerpVal);

			pos.y += offset;
		}

	}

	else if (m_animationState == Ascending)
	{
		middleTime = m_activeAnimationDuration - middleTime;

		if (m_activeAnimationTimer < middleTime)
		{
			// curve

			// Get overall movement

			float lerpVal = m_activeAnimationTimer / middleTime;
			lerpVal = 1 - lerpVal;
			pos = Lerp(middlePos, m_targetPosition, easeBounceMain(lerpVal));

			// Add "detail" with bumps. Want to add and not multiply since I wanted the bounce to be a set size and not dependent on the start offset
			const float amp = 3.f;
			float offset = bounceDetail(lerpVal);

			pos.y += offset;

			if (m_activeAnimationTimer > m_shardDropTimer && m_nrOfDroppedShards < m_shardsToDrop)
			{
				dropMineralShards();
				m_shardDropTimer += 0.08f;

				if (m_nrOfDroppedShards == m_shardsToDrop)
					m_shardDropTimer = 0.4f;
			}
		}
		else
		{
			// linear
			float lerpVal = (m_activeAnimationTimer - middleTime) / (m_activeAnimationDuration - middleTime);
			pos = Lerp(middlePos, m_activeAnimationStartPosition, lerpVal);
		}
	}

	setPosition(pos);

	updateSpotLightsPosition();
}

void DepositStation::updateFoam(float dt)
{
	if (m_foamActive)
	{
		m_foamUpdateTimer += dt;
		if (m_foamUpdateTimer > m_foamUpdateTickrate)
		{
			m_foamUpdateTimer -= m_foamUpdateTickrate;

			getScene()->m_mc->addFoamPlatform(getPosition() + float3(0.f, m_foamOffset, 0.f), m_foamWidth, m_foamHeight, m_foamStrength);
		}
	}
}

void DepositStation::spawnPlatform()
{
	getScene()->m_mc->addFoamPlatform(getPosition() + float3(0.f, m_foamOffset, 0.f), m_foamWidth, m_foamHeight, m_foamStrength);
}

void DepositStation::dropMineralShards()
{
	// spawn mineral shard
	Transformation shardTransform;
	shardTransform.setPosition(getPosition() + getUp() * 0.3f);
	shardTransform.lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
	shardTransform.setScale(float3(1.f) * 1.5f);
	std::shared_ptr<GameObject> object = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Shard, shardTransform.getPosition(), shardTransform.getRotation(), shardTransform.getScale());
	MineralShard* shardPtr = static_cast<MineralShard*>(object.get());
	std::string particleMeshName = Mineral::s_mineralParticles[rand() % Mineral::s_mineralParticles.size()];
	float3 color = Mineral::s_mineralColors[rand() % Mineral::s_mineralColors.size()];
	shardPtr->init(particleMeshName, color);
	shardPtr->setClaimableDelay(0.4f);
	float3 force = float3(RandomFloat(-1, 1), RandomFloat(0.5f, 2), RandomFloat(-1, 1));
	force.Normalize();
	force *= 2.f;
	shardPtr->addForce(force);

	m_nrOfDroppedShards++;
}

void DepositStation::_draw(const float4x4& matrix)
{
	if (m_active || m_animationState != AnimationStateEnum::Inactive)
	{
		m_mesh.setPosition(getPosition());
		m_mesh.setRotation(getRotation());
		m_mesh.setScale(getScale());
		m_mesh.setColor(m_color);
		m_mesh.draw();

		m_pileAnimation.draw(matrix);

		for (size_t i = 0; i < 2; i++)
		{
			m_spotLights[i].draw(matrix);
		}

		// draw chain	
		Transformation t;
		t.setPosition(getPosition() + float3(0, 0.74f, 0));
		const float chainStep = 0.078f;
		int nrChains = (int)ceilf((m_mapHeight - t.getPosition().y) / chainStep);
		for (int i = 0; i < nrChains; i++)
		{
			Graphics::getInstance()->Graphics::debugDraw_model("chain.fbx", t.getMatrix(), float3(1.f));
			t.move(float3(0.f, chainStep, 0.f));
		}
	}
}

DepositStation::DepositStation() : GameObject(Identifier::GetClassID<DepositStation>(), PhysicsType::Static, false)
{
	EventListener::attach<GameOverEvent>();
	EventListener::attach<TutorialStationEvent>();

	Taggable::attachTag(Tag_IconDrawable);

	m_withinDistance = false;
	m_mesh.load("Bank.fbx");
	m_color = float3(0.49f, 0.44f, 0.54f);
	m_pileAnimation.load("treasurePile.fbx");

	m_depositDeniedSound.setSound("deposit_denied");
	m_depositDeniedSound.setEffects(false);

	m_depositAvailableSound.setSound("deposit_available");
	m_depositCloseSound.setSound("depositClose");

	if (Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().gamemode == GameModeType::Adventure) {
		m_stationCapacity = 9999;
		m_inactiveDuration = 1.f;
	}
	else {
		m_stationCapacity = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().pointsPerCart;
		m_inactiveDuration = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().cartRespawnTime;
	}

	m_tutorialCart = Network::getInstance()->getLobbyManager().getType() == LobbyMatchType::Tutorial;
}

DepositStation::~DepositStation()
{
}

void DepositStation::multicast_onMoveStation(const float3& position)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	m_active = true;
	DepositActiveEvent UIevent;
	UIevent.stationId = this->getStationId();
	UIevent.active = m_active;
	UIevent.dispatch();

	m_stationInventory = 0; // reset

	setTargetPosition(position);

	initSpotLights();

	MoveDepositStation ev;
	ev.stationId = this->getStationId();
	ev.dispatch();


	m_isOpen = false;
	DepositOpenEvent openEvent;
	openEvent.stationId = this->getStationId();
	openEvent.isOpen = m_isOpen;
	openEvent.dispatch();

	m_depositAvailableSound.play();

	startActiveAnimation();

	scene.m_mc->damageCylinder(position - float3(0, 0.01f, 0), 1, 1);
}

void DepositStation::moveStation()
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	// Find position in cave
	int attempts = 30;
	float3 pos;
	float3 scale = scene.m_mc->getScale();
	do
	{
		pos = RandomFloat3(0.1f, 0.9f) * scale;
		attempts--;
	} while (scene.m_mc->isInGround(pos) && attempts > 0);

	if (m_tutorialCart)
		pos = float3(6.0f, 5.4f, 5.6f);

	float3 forward = float3(0.f, -1.f, 0.f);
	float rayDistance = 10.f;
	float3 intersectionPoint, intersectionNormal;
	if (scene.m_mc->raycast(pos, forward, rayDistance, intersectionPoint, intersectionNormal))
		pos = intersectionPoint;
	else
		ErrorLogger::logWarning("Could not place deposit station on ground");

	// align height with voxel. This keeps the foam platforms equal height.
	float3 target = pos - float3(0, 0.09f, 0);
	float voxelLength = scene.m_mc->getVoxelSize().y;
	target.y = target.y / voxelLength;
	target.y = ceilf(target.y);
	target.y = target.y * voxelLength;

	onMoveStation(target);
}

DirectX::BoundingBox DepositStation::getLocalBoundingBox() const
{
	return m_mesh.getLocalBoundingBox();
}

void DepositStation::_update(float dt)
{
	if (!m_isInitialized)
		return;

	if (isHost()) {
		if (!m_active)
		{
			if (!m_tutorialCart)
				m_inactiveTimer += dt;

			if (m_inactiveTimer > m_inactiveDuration)
			{
				m_active = true;
				DepositActiveEvent UIevent;
				UIevent.stationId = this->getStationId();
				UIevent.active = m_active;
				UIevent.dispatch();

				MoveDepositStation ev;
				ev.stationId = this->getStationId();
				ev.dispatch();

				moveStation();

				m_depositAvailableSound.play();


				startActiveAnimation();
			}
		}
	}

	//if (ImGui::Begin("foam"))
	//{
	//	ImGui::InputFloat("offset", &m_foamOffset, 0.01f);
	//	ImGui::InputFloat("width", &m_foamWidth, 0.01f);
	//	if (ImGui::InputFloat("height", &m_foamHeight, 0.01f))
	//	{
	//		m_foamOffset = -0.15f - m_foamHeight;
	//	}


	//	float str = m_foamStrength;
	//	if (ImGui::InputFloat("str", &str, 5))
	//	{
	//		m_foamStrength = str;
	//	}

	//	if (ImGui::Button("destroy"))
	//	{
	//		getScene()->m_mc->damageSphere(getPosition(), 3.f);
	//	}
	//}


	updateAnimation(dt);
	updateFoam(dt);

	// Once game object has been improved with physics then we will update here to make sure that the deposit stations have gravity!

	// Calculate distance from player to deposit
	float3 playerPosition = SceneItem::getScene()->getPlayer().getPosition();
	float depositDistance = DirectX::SimpleMath::Vector3::Distance(playerPosition, this->getPosition());
	bool playerWithinHeight = isPositionEligibleForDeposit(playerPosition);
	int mineralsInventory = SceneItem::getScene()->getPlayer().getBagScore();

	// Check how many players is within range
	bool contested = isContestedByOpponents();

	if (m_isOpen && playerWithinHeight && depositDistance <= m_stationRadius && SceneItem::getScene()->getPlayer().isAlive())
	{
		// If player is within range send out UI event
		if (!m_withinDistance)
		{
			m_withinDistance = true;
			this->sendInteractUIEvent();
		}

		// Check if station is contested and updated UI
		if (contested)
		{
			if (!m_contested)
			{
				m_contested = true;
				m_depositing = false;
				m_depositTimer = 0.0;
				m_depositNumber = 0;
				m_originalInventory = 0;
				sendInteractUIEvent();
			}
		}
		else // Deposit
		{
			if (m_contested)
			{
				m_contested = false;
				this->sendInteractUIEvent();
			}

			if (!m_depositing && mineralsInventory > 0)
			{
				m_originalInventory = SceneItem::getScene()->getPlayer().getBagScore();
				m_depositing = true;
				this->sendInteractUIEvent();
			}
			else if (m_depositing && mineralsInventory <= 0)
			{
				m_depositing = false;
				this->sendInteractUIEvent();
			}

			m_depositTimer += dt;
			m_depositRate = max(m_maxDepositRate, m_minDepositRate * (float)pow(0.9f, m_depositNumber));

			if (m_depositing && m_depositTimer > m_depositRate)
			{
				m_depositTimer = 0.0;
				m_depositNumber++;
				this->sendInteractUIEvent();
				if (m_depositNumber <= m_depositPointSounds.size())
				{
					AudioController::getInstance()->quickPlay(m_depositPointSounds[m_depositNumber - 1], 0.8f);
				}
				else if (m_depositNumber >= m_depositPointSounds.size())
				{
					AudioController::getInstance()->quickPlay(m_depositPointSounds.back(), 0.8f, 1.2f);
				}
				depositScore(1, Network::getInstance()->getClientId());
			}

			if (m_depositNumber > m_originalInventory)
			{
				m_depositTimer = 0.0;
				m_depositNumber = 0;
				m_originalInventory = 0;

				m_depositing = false;
				this->sendInteractUIEvent();
			}
		}
	}
	else
	{
		if (m_withinDistance)
		{
			m_contested = false;
			m_withinDistance = false;
			m_depositing = false;
			m_depositTimer = 0.0;
			m_depositNumber = 0;
			m_originalInventory = 0;
			sendInteractUIEvent();
		}
	}

	// Update pile animation
	updatePileAnimation(dt);

	// Update spotlights
	updateSpotlights(dt);

	// Set Sticky Tag
	if (m_isOpen)
		Taggable::removeTag(Tag::Tag_NotSticky);
	else
		Taggable::attachTag(Tag::Tag_NotSticky);
}

bool DepositStation::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	m_mesh.setPosition(getPosition());
	m_mesh.setRotation(getRotation());
	m_mesh.setScale(getScale());
	return m_mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

void DepositStation::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (GameOverEvent::getEventID() == id)
	{
		if (m_active && isHost())
			closeStation();
	}
	if (TutorialStationEvent::getEventID() == id)
	{
		m_inactiveTimer = m_inactiveDuration + 1.0;
	}
}

void DepositStation::multicast_init(const float& mapHeight, const int& stationId)
{
	m_isInitialized = true;

	m_mapHeight = mapHeight;
	m_stationId = stationId;

	DepositActiveEvent UIevent;
	UIevent.stationId = this->getStationId();
	UIevent.active = false;
	UIevent.inactiveDuration = m_inactiveDuration;
	UIevent.dispatch();

	initSpotLights();

	// Set hitbox
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP0 | FilterGroups::GROUP1, 0, 0, 0);
	attachBox(float3(0.0f, 0.14f, 0.0f), DirectX::SimpleMath::Quaternion(), float3(0.15f, 0.17f, 0.15f), float3(0.5f, 0.5f, 0.1f), filterData, queryFilterData);
}