#pragma once

#include "Character.h"
#include "EnemyMovementStrategy.h"
#include "EnemyState.h"
#include "KamataEngine.h"
#include "Math.h"

#include <memory>

class Player;
class MapChipField;

// ============================
// 敵の共通パラメータ
// ============================

struct EnemyParameters {
	// 移動
	float walkSpeed = 0.02f;
	float moveDuration = 2.0f;
	float waitDuration = 1.0f;

	// サイズ・衝突
	float width = 0.8f;
	float height = 0.8f;
	float blank = 0.04f;
	float floorAheadDistance = 0.15f;

	// 落下
	float gravity = 0.02f;
	float maxFallSpeed = 0.42f;
	float fallDeathY = -10.0f;

	// HP・ダメージ
	int maxHp = 3;
	int invincibleFrame = 20;

	// ノックバック
	float knockbackAttenuation = 0.85f;
	float knockbackPower = 0.25f;
	float knockbackTurnThreshold = 0.01f;
	float comboFinishKnockbackMultiplier = 2.0f;
	float chargedKnockbackMultiplier = 2.5f;

	// 待機・移動アニメーション
	float baseAngle = -1.5f;
	float neckRollAngle = 1.0f;
	float neckRollSpeed = 4.0f;
	float neckNodAngle = 0.3f;
	float neckNodSpeed = 2.0f;
	float bodySwayAmount = 0.01f;
	float bodySwaySpeed = 0.8f;
	float returnSpeed = 0.12f;
};

/// <summary>
/// 敵
/// </summary>
class Enemy : public Character {
public:
	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);

	// ============================
	// 設定・取得
	// ============================

	// マップチップフィールドを設定
	void SetMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; }

	// 移動戦略を設定
	void SetMovementStrategy(std::unique_ptr<EnemyMovementStrategy> strategy) { movementStrategy_ = std::move(strategy); }

	// 移動速度を取得
	float GetVelocityX() const { return velocity_.x; }

	// 移動戦略から速度を取得
	float GetMoveVelocityX(const Player* player) const {
		if (movementStrategy_) {
			return movementStrategy_->GetMoveVelocityX(*this, player);
		}

		return velocity_.x;
	}

	// 歩行速度を取得
	float GetWalkSpeed() const { return GetParameters().walkSpeed; }

	// 進行方向を反転
	void ReverseVelocityX() { velocity_.x *= -1.0f; }

	// 壁にぶつかったときの移動処理
	void OnMovementWallHit() {
		if (movementStrategy_) {
			movementStrategy_->OnWallHit(*this);
		} else {
			ReverseVelocityX();
		}
	}

	// 敵の共通パラメータ
	static EnemyParameters& GetParameters() {
		static EnemyParameters parameters;
		return parameters;
	}

	void SetMaxHp(int maxHp) { hp_ = maxHp; }

	// ============================
	// 更新・描画
	// ============================

	void Update(const Player* player);

	void Draw() override;

	KamataEngine::Vector3 GetWorldPosition() const override;
	AABB GetAABB() const override;

	// 衝突応答
	void OnCollision(const Player* player);

	// 攻撃を受けたとき
	bool OnHit(const Player* player, int damage = 1, bool isChargedAttack = false);

	// デスフラグのgetter
	bool IsDead() const { return isDead_; }

	// ============================
	// 状態更新
	// ============================

	bool UpdateMovingState(const Player* player);
	bool UpdateWaitingState();
	bool UpdateFallingState();
	bool UpdateDeadState();

private:
	// ============================
	// 内部処理
	// ============================

	// 敵の剣との当たり判定
	void CheckHitByPlayerSword(const Player* player);

	// 状態変更
	void ChangeState(std::unique_ptr<EnemyState> newState);

	// 左右の壁との当たり判定
	void CheckMapCollisionX(float& moveX);

	// 進行方向の先に床があるか確認
	bool HasFloorAhead(float moveX);

	// ============================
	// メンバ変数
	// ============================

	// ワールド・モデル・カメラ
	KamataEngine::WorldTransform worldTransform_{};
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;
	MapChipField* mapChipField_ = nullptr;

	// 移動
	KamataEngine::Vector3 velocity_ = {};

	// 歩行アニメーション
	static inline const float kWalkMotionAngleStart = 0.0f;
	static inline const float kWalkMotionAngleEnd = 30.0f;
	static inline const float kWalkMotionTime = 1.0f;
	float walkTimer_ = 0.0f;

	// 落下
	bool isFalling_ = false;
	float fallSpeed_ = 0.0f;

	// HP・ダメージ	
	int hp_ = 3;
	bool isDead_ = false;
	int invincibleTimer_ = 0;
	KamataEngine::Vector3 knockbackVelocity_{0, 0, 0};

	// AI・状態管理
	std::unique_ptr<EnemyState> state_;
	std::unique_ptr<EnemyMovementStrategy> movementStrategy_;
	float stateTimer_ = 0.0f;
};