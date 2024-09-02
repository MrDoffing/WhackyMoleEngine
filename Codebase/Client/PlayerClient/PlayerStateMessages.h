#pragma once

enum class PlayerStateMessage {
	/* PlayerState */
	// Setup
	Initialize,
	UpdateEnemy,
	GiveBagScore,
	Update_BagScore,
	Update_BankScore,
	Update_Health,
	Request_giveBagScore,
	Request_giveBankScore,
	Request_DealDamage,
	//GiveBankScore,
	/* EnemyPlayer */
	// Jetpack
	JetpackThruster,
	JetpackDash
};