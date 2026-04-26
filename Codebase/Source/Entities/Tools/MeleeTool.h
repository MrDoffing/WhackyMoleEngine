#pragma once
#include "GameObject.h"
#include "ToolTypes.h"
#include "ParticleSystem.h"
#include "SoundEntity.h"
#include "FilterGroups.h"
#include "MCVoxel.h"

struct MeleeToolSettings
{
	float sweepHitSphereRadius = 0.2f; // sweep sphere radius
	float sweepOffset = 0.05f; // sweep offset from origin position
	float sweepRange = 0.6f; // sweep distance

	float damage = 30.f; // damage per hit
	float mineralDamage = 11.f; // damage per hit on minerals
	float hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	float digRadius = 0.4f; // terrain destruction radius
	float knockbackStrength = 2.f; // player knockback strength
	VoxelBitMask voxelDestroyMask = VoxelBitMask::FullExceptBedrock(); // which voxel types that can be destroyed
};

/* Interface Class */
class MeleeTool : public GameObject, protected physx::PxQueryFilterCallback {
private:
	const MeleeToolType m_toolType;
	MeleeToolSettings m_toolSettings;

	bool m_isEquipped = false;

	float m_mineralsPerVolumeUnit;
	float m_mineralCollection = 0.f;

	SoundEntity m_sound_hitmarker;
	SoundEntity m_sound_hitIndestructable;

	SoundEntity m_sound_hit_hard;
	SoundEntity m_sound_hit_soft;
	SoundEntity m_sound_dig;

	SoundEntity m_sound_terrainPickaxeHit;

	// Particles
	std::shared_ptr<ParticleSystem> m_diggingParticles;

protected:
	virtual void _draw(const float4x4& matrix) override = 0;
	// handles activation/deactivation of tool
	virtual void updateInteraction(float dt) = 0;

	physx::PxSweepBuffer hitscanSphere(const MeleeToolSettings& stats, FilterGroups queryFilterGroup_forSweeps = FilterGroups::ALL);

	bool handleSweep(GameObject* gobj, bool onlyCheck);

	bool pickaxeDestroyTerrain(bool onlyCheck = false);
	bool raycastForHitables(bool onlyCheck = false);
	bool sweepForEnemyPlayers(bool onlyCheck = false);
	bool sweepForMinerals(bool onlyCheck = false);
	bool damageRayWorms(bool onlyCheck = false);
	bool hitWorld(bool onlyCheck = false);

	// PxQueryFilterCallback: Sweep Callbacks
	physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData& filterData, const physx::PxShape* shape, const physx::PxRigidActor* actor, physx::PxHitFlags& queryFlags) override;
	physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData& filterData, const physx::PxQueryHit& hit) override;

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override;

	void setStats(const MeleeToolSettings& settings);
	const MeleeToolSettings& getStats() const;

	bool isEquipped() const;
	void setEquipped(bool equipped);
	virtual void onEquipped() {}
	virtual void onUnequipped() {}

	MeleeToolType getToolType() const;
	// returns true if melee tool is activated. False if tool is idle.
	virtual bool isActive() const = 0;
	// handles updating of tool
	void update(float dt) override;
	virtual void _update(float dt) override = 0;
	// Resets tool back to default state.
	// Safely detach from external objects.
	// Use during player death.
	virtual void reset() = 0;

	virtual void onInitilization() override;

	MeleeTool(MeleeToolType toolType);
	virtual ~MeleeTool() {}
};

std::unique_ptr<MeleeTool> CreateMeleeTool(MeleeToolType toolType);
