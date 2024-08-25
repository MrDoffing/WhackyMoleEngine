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
	//GiveBankScore,
	/* EnemyPlayer */
	// Jetpack
	JetpackThruster,
	JetpackDash
};