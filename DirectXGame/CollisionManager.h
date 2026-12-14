#pragma once

#include "Enemy.h"
#include "ParticleManager.h"
#include "Player.h"
#include <list>
#include <memory>

class CollisionManager {
public:
	bool CheckAllCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies, ParticleManager* particleManager, ParticleManager* deathParticleManager);

	// 攻撃パーティクルの設定
	struct AttackParticleSettings {
		int count = 12;
		float minSpeed = 0.08f;
		float maxSpeed = 0.18f;
		float minScale = 0.12f;
		float maxScale = 0.245f;
		int minLifeTime = 30;
		int maxLifeTime = 45;

		float accelerationRate = 0.02f;
		float rotationSpeedX = 0.1f;
		float rotationSpeedY = 0.2f;
		float rotationSpeedZ = 0.15f;
	};

	// 敵撃破パーティクルの設定
	struct DeathParticleSettings {
		int count = 45;
		float minSpeed = 0.06f;
		float maxSpeed = 0.16f;
		float minScale = 0.10f;
		float maxScale = 0.385f;
		int lifeTime = 45;

		float accelerationRate = 0.015f;
		float upwardAcceleration = 0.0003f;
		float rotationSpeed = 1.0f;
	};

	AttackParticleSettings& GetAttackSettings() { return attackSettings_; }
	DeathParticleSettings& GetDeathSettings() { return deathSettings_; }

	const AttackParticleSettings& GetAttackSettings() const { return attackSettings_; }

	const DeathParticleSettings& GetDeathSettings() const { return deathSettings_; }

private:

	AttackParticleSettings attackSettings_;
	DeathParticleSettings deathSettings_;

	// キャラクター同士の当たり判定
	bool IsCharacterCollision(const Character& characterA, const Character& characterB);

	// 攻撃エフェクト生成
	void CreateAttackEffects(ParticleManager* particleManager, const KamataEngine::Vector3& position, bool isCharged);

	// 敵撃破エフェクト生成
	void CreateDeathEffects(ParticleManager* particleManager, const KamataEngine::Vector3& position);

	// キャラクター同士の衝突処理
	void CheckCharacterCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies);

	// 剣と敵の攻撃判定
	bool CheckAttackCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies, ParticleManager* particleManager, ParticleManager* deathParticleManager);
};