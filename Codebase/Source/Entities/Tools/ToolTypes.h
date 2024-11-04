#pragma once

enum class ExplosionToolType : UINT8 {
	Dynamite,
	DetonableSticky,
	RocketLauncher,
	MagneticBomb,
	LENGTH
};

enum class MeleeToolType : UINT8 {
	Pickaxe,
	Shovel,
	Drill,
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
