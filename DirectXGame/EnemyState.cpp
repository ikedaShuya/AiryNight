#include "Enemy.h"
#include "MapChipField.h"
#include "Player.h"

using namespace KamataEngine;

// 移動状態
bool EnemyMovingState::Update(Enemy& enemy, const Player* player) { return enemy.UpdateMovingState(player); }

// 移動状態の処理
bool Enemy::UpdateMovingState(const Player* player) {

	stateTimer_ += 1.0f / 60.0f;

	Vector3 totalVelocity = velocity_ + knockbackVelocity_;
	totalVelocity.x = GetMoveVelocityX(player) + knockbackVelocity_.x;

	// 壁との当たり判定
	float moveX = totalVelocity.x;
	CheckMapCollisionX(moveX);

	// 壁にぶつかった場合
	if (moveX != totalVelocity.x) {
		OnMovementWallHit();
		knockbackVelocity_.x = 0.0f;
	}

	// 床がなくなる場合
	if (!HasFloorAhead(moveX)) {
		fallSpeed_ = 0.0f;
		knockbackVelocity_.x = 0.0f;

		ChangeState(std::make_unique<EnemyFallingState>());
	}

	// 移動
	worldTransform_.translation_.x += moveX;
	worldTransform_.translation_.y += totalVelocity.y;

	// ノックバック減衰
	knockbackVelocity_.x *= GetParameters().knockbackAttenuation;

	// 移動時間終了したら待機へ
	if (stateTimer_ >= GetParameters().moveDuration) {
		ChangeState(std::make_unique<EnemyWaitingState>());
	}

	return true;
}

// 待機状態の処理
bool Enemy::UpdateWaitingState() {

	stateTimer_ += 1.0f / 60.0f;

	// 待機時間終了したら移動へ戻る
	if (stateTimer_ >= GetParameters().waitDuration) {
		ChangeState(std::make_unique<EnemyMovingState>());
	}

	return true;
}

// 待機状態
bool EnemyWaitingState::Update(Enemy& enemy, const Player* player) {
	(void)player;
	return enemy.UpdateWaitingState();
}

// 落下状態の処理
bool Enemy::UpdateFallingState() {

	// 重力で落下
	fallSpeed_ -= GetParameters().gravity;

	// 落下速度の制限
	if (fallSpeed_ < -GetParameters().maxFallSpeed) {
		fallSpeed_ = -GetParameters().maxFallSpeed;
	}

	float currentY = worldTransform_.translation_.y;
	float nextY = currentY + fallSpeed_;

	float currentBottom = currentY - GetParameters().height / 2.0f;
	float nextBottom = nextY - GetParameters().height / 2.0f;

	bool landed = false;

	if (mapChipField_) {
		for (uint32_t y = 0; y < mapChipField_->GetNumBlockVertical(); ++y) {
			for (uint32_t x = 0; x < mapChipField_->GetNumBlockHorizontal(); ++x) {

				if (mapChipField_->GetMapChipTypeByIndex(x, y) != MapChipType::kBlock) {
					continue;
				}

				MapChipField::Rect rect = mapChipField_->GetRectByIndex(x, y);

				float enemyLeft = worldTransform_.translation_.x - GetParameters().width / 2.0f;
				float enemyRight = worldTransform_.translation_.x + GetParameters().width / 2.0f;

				if (enemyRight <= rect.left || enemyLeft >= rect.right) {
					continue;
				}

				if (currentBottom >= rect.top && nextBottom <= rect.top) {
					worldTransform_.translation_.y = rect.top + GetParameters().height / 2.0f;
					fallSpeed_ = 0.0f;
					landed = true;
					break;
				}
			}

			if (landed) {
				break;
			}
		}
	}

	// 着地していなければ落下を続ける
	if (!landed) {
		worldTransform_.translation_.y = nextY;
	} else {
		ChangeState(std::make_unique<EnemyMovingState>());
	}

	// マップの外まで落ちた場合
	if (worldTransform_.translation_.y < GetParameters().fallDeathY) {
		isDead_ = true;
		ChangeState(std::make_unique<EnemyDeadState>());
	}

	return false;
}

// 落下状態
bool EnemyFallingState::Update(Enemy& enemy, const Player* player) {
	(void)player;
	return enemy.UpdateFallingState();
}

// 死亡状態の処理
bool Enemy::UpdateDeadState() { return false; }

// 死亡状態
bool EnemyDeadState::Update(Enemy& enemy, const Player* player) {
	(void)player;
	return enemy.UpdateDeadState();
}

void Enemy::ChangeState(std::unique_ptr<EnemyState> newState) {
	state_ = std::move(newState);
	stateTimer_ = 0.0f;
}