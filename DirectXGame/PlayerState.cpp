#include "PlayerState.h"
#include "Player.h"

#include <memory>

// ============================================================
// プレイヤー状態
// ============================================================

// 通常状態
std::unique_ptr<PlayerState> PlayerNormalState::Update(Player& player) {

	if (player.IsDead()) {
		return std::make_unique<PlayerDeadState>();
	}

	player.UpdateMovement();
	player.UpdateAttack();

	if (player.IsAttacking()) {
		return std::make_unique<PlayerAttackState>();
	}

	return nullptr;
}

// 攻撃状態
std::unique_ptr<PlayerState> PlayerAttackState::Update(Player& player) {

	if (player.IsDead()) {
		return std::make_unique<PlayerDeadState>();
	}

	player.UpdateMovement();
	player.UpdateAttack();

	if (!player.IsAttacking()) {
		return std::make_unique<PlayerNormalState>();
	}

	return nullptr;
}

// 死亡状態
std::unique_ptr<PlayerState> PlayerDeadState::Update(Player& player) {
	(void)player;
	return nullptr;
}