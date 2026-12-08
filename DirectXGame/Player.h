#pragma once
#include "KamataEngine.h"
#include "Math.h"
#include "Character.h"
#include "PlayerState.h"
#include "PlayerHpObserver.h"
#include "DashAfterimage.h"
#include <vector>
#include <memory>

class MapChipField;

class Enemy;

class ParticleManager;

/// <summary>
/// 自キャラ
/// </summary>
class Player : public Character {
public:
	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(KamataEngine::Model* model, KamataEngine::Model* swordModel, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);

	/// <summary>
	/// 更新
	/// </summary>
	void Update();

	/// <summary>
	/// 描画
	/// </summary>
	void Draw() override;
	
	// 左右
	enum class LRDirection {
		kRight,
		kLeft,
	};

	void SetMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; }

	void SetDashAfterimage(DashAfterimage* afterimage) { dashAfterimage_ = afterimage; }

	const KamataEngine::WorldTransform& GetWorldTransform() const { return worldTransform_; }

	const KamataEngine::Vector3& GetVelocity() const { return velocity_; }

	// ワールド座標を取得
	KamataEngine::Vector3 GetWorldPosition() const override;

	// AABBを取得
	AABB GetAABB() const override;

	// 衝突応答
	void OnCollision(const Enemy* enemy);

	// 攻撃判定AABBを取得
	AABB GetAttackAABB() const;

	LRDirection GetLRDirection() const { return lrDirection_; }

	AABB GetSwordAABB() const;

	bool IsAttacking() const { return isAttacking_; }
	bool IsDashing() const { return dashTimer_ > 0; }

	int GetAttackComboStep() const { return comboStep_; }

	bool HasHitEnemy(const Enemy* enemy) const;
	void RegisterHitEnemy(Enemy* enemy);

	// 攻撃処理を更新
	void UpdateAttack() { ProcessAttack(); }

	// 移動・物理処理を更新
	void UpdateMovement();

	int GetHp() const { return hp_; }
	int GetMaxHp() const { return maxHp_; }

	KamataEngine::Vector3 GetHeadWorldPosition() const;

	bool IsDead() const { return hp_ <= 0; }

	// プレイヤー操作の許可
	void SetControllable(bool controllable) { isControllable_ = controllable; }

	// コマンドからの操作要求
	void RequestMoveLeft() { requestMoveLeft_ = true; }
	void RequestMoveRight() { requestMoveRight_ = true; }
	void RequestJump() { requestJump_ = true; }
	void RequestAttack() { requestAttack_ = true; }
	void RequestDash() { requestDash_ = true; }

	// プレイヤーの位置を変更
	void SetPosition(const KamataEngine::Vector3& position) {
		worldTransform_.translation_ = position;
		velocity_ = {};
		onGround_ = false;
		jumpCount_ = 0;
		jumpBufferTimer_ = 0;
		isAttacking_ = false;
		attackTimer_ = 0;
		requestDash_ = false;
		dashTimer_ = 0;
		dashCoolTime_ = 0;
		dashEndTimer_ = 0;
		isTouchingRightWall_ = false;
		isTouchingLeftWall_ = false;
		wallJumpLockTimer_ = 0;
		isAttacking_ = false;
		attackTimer_ = 0;
		comboStep_ = 0;
		comboQueued_ = false;
		hitEnemies_.clear();
		attackStartedInAir_ = false;
		isChargingAttack_ = false;
		requestChargedAttack_ = false;
		isChargedAttack_ = false;
		wasJPressed_ = false;
		chargeTimer_ = 0;
	}

	// ゲーム再スタート時の初期化
	void ResetForRestart(const KamataEngine::Vector3& position);

	// HP監視オブザーバーを登録
	void AddHpObserver(PlayerHpObserver* observer) {
		if (observer == nullptr) {
			return;
		}

		observers_.push_back(observer);
		observer->OnHpChanged(hp_, maxHp_);
	}

	// 溜め攻撃中か
	bool IsChargedAttack() const { return isChargedAttack_; }

	// 攻撃ダメージ
	int GetAttackDamage() const { return isChargedAttack_ ? playerAttackDamage_ * 2 : playerAttackDamage_; }

	// 溜め攻撃用パーティクルを設定
	void SetChargeParticleManager(ParticleManager* particleManager) { chargeParticleManager_ = particleManager; }

	// デバッグ用GUI
	bool DrawDebugGui();

	// Combat Debug用
	int GetContactDamage() const { return contactDamage_; }
	int GetPlayerAttackDamage() const { return playerAttackDamage_; }

	void SetContactDamage(int damage) { contactDamage_ = damage; }
	void SetPlayerAttackDamage(int damage) { playerAttackDamage_ = damage; }

private:

	// ============================
	// 内部処理
	// ============================

	// マップとの当たり判定情報
	struct CollisionMapInfo {
		bool ceiling = false;
		bool landing = false;
		bool hitWall = false;
		bool hitRightWall = false;
		bool hitLeftWall = false;
		KamataEngine::Vector3 move{};
	};

	// 角
	enum Corner {
		kRightBottom, // 右下
		kLeftBottom,  // 左下
		kRightTop,    // 右上
		kLeftTop,     // 左上

		kNumCorner // 要素数
	};

	// プレイヤーの横移動入力を処理する
	void InputHorizontal();

	// 移動入力
	void InputMove();

	// ジャンプ処理
	void ProcessJump();

	// 壁ジャンプ処理
	void ProcessWallJump();

	// ダッシュ処理
	void ProcessDash();

	// 重力による落下処理
	void ApplyGravity();

	// マップ衝突判定
	void CheckMapCollision(CollisionMapInfo& info);

	void CheckMapCollisionUp(CollisionMapInfo& info);
	void CheckMapCollisionDown(CollisionMapInfo& info);
	void CheckMapCollisionRight(CollisionMapInfo& info);
	void CheckMapCollisionLeft(CollisionMapInfo& info);

	// 角の位置を取得
	KamataEngine::Vector3 CornerPosition(const KamataEngine::Vector3& center, Corner corner);

	// 接地状態の切り替え
	void UpdateOnGround(const CollisionMapInfo& info);

	// 壁に接触している場合の処理
	void UpdateOnWall(const CollisionMapInfo& info);

	// 近接攻撃
	void ProcessAttack();

	// ダメージ処理
	void TakeDamage(int damage);

	// ============================
	// モデル・カメラ関連
	// ============================

	// ワールド変換
	KamataEngine::WorldTransform worldTransform_;

	// モデル
	KamataEngine::Model* model_ = nullptr;      // プレイヤー
	KamataEngine::Model* modelSword_ = nullptr; // 剣

	// カメラ
	KamataEngine::Camera* camera_ = nullptr;

	// ============================
	// 移動・物理パラメータ
	// ============================

	// 移動速度
	KamataEngine::Vector3 velocity_ = {};

	// 加速・減衰
	float acceleration_ = 0.045f;
	float attenuation_ = 0.22f;
	float limitRunSpeed_ = 0.22f;

	// 空中移動
	static inline const float kAirAcceleration = 0.035f;
	static inline const float kAirAttenuation = 0.04f;

	// 重力・ジャンプ
	float gravityAcceleration_ = 0.040f;
	float limitFallSpeed_ = 0.48f;
	float jumpAcceleration_ = 0.52f;

	// 接地判定
	static inline const float kGroundHeight = 1.0f;
	float groundSearchHeight_ = 0.06f;

	bool onGround_ = false;

	// ============================
	// 旋回処理
	// ============================

	LRDirection lrDirection_ = LRDirection::kRight;

	// 旋回制御
	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;
	float timeTurn_ = 0.16f;

	// ============================
	// 当たり判定・フィールド
	// ============================

	// キャラクターサイズ
	float width_ = 0.8f;
	float height_ = 0.8f;

	// フィールド
	MapChipField* mapChipField_ = nullptr;

	// 接触時減衰
	float attenuationLanding_ = 0.03f;
	float attenuationWall_ = 0.2f;

	// 壁滑り・壁ジャンプ
	static inline const float kWallSlideSpeed = 0.12f;
	static inline const float kWallJumpSpeed = 0.30f;
	static inline const float kWallJumpPower = 0.55f;

	static constexpr int kWallJumpLockFrame = 8;

	bool isTouchingRightWall_ = false;
	bool isTouchingLeftWall_ = false;
	int wallJumpLockTimer_ = 0;

	// ============================
	// ジャンプ関連
	// ============================

	int jumpBufferTimer_ = 0;
	int jumpBufferFrame_ = 8;

	// ジャンプ回数
	int jumpCount_ = 0;
	int maxJumpCount_ = 2;

	// ============================
	// ダッシュ関連
	// ============================

	bool requestDash_ = false;

	int dashTimer_ = 0;
	int dashCoolTime_ = 0;

	static constexpr int kDashFrame = 14;
	static constexpr int kDashCoolTime = 35;

	static inline const float kDashSpeed = 0.38f;

	// ============================
	// 近接攻撃関連
	// ============================

	// 攻撃状態
	bool isAttacking_ = false;

	// 溜め攻撃
	bool isChargingAttack_ = false;
	bool requestChargedAttack_ = false;
	bool isChargedAttack_ = false;
	bool wasJPressed_ = false;

	int chargeTimer_ = 0;

	static constexpr int kChargeMinFrame = 12;
	static constexpr int kChargeMaxFrame = 30;
	static constexpr int kChargedAttackFrame = 18;

	// 攻撃開始時に空中だったか
	bool attackStartedInAir_ = false;

	// 攻撃タイマー
	int attackTimer_ = 0;
	int attackFrame_ = 12;

	// コンボ
	int comboStep_ = 0;
	bool comboQueued_ = false;
	static constexpr int kMaxComboStep = 3;
	static constexpr int kComboInputWindow = 6;

	// この攻撃段階ですでに当たった敵
	std::vector<Enemy*> hitEnemies_;

	// 攻撃判定
	float attackWidth_ = 1.6f;
	float attackHeight_ = 1.6f;
	float attackOffset_ = 0.7f;

	// 攻撃開始時の姿勢保存
	float attackStartPosX_ = 0.0f;
	float attackStartRotationX_ = 0.0f;

	// ============================
	// 剣関連
	// ============================

	// ワールド変換
	KamataEngine::WorldTransform swordWorldTransform_;

	KamataEngine::Vector3 swordStartRotation_{};
	KamataEngine::Vector3 swordStartTranslation_{};
	KamataEngine::Vector3 swordScale_{};

	// ============================
	// HP・ダメージ
	// ============================

	int hp_ = 20;
	int maxHp_ = 20;

	// ダメージ無敵時間
	int damageCoolTime_ = 0;
	int damageCoolTimeFrame_ = 60;

	// 操作可能か
	bool isControllable_ = true;

	// コマンドからの操作要求フラグ
	bool requestMoveLeft_ = false;
	bool requestMoveRight_ = false;
	bool requestJump_ = false;
	bool requestAttack_ = false;

	// 現在の状態
	std::unique_ptr<PlayerState> state_;

	// HP監視オブザーバー
	std::vector<PlayerHpObserver*> observers_;

	// ダッシュ残像
	DashAfterimage* dashAfterimage_ = nullptr;
	int dashAfterimageTimer_ = 0;

	// ダッシュ終了後の減速
	int dashEndTimer_ = 0;
	static constexpr int kDashEndFrame = 10;

	ParticleManager* chargeParticleManager_ = nullptr;

	// 戦闘パラメータ
	int contactDamage_ = 4;
	int playerAttackDamage_ = 1;

	float swordOffsetX_ = 1.3f;

	float secondJumpFallRate_ = 0.98f;

	// 衝突・ジャンプ補正
	float collisionBlank_ = 0.04f;
	float wallFallRate_ = 0.9f;
	float secondJumpPowerRate_ = 1.0f;

	// 剣の攻撃判定
	float swordHitboxLength_ = 1.0f;
	float swordHitboxWidth_ = 0.3f;
	float swordHitboxHeight_ = 0.8f;
	float swordHitboxDepth_ = 0.15f;
	float swordHitboxCenterRate_ = 0.25f;
};