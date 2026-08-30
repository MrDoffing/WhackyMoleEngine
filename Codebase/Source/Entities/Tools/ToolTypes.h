#pragma once

enum class ExplosionToolType : UINT8 {
	Dynamite,
	DetonableSticky,
	RocketLauncher,
	MagneticBomb,
	UpgradableDynamite,
	LENGTH
};

enum class MeleeToolType : UINT8 {
	Pickaxe,
	Shovel,
	Drill,
	UpgradablePickaxe,
	LENGTH
};

enum class MovementToolType : UINT8 {
	Grapple,
	Jetpack,
	RocketJump,
	LENGTH
};

enum class ScannerToolType : UINT8 {
	TerrainScanner,
	LENGTH
};

enum class HatType : UINT8 {
	MiningHelmet,
	TopHat,
	PartyHat,
	DunceCap,
	BowlerHat,
	MelonCap,
	CaptainHat,
	SylvesterHat,
	SantaHat,
	LENGTH
};

const std::vector<std::string> hatModelNames = {
	"Mole_Hat_Mining.fbx",
	"Mole_Hat_TopHat.fbx",
	"Mole_Hat_PartyHat.fbx",
	"Mole_Hat_DunceCap.fbx",
	"Mole_Hat_Bowler.fbx",
	"Mole_Hat_MelonCap.fbx",
	"Mole_Hat_CaptainHat.fbx",
	"Mole_Hat_SylvesterHat.fbx",
	"Mole_Hat_SantaHat.fbx",
};