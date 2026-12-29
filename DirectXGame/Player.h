#pragma once

// ============================================================
// インクルード
// ============================================================
#include "Character.h"
#include "KamataEngine.h"
#include "Math.h"
#include "PlayerState.h"

#include <memory>
#include <vector>
#include <array>

// ============================================================
// 前方宣言
// ============================================================
class MapChipField;
class Enemy;
class ParticleManager;
class DashAfterimage;
class PlayerHpObserver;

// ============================================================
// Player
// ============================================================
class Player : public Character {
public:
	// --------------------------------------------------------
	// 1. 基本機能
	// --------------------------------------------------------
	void Initialize(KamataEngine::Model* model, KamataEngine::Model* swordModel, KamataEngine::Camera* camera, const KamataEngine::Vector3& position);

	void Update();
	void UpdatePlayerAction();
	void Draw() override;
	bool DrawDebugGui();

	// --------------------------------------------------------
	// 2. 位置・移動
	// --------------------------------------------------------
	enum class LRDirection {
		kRight,
		kLeft,
	};

	void SetPosition(const KamataEngine::Vector3& position);
	void ResetForRestart(const KamataEngine::Vector3& position);
	void UpdateMovement();

	KamataEngine::Vector3 GetWorldPosition() const override;

	const KamataEngine::WorldTransform& GetWorldTransform() const { return worldTransform_; }

	const KamataEngine::Vector3& GetVelocity() const { return velocity_; }

	LRDirection GetLRDirection() const { return lrDirection_; }

	// --------------------------------------------------------
	// 3. 状態取得
	// --------------------------------------------------------
	bool IsDead() const { return hp_ <= 0; }

	bool IsAttacking() const { return isAttacking_; }

	bool IsChargedAttack() const { return isChargedAttack_; }

	int GetHp() const { return hp_; }

	int GetAttackComboStep() const { return comboStep_; }

	// --------------------------------------------------------
	// 4. 当たり判定
	// --------------------------------------------------------
	AABB GetAABB() const override;
	AABB GetSwordAABB() const;

	void OnCollision(const Enemy* enemy);

	bool HasHitEnemy(const Enemy* enemy) const;
	void RegisterHitEnemy(Enemy* enemy);

	// --------------------------------------------------------
	// 5. 攻撃・ダメージ
	// --------------------------------------------------------
	void UpdateAttack() { ProcessAttack(); }

	int GetAttackDamage() const { return isChargedAttack_ ? playerAttackDamage_ * 2 : playerAttackDamage_; }

	int GetContactDamage() const { return contactDamage_; }

	int GetPlayerAttackDamage() const { return playerAttackDamage_; }

	void SetContactDamage(int damage) { contactDamage_ = damage; }

	void SetPlayerAttackDamage(int damage) { playerAttackDamage_ = damage; }

	// --------------------------------------------------------
	// 6. 操作要求
	// --------------------------------------------------------
	void SetControllable(bool controllable) { isControllable_ = controllable; }

	void RequestMoveLeft() { requestMoveLeft_ = true; }

	void RequestMoveRight() { requestMoveRight_ = true; }

	void RequestJump() { requestJump_ = true; }

	void RequestDash() { requestDash_ = true; }

	// --------------------------------------------------------
	// 7. 外部オブジェクトとの接続
	// --------------------------------------------------------
	void SetMapChipField(MapChipField* mapChipField) { mapChipField_ = mapChipField; }

	void SetDashAfterimage(DashAfterimage* afterimage) { dashAfterimage_ = afterimage; }

	void SetChargeParticleManager(ParticleManager* particleManager) { chargeParticleManager_ = particleManager; }

	void AddHpObserver(PlayerHpObserver* observer);

private:

	void ResetDebugParameters();

	void UpdateChargeParticles();
	void CreateChargeReleaseParticles();

	// ========================================================
	// 内部処理
	// ========================================================

	void UpdateTransform();
	void UpdateStoppedState();

	// --------------------------------------------------------
	// 8. 内部データ型
	// --------------------------------------------------------
	struct CollisionMapInfo {
		bool ceiling = false;
		bool landing = false;
		bool hitWall = false;
		bool hitRightWall = false;
		bool hitLeftWall = false;
		KamataEngine::Vector3 move{};
	};

	enum Corner { kRightBottom, kLeftBottom, kRightTop, kLeftTop, kNumCorner };

	// --------------------------------------------------------
	// 9. 入力・移動処理
	// --------------------------------------------------------
	void InputHorizontal();
	void InputMove();

	void ProcessJump();
	void ProcessDash();

	void ApplyGravity();

	void UpdateInput();

	// --------------------------------------------------------
	// 10. マップ衝突処理
	// --------------------------------------------------------
	void CheckMapCollision(CollisionMapInfo& info);
	void CheckMapCollisionUp(CollisionMapInfo& info);
	void CheckMapCollisionDown(CollisionMapInfo& info);
	void CheckMapCollisionRight(CollisionMapInfo& info);
	void CheckMapCollisionLeft(CollisionMapInfo& info);

	KamataEngine::Vector3 CornerPosition(const KamataEngine::Vector3& center, Corner corner);

	std::array<KamataEngine::Vector3, kNumCorner> GetMovedCornerPositions(const KamataEngine::Vector3& move);

	// ブロックの境界に接触しているか判定
	bool IsBlockEdge(const KamataEngine::Vector3& position, int offsetX, int offsetY);

	bool IsAnyBlockEdge(const KamataEngine::Vector3& first, const KamataEngine::Vector3& second, int offsetX, int offsetY);

	void UpdateOnGround(const CollisionMapInfo& info);
	void UpdateOnWall(const CollisionMapInfo& info);

