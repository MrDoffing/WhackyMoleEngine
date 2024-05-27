#pragma once
#include "GameObject.h"
#include "IPlayer.h"
#include "AudioController.h"
#include "Sound.h"
#include "NetworkUtility.h"
#include "Spotlight.h"
#include "ParticleSystem.h"
#include "DrawableMesh.h"
#include "DrawableAnimation.h"
#include "MineralDepositEffect.h"
#include "EventListener.h"
#include "PathfindingManager.h"
#include "Dynamite.h"
#include "CharacterController.h"
#include "GrapplingHook.h"
#include "PlayerState.h"

class BotPlayer : public GameObject, public IPlayer, public CharacterController, public physx::PxUserControllerHitReport, public physx::PxControllerBehaviorCallback, EventListener
{
private:
	enum class BotState {
		Idle,
		SearchingDepositStation,
		SearchingMineral,
		SearchingShard,
		SearchingDrop,
		HuntingPlayer,
		FleePlayer
	};
	struct GoalOption {
		BotState state = BotState::Idle;
		InstanceID targetInstanceId = INSTANCE_ID_NULL;
		float score = 0.f;
	};
private:

	PlayerState* m_playerState = nullptr;
	ClientID m_clientId = CLIENT_ID_NULL;
	std::string m_name;

	DrawableAnimation m_animated_character;
	bool m_waitForAnimation = false;
	NetShared::AnimationEvent::AnimationType m_animation = NetShared::AnimationEvent::AnimationType::Idle;
	// Player Variables
	const float m_maxHealth = 100.f; // only used in offline mode
	float m_health = m_maxHealth;
	float3 m_color;
	int m_bagScore = 0; // number of shards in bag
	int m_bankScore = 0; // number of shards in bank

	// Respawning
	bool m_dead = false;
	float m_respawnTimer = 0;
	float m_respawnTime = 5.0f; // seconds
	bool m_sentRespawnMessage = false;

	// Bot decision logic parameters
	bool m_showDebugInfo = false;
	bool m_botEnabled = true;
	BotState m_state = BotState::Idle;
	float m_goalEvaluationTimer = 0.f;
	const float m_goalEvaluationInterval = 1.f;
	float m_timeInState = 0.f;
	PathRequestIdentifier m_pathRequestId = 0;
	GoalOption m_targetGoal;
	struct TargetValueModification {
		InstanceID id = 0;
		float scoreMultiplier = 1.f;
	};
	std::list<TargetValueModification> m_targetModifications;
	// Pathfinding
	PathSearchParams m_pathfindingParams_goto = {
		PathSearchParams::SearchMode::AIBot_GoTo,
		7.f, // timeout
		40, // open weight
		6, // filled weight
		1, // edge weight. Replaced with walkable and unwalkable weights
		5 // destination weight
	};
	PathSearchParams m_pathfindingParams_fleeFrom = {
		PathSearchParams::SearchMode::AIBot_FleeFrom,
		1.f, // timeout
		40, // open weight
		4, // filled weight
		1, // edge weight. Replaced with walkable and unwalkable weights
		7 // destination weight
	};
	std::vector<float3> m_pathfinding_points;
	int m_pathfinding_index = -1;
	const float m_pathfinding_pathingDistThreshold = 0.32f; // distance until iterating path nodes
	const float m_pathfinding_lostPathingThreshold = 0.7f; // distance away from target before reevaluating current path
	bool m_pathfinding_enabled = true;
	int m_pathfinding_furthestIndex = 0; // furthest index reached in current path
	float m_pathfinding_stuckTimer = 0.f; // counts time of how much time has passed since reaching a new path node index.
	float m_pathfinding_stuckTime = 5.f; // number of seconds until is considered stuck
	// Physics
	physx::PxController* m_characterController = nullptr;
	float m_gravity = 9.82f;
	enum MovementState {
		Ground,
		Slope,
		Air
	} m_movementState = MovementState::Air;
	float m_timeInAir = 0.f;
	const float m_slopeLimit = 0.6f; // slope angle when it is too steep (0 = wall, 1 = floor)
	const float m_slopeLimit_jump = 0.65f; // slope angle when it is too steep (0 = wall, 1 = floor)
	const float m_movementSpeed = 1.6f; // speed of the player (units/seconds)
	const float m_jumpForce = 4.f; // force applied up when jumping
	const float m_inAirAcceleration = 0.00001f; // how quickly the player reaches max velocity (0 = instantly, 1 = never)
	bool m_collisionsOnMove = false; // temporary variable for catching collision event data generated from PxController::move.
	float3 m_latestCollisionNormal; // temporary variable for catching collision event data generated from PxController::move.
	bool m_waitForGround = false; //  sometimes gets stuck on slopes and therefore should do nothing until touched ground

	const float m_knockbackNoFrictionTime = 0.3f; // Total duration without friction after knockback event
	float m_knockbackFrictionTimer = 0.0f;

	float m_digAreaCheck_dist = 0.25f;
	float m_digAreaCheck_radius = 0.2f;
	float m_digAreaCheck_digThreshold = 0.5f;
	bool m_digAreaCheck_showSphere = false;

	float m_stuckLogic_timer = 0.f;
	const float m_stuckLogic_timeThreshold = 0.5f;
	const float m_stuckLogic_minMoveThreshold = 0.3f;
	float m_stuckLogic_movement = 0.f;

	float m_centreToFeetOffset = 0.03f; // centre position to feet offset
	float m_capsuleOffset = (0.3f + 0.1f * 2) / 2.f; // capsule offset to set capsule bottom to feet of mole (capsule origin is its centre)
	float m_bodyCentreOffset = 0.22f; // feet to centre body offset
	float m_headCentreOffset = 0.4f; // feet to head offset

	float m_pickaxeTimer = 0;
	const float m_pickaxeInterval = 0.5f; // time per hit in seconds
	int m_pickaxeDamageToMineral = 11;
	float m_digReach = 1.f; // player can reach 0.8. Bot is stupid so need little bit more.
	const float m_digRadius = 0.4f; // destruction radius when damaging terrain

	const float m_pickaxeDamage = 30.f;
	const float m_pickaxeKnockBackStrength = 2.0f; // Knockback force (multiplied with normalized direction)
	const float m_attackReach = 0.8f; // player and bot can reach 0.8 units with pickaxe.
	const float m_bombThrowStrength = 5.f; // amount of velocity applied when thrown.
	const float m_bombFuseTime = 1.5f; // ignite time until explosion.
	const float m_bombCooldown = 1.f; // time until bomb is available after throw.
	float m_bombCooldownTimer = 0.f; // timer when bomb becomes available.
	Dynamite* m_heldBomb = nullptr;
	InstanceID m_heldBombInstanceId = INSTANCE_ID_NULL;
	const float m_bombBlastRadius = 1.1f; // see bomb explosion radius
	const float m_minThrowTimeLimit = m_bombBlastRadius / m_bombThrowStrength * 1.5f; // minimum duration of bomb throw (dont want to throw too close to itself)
	const float m_maxThrowTimeLimit = m_bombFuseTime; // maximum duration of bomb throw (no point in throwing beyong this point)

	// Bomb Throw params
	bool m_bombThrow_hasTarget = false; // defines if the bot has a target to throw bomb at.
	float3 m_bombThrow_targetPosition; // target position to throw bomb.
	bool m_bombThrow_hasPath = false; // defines if bomb throw has a clear path.
	void setBombThrowLocation(float3 position);
	void clearBombThrowLocation();

	// Fight or Flight Mode (if true, forces bot to fight or flee from players)
	bool m_flightOrFight_mode = false; // determines if in flight or fight.
	const float m_flightOrFight_duration = 7.f; // maximum duration of flight or fight.
	float m_flightOrFight_timer = 0.f; // timer of how long flight or fight is enabled.

	// Goal evaluation params
	const int m_maxGoalOptions = 5;
	void evaluateOption(const GoalOption& option, std::list<GoalOption>& goalOptions);

	// Deposit Effect
	struct DepositLogic {
		const float m_minDepositRate = 0.4f; // Inital interval between deposits in seconds
		const float m_maxDepositRate = 0.12f; // Interval between deposits in seconds
		float m_depositRate = m_minDepositRate; //Interval between deposits. Decreases when large number of minerals are deposited
		float m_depositTimer = 0.0f;
		int m_depositNumber = 0; //Number of minerals deposited in current deposit session
		bool m_depositing = false;
		bool update(double dt) {
			bool depositedShard = false;
			if (m_depositing) {
				m_depositTimer += (float)dt;
				m_depositRate = max(m_maxDepositRate, m_minDepositRate * (float)pow(0.9f, m_depositNumber));
				if (m_depositTimer > m_depositRate)
				{
					m_depositTimer = 0.0;
					m_depositNumber++;
					depositedShard = true;
				}
			}
			else {
				reset();
			}
			return depositedShard;
		}
		void reset() {
			m_depositTimer = 0.f;
			m_depositNumber = 0;
			m_depositRate = m_minDepositRate;
			m_depositing = false;
		}
		void setDepositState(bool state) { m_depositing = state; }
	};
	DepositLogic m_depositLogic;
	MineralDepositEffect m_depositEffect;

	// Teammate params
	bool m_isTeammate = false;

	// Sounds
	Sound m_takeDamageSound;
	Sound m_deathSound;
	Sound m_quickPickDigSound;
	Sound m_quickPickIdleSound;

	// MineralBag
	DrawableMesh m_meshMineralBag; // probably replace with animated later
	std::vector<std::string> m_mineralBagMeshNames = { "inventory_bag_0.fbx", "inventory_bag_1.fbx", "inventory_bag_2.fbx" };
	int m_activeMineralBag = -1;
	std::shared_ptr<ParticleSystem> m_mineralBagParticleSystem;

	// Headlamp
	const std::string m_headlampLightCookie = "lightCookie.jpg";
	Spotlight m_headlamp = Spotlight(float3(), 6.f, float3(1.f), float3(1.f), DegreeToRadian(30.f), 2);

private:

	// Drawing
	void _draw(const float4x4& matrix) override;
	void initMineralBagParticleSystem();

	// Event System
	void onEvent(const Event* e);

	// Bot Methods
	void calcPath(float3 endPosition);
	void calcPath_fleeFrom(float3 avoidPosition);
	void clearPath();
	void evaluateGoal();
	void updateState(double dt);
	void updatePathfinding(double dt);
	void changeState(const GoalOption& goal);
	void changeState_idle();
	void failedState();
	TargetValueModification* getTargetModification(InstanceID id);
	void triggerFlightOrFight();

	// Bot Actions
	bool mayUsePickaxe() const;
	bool mayUseBomb() const;
	void usePickaxe();
	void cookBomb();
	void throwHeldBomb(float3 throwVelocity);
	// Throw away held bomb at random direction. Returns true if actually discarded a bomb.
	bool discardHeldBomb();
	void digArea(float3 position);
	void jump();
	void setAnimation(NetShared::AnimationEvent::AnimationType anim, bool looping, float speed = 1.f);
	void forceAnimation(NetShared::AnimationEvent::AnimationType anim, bool looping, float speed = 1.f);
	void respawn();

	void takeDamage(float damage);
	void onDeath();

	// Physics
	void onShapeHit(const physx::PxControllerShapeHit& hit) override;
	void onControllerHit(const physx::PxControllersHit& hit) override;
	void onObstacleHit(const physx::PxControllerObstacleHit& hit) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxController& controller) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxObstacle& obstacle) override;
	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());

	// returns list with all enemy players.
	// Does not not care about teams currently.
	std::vector<IPlayer*> getEnemyPlayers() const;
	IPlayer* getIPlayer(InstanceID instanceId);

	// bomb throw sim
	static bool calcThrowToTarget(float3 sourcePosition, float3 targetPosition, float impulse, float3& velocity_out, float& time_out);
	// Checks if any terrain is obstructing the throw path. Returns true if path is clear.
	bool checkThrowObstruction(float3 position, float3 velocity, float collisionTime) const;
	// Updates logic of throwing bomb at target (if defined)
	void updateBombThrowAtTarget();

public:
	ClientID getClientId() const;
	std::string getName() const;
	float3 getColor() const;

	void giveBagScore(int amount);

	bool isDead() const;

	void setPosition(float3 position) override;
	float3 getBodyPosition() const;
	float3 getFeetPosition() const;
	float3 getHeadPosition() const;

	void setTeammate(bool state);
	bool isTeammate() const;

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void onInitilization() override;
	void update(double dt) override;

	void imgui_properties();

	void updateFromEnemyData(const Enemy& data);

	// Player Interface
	GameObject* getObject() override;
	float getMaxHealth() const override;
	float getHealth() const override;
	int getBagScore() const override;
	int getBankScore() const override;
	bool isAlive() const override;
	void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) override;

	BotPlayer(ClientID clientId = CLIENT_ID_NULL, std::string name = "", float3 color = float3::One);
};