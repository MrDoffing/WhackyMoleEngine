#pragma once

/*
##################
## QUERY FILTER ##
##################
Current setup for query filter:
word0: Reserved for collision
word1: Reserved for sweeps
			 (word0)             (word1)
Groups:       0 1 2 3 4 5 6 7     0 1 2 3 4 5 6 7
Minerals     |x|x| | | | | | |   | |x| | | | | | |
EnemyPlayer  | | |x|x| | | | |   |x| | | | | | | |
PlayerClient |x| |x| | | | | |   | | | | | | | | |
Dynamite     | |x| |x| | | | |   | | | | | | | | |
Boomerang    | |x| |x| | | | |   | | | | | | | | |
DepositSt.   |x|x| | | | | | |   | | | | | | | | |
BotPlayer    | | | | | | | | |   |x| | | | | | | |
Other*       |x|x|x|x|x|x|x|x|   | | | | | | | | |
* Others in this case refers to all other shapes not mentioned in table.
 - MarchingCube
 - MineralHotspot
 - ImpenetrableBox
 - Powerup (geode)

#######################
## SIMULATION FILTER ##
#######################
Current setup for simulation filter:
word0: Reserved for collision
word1: Reserved for sweeps
			 (word0)             (word1)
Groups:       0 1 2 3 4 5 6 7     0 1 2 3 4 5 6 7
Boomerang    | | | | | | | |x|   | | | | | | | | |
ShovelHook   | | | | | | | |x|   | | | | | | | | |
Dynamite     |x|x|x|x|x|x|x| |   | | | | | | | | |
MarchingCube |x|x|x|x|x|x|x| |   | | | | | | | | |
Other*       |x|x|x|x|x|x|x|x|   | | | | | | | | |

Note: Trigger shapes will collide with simulated shapes.

*/

// Filter groups are used to specify groups that collides with each other.
// Used for both dynamic shape simulations and characther controller queries (e.g. PxFilterData and PxQueryFilterData structures)
// If two shapes subscribes to the same group, they will collide with each other.
enum FilterGroups : UINT32 {
	GROUP0 = (1 << 0),
	GROUP1 = (1 << 1),
	GROUP2 = (1 << 2),
	GROUP3 = (1 << 3),
	GROUP4 = (1 << 4),
	GROUP5 = (1 << 5),
	GROUP6 = (1 << 6),
	GROUP7 = (1 << 7),
	ALL = 0xffffffff
};