	// --------------------------------------------------------
	// 11. 攻撃・ダメージ処理
	// --------------------------------------------------------
	void ProcessAttack();
	void StartAttack(bool charged);
	void TakeDamage(int damage);

	// ========================================================
	// メンバ変数
	// ========================================================

	// --------------------------------------------------------
	// 12. モデル・カメラ
	// --------------------------------------------------------
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Model* modelSword_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;

	// --------------------------------------------------------
	// 13. 移動・物理
	// --------------------------------------------------------
	KamataEngine::Vector3 velocity_{};

	// 地上移動
	float acceleration_ = 0.045f;
	float attenuation_ = 0.22f;
	float limitRunSpeed_ = 0.22f;

	// 空中移動
	static constexpr float kAirAcceleration = 0.035f;
	static constexpr float kAirAttenuation = 0.04f;

	// 重力
	float gravityAcceleration_ = 0.040f;
	float limitFallSpeed_ = 0.48f;

	float groundSearchHeight_ = 0.06f;
	bool onGround_ = false;

	// --------------------------------------------------------
	// 14. 向き・旋回
	// --------------------------------------------------------
	LRDirection lrDirection_ = LRDirection::kRight;

	float turnFirstRotationY_ = 0.0f;
	float turnTimer_ = 0.0f;
	float timeTurn_ = 0.16f;

	// --------------------------------------------------------
	// 15. マップ・当たり判定
	// --------------------------------------------------------
	float width_ = 0.8f;
	float height_ = 0.8f;

	MapChipField* mapChipField_ = nullptr;

	float attenuationLanding_ = 0.03f;
	float attenuationWall_ = 0.2f;
	float collisionBlank_ = 0.04f;

	// --------------------------------------------------------
	// 16. 壁滑り・壁ジャンプ
	// --------------------------------------------------------
	static constexpr float kWallSlideSpeed = 0.12f;
	static constexpr float kWallJumpSpeed = 0.30f;
	static constexpr float kWallJumpPower = 0.55f;

	static constexpr int kWallJumpLockFrame = 8;

	bool isTouchingRightWall_ = false;
	bool isTouchingLeftWall_ = false;
	int wallJumpLockTimer_ = 0;

	float wallFallRate_ = 0.9f;

	// --------------------------------------------------------
	// 17. ジャンプ
	// --------------------------------------------------------
	int jumpBufferTimer_ = 0;
	int jumpBufferFrame_ = 8;

	int jumpCount_ = 0;
	int maxJumpCount_ = 2;

	float jumpAcceleration_ = 0.52f;
	float secondJumpFallRate_ = 0.98f;
	float secondJumpPowerRate_ = 1.0f;

	// --------------------------------------------------------
	// 18. ダッシュ
	// --------------------------------------------------------
	bool requestDash_ = false;

	int dashTimer_ = 0;
	int dashCoolTime_ = 0;

	static constexpr int kDashFrame = 14;
	static constexpr int kDashCoolTime = 35;
	static constexpr float kDashSpeed = 0.38f;

	int dashEndTimer_ = 0;
	static constexpr int kDashEndFrame = 10;

	DashAfterimage* dashAfterimage_ = nullptr;
	int dashAfterimageTimer_ = 0;

	// --------------------------------------------------------
	// 19. 近接攻撃・コンボ
	// --------------------------------------------------------
	bool isAttacking_ = false;
	bool attackStartedInAir_ = false;

	int attackTimer_ = 0;
	int attackFrame_ = 12;

	int comboStep_ = 0;
	bool comboQueued_ = false;

	static constexpr int kMaxComboStep = 3;
	static constexpr int kComboInputWindow = 6;

	std::vector<Enemy*> hitEnemies_;

	float attackWidth_ = 1.6f;
	float attackHeight_ = 1.6f;
	float attackOffset_ = 0.7f;

	// --------------------------------------------------------
	// 20. 溜め攻撃
	// --------------------------------------------------------
	bool isChargingAttack_ = false;
	bool requestChargedAttack_ = false;
	bool isChargedAttack_ = false;
	bool wasJPressed_ = false;

	int chargeTimer_ = 0;

	static constexpr int kChargeMinFrame = 12;
	static constexpr int kChargeMaxFrame = 30;
	static constexpr int kChargedAttackFrame = 18;

	ParticleManager* chargeParticleManager_ = nullptr;

	// --------------------------------------------------------
	// 21. 剣
	// --------------------------------------------------------
	KamataEngine::WorldTransform swordWorldTransform_;

	KamataEngine::Vector3 swordScale_{};

	float swordOffsetX_ = 1.3f;

	float swordHitboxLength_ = 1.0f;
	float swordHitboxWidth_ = 0.3f;
	float swordHitboxHeight_ = 0.8f;
	float swordHitboxDepth_ = 0.15f;
	float swordHitboxCenterRate_ = 0.25f;

	// --------------------------------------------------------
	// 22. HP・ダメージ
	// --------------------------------------------------------
	int hp_ = 20;
	int maxHp_ = 20;

	int damageCoolTime_ = 0;
	int damageCoolTimeFrame_ = 60;

	int contactDamage_ = 4;
	int playerAttackDamage_ = 1;

	// --------------------------------------------------------
	// 23. 操作・状態管理
	// --------------------------------------------------------
	bool isControllable_ = true;

	bool requestMoveLeft_ = false;
	bool requestMoveRight_ = false;
	bool requestJump_ = false;
	bool requestAttack_ = false;

	std::unique_ptr<PlayerState> state_;

	// --------------------------------------------------------
	// 24. HP監視
	// --------------------------------------------------------
	std::vector<PlayerHpObserver*> observers_;
};