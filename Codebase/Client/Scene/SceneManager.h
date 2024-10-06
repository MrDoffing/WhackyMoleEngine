#pragma once
#include "Scene.h"
#include "IOHandler.h"
#include "StationLocaliser.h"
#include "BombWarningHandler.h"
#include "EnemyHealthbar.h"
#include "ThreadedResource.h"
#include "SoundEntity.h"
#include "GlobalCBuffer.h"

/*
 Acts as an interface for a scene.
 Handles updating and drawing of the scene.
 This interface shall specifically handle behavior and rendering of 3D gameplay.
*/
class SceneManager : public EventListener
{
private:
	Scene m_scene;

	StationLocaliser m_stationLocaliser;
	BombWarningHandler m_bombWarnings;
	EnemyHealthbarRenderer m_enemyHealthBars;

	// Camera Properties
	float m_cameraMovementSpeed = 3.f;
	float m_cameraRotationSpeed = 0.0025f;
	bool m_orbit = true;
	int m_orbitTarget = 0;
	float3 m_orbitPoint = float3(0, 0, 0);
	float m_orbitDistance = 1.5f;
	int m_scrollStep = 0;

	//Cave creation
	bool m_syncedCaveCreated = false;
	bool m_caveCreated = false;
	int m_mineralNetIDCount = 0;
	int m_srandTimesCalled = 0;

	// Powerup creation
	const std::array<float, (int)PowerupType::LENGTH> m_powerupsDuration = {
		20.f,	// PowerupType::Cluster,
		20.f,	// PowerupType::FastPick,
		30.f,	// PowerupType::QuickGrapple,
		30.f	// PowerupType::EnemyOnScanner
	};
	struct PowerupEffectInstance {
		NetworkPowerup info;
		float timer = 0;
		bool active = false;
		// Returns true if effect duration has ended
		bool update(double dt) {
			if (active) {
				timer = max(timer - (float)dt, 0);
				if (timer <= 0.f) {
					active = false;
					return true;
				}
				return false;
			}
			return false;
		}
		PowerupEffectInstance(NetworkPowerup _info, float duration) : info(_info), timer(duration) { active = true; }
		PowerupEffectInstance() {}
	};
	std::list<PowerupEffectInstance> m_powerupEffectInstances;

	const int m_powerupStorageCapacity = 2;
	std::vector<NetworkPowerup> m_storedPowerups;

	SoundEntity m_sound_terrainPickaxeHit;
	SoundEntity m_sound_powerupActivate;
	std::vector<SoundEntity> m_sound_mineralPickup =
	{
		SoundEntity("mineralPickup1"),
		SoundEntity("mineralPickup2"),
		SoundEntity("mineralPickup3"),
		SoundEntity("mineralPickup4"),
		SoundEntity("mineralPickup5")
	};
	int m_currentMineralPickup = 0;
	Timer m_mineralPickupTimer;
	const double m_mineralPickupResetTime = 2.0;

	//int m_powerupBoxesSpawned = 0;
	//int m_powerupsSpawned = 0;

	GlobalCBuffer m_globalCBuffer;

	void gameModeUpdate(IO* io, float dt);
	void updateEnemies(double dt);
	void updateDrops();
	void updatePowerups(double dt);
	void updateDecorDestruction();
	void updateNetworkMinerals();

	//Generate a cave and place minerals, deposit stations and the player in it.
	void generateCave(float scale, int nrOfPlayers, uint32_t seed, int spawnIndex);
	void generateHotSpot();
	void generatePowerupBox(NetworkID id, PowerupType type, float health);
	void generatePowerup(float3 pos);
	float3 calcDynamitePos();

	void moveDepositStation(int stationId);

	void drawUI_textAboveHeads();
	void drawTextAboveEnemy(std::shared_ptr<EnemyPlayer> enemy);
	void drawTextAboveBot(std::shared_ptr<BotPlayer> enemy);

	physx::PxRigidActor* m_ground = nullptr;

	//FPS Timer
	Timer m_fpsTimer;
	float m_frameCounter = 0;

	std::shared_ptr<Text> m_UI_hoveringPlayerName;
	float2 m_hoveringText_scaleRange = float2(0.28f, 0.456f);
	float2 m_hoveringText_distanceRange = float2(1.f, 10.f);
	float3 m_hoveringText_offset = float3(0, 0.17f, 0);
	float3 m_hoveringText_offset_bot = float3(0, 0.57f, 0);
	float m_hoveringText_visibleRadius = 3.f;
	float m_hoveringText_lookAtVisibilityThreshold = 1.f;

	void createPhysicsPlane(physx::PxTransform pos, float4 normal);
	uint32_t getSeed() const;
	void callSrand();

	//Benchmark stuff
	bool m_benchmark = false;
	std::vector<float3> m_benchmarkCameraSteps;
	int m_benchmarkIndex = 0;
	float m_benchmarkTimer = 0.0f;
	void updateBenchmark(float dt);

	void createWorms(size_t wormCount);
	void createBots(size_t count);

public:
	Scene& getScene();

	void update(double dt);
	void draw();
	void drawUI();

	/* Loads scene from given name */
	void load(std::string sceneName);

	//Initialise cave
	void createCave();

	void onEvent(const Event* e);

	void orbitPlayer(int id);

	void startBenchmark();

	SceneManager();
};

class SceneManagerLoader : public SceneManager, public ThreadedResourceItem {
public:
	void onLoad() override
	{
		createCave();
	}
};


