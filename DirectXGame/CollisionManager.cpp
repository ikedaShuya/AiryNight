#include "CollisionManager.h"
#include "Math.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

namespace {
constexpr int kChargedParticleCount = 32;
constexpr float kChargedShockwaveRadius = 0.45f;
constexpr float kChargedParticleBaseSpeed = 0.22f;
constexpr float kChargedParticleScale = 0.22f;
} // namespace

// キャラクター同士の当たり判定
bool CollisionManager::IsCharacterCollision(const Character& characterA, const Character& characterB) {

	AABB aabbA = characterA.GetAABB();
	AABB aabbB = characterB.GetAABB();

	return IsCollision(aabbA, aabbB);
}

// キャラクター同士の衝突処理
void CollisionManager::CheckCharacterCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies) {

	for (const auto& enemyPtr : enemies) {
		if (!enemyPtr) {
			continue;
		}

		Enemy* enemy = enemyPtr.get();

		if (IsCharacterCollision(*player, *enemy)) {
			player->OnCollision(enemy);
			enemy->OnCollision(player);
		}
	}
}

// 剣と敵の攻撃判定
bool CollisionManager::CheckAttackCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies, ParticleManager* particleManager, ParticleManager* deathParticleManager) {

	if (!player->IsAttacking()) {
		return false;
	}

	const bool isCharged = player->IsChargedAttack();
	const int attackDamage = player->GetAttackDamage();

	bool chargedHit = false;
	AABB attackAABB = player->GetSwordAABB();

	for (const auto& enemyPtr : enemies) {
		if (!enemyPtr) {
			continue;
		}

		Enemy* enemy = enemyPtr.get();
		AABB enemyAABB = enemy->GetAABB();

		if (!IsCollision(attackAABB, enemyAABB)) {
			continue;
		}

		if (player->HasHitEnemy(enemy)) {
			continue;
		}

		if (!enemy->OnHit(player, attackDamage, isCharged)) {
			continue;
		}

		// 溜め攻撃が命中したらヒットストップを発生させる
		if (isCharged) {
			chargedHit = true;
		}

		player->RegisterHitEnemy(enemy);

		const Vector3 position = enemy->GetWorldPosition();

		if (enemy->IsDead()) {
			CreateDeathEffects(deathParticleManager, position);
		} else {
			CreateAttackEffects(particleManager, position, isCharged);
		}
	}

	return chargedHit;
}

// 攻撃エフェクト生成
void CollisionManager::CreateAttackEffects(ParticleManager* particleManager, const Vector3& position, bool isCharged) {

	// 通常攻撃の火花
	for (int i = 0; i < attackSettings_.count; i++) {
		float angle = (2.0f * PI * i) / attackSettings_.count;
		float speed = attackSettings_.minSpeed + static_cast<float>(rand() % 100) / 100.0f * (attackSettings_.maxSpeed - attackSettings_.minSpeed);

		Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed, (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.04f};

		Vector3 acceleration = {-velocity.x * attackSettings_.accelerationRate, -velocity.y * attackSettings_.accelerationRate, 0.0f};

		float particleScale = attackSettings_.minScale + static_cast<float>(rand() % 100) / 100.0f * (attackSettings_.maxScale - attackSettings_.minScale);

		Vector3 scale = {particleScale * 4.0f, particleScale * 0.7f, particleScale * 0.7f};

		Vector3 rotationVelocity = {attackSettings_.rotationSpeedX, attackSettings_.rotationSpeedY, attackSettings_.rotationSpeedZ};

		int lifeTime = attackSettings_.minLifeTime + rand() % (attackSettings_.maxLifeTime - attackSettings_.minLifeTime + 1);

		particleManager->AddParticle(position, velocity, acceleration, scale, rotationVelocity, lifeTime);
	}

	if (!isCharged) {
		return;
	}

	// 溜め攻撃の大きな衝撃波
	for (int i = 0; i < kChargedParticleCount; i++) {
		float angle = (2.0f * PI * static_cast<float>(i)) / kChargedParticleCount;
		float speed = kChargedParticleBaseSpeed + static_cast<float>(rand() % 100) / 500.0f;

		Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed, (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.12f};

		Vector3 acceleration = {-velocity.x * 0.018f, -velocity.y * 0.018f, -velocity.z * 0.018f};

		float particleScale = kChargedParticleScale + static_cast<float>(rand() % 100) / 500.0f;

		Vector3 scale = {particleScale * 5.0f, particleScale * 0.45f, particleScale * 0.45f};

		Vector3 rotationVelocity = {0.2f, 0.3f, 0.35f};

		particleManager->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 40 + rand() % 16);
	}

	// 円形衝撃波
	for (int i = 0; i < kChargedParticleCount; i++) {
		float angle = (2.0f * PI * static_cast<float>(i)) / kChargedParticleCount;
		float radius = kChargedShockwaveRadius;

		Vector3 shockPosition = {position.x + std::cos(angle) * radius, position.y + std::sin(angle) * radius, position.z};

		float speed = 0.12f;

		Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed, 0.0f};

		Vector3 acceleration = {-velocity.x * 0.01f, -velocity.y * 0.01f, 0.0f};

		Vector3 scale = {0.12f, 0.12f, 0.12f};
		Vector3 rotationVelocity = {0.0f, 0.0f, 0.0f};

		particleManager->AddParticle(shockPosition, velocity, acceleration, scale, rotationVelocity, 20);
	}
}

// 敵撃破エフェクト生成
void CollisionManager::CreateDeathEffects(ParticleManager* particleManager, const Vector3& position) {

	for (int i = 0; i < deathSettings_.count; i++) {

		float angle = (2.0f * PI * i) / deathSettings_.count;
		angle += (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.5f;

		float speed = deathSettings_.minSpeed + static_cast<float>(rand() % 100) / 100.0f * (deathSettings_.maxSpeed - deathSettings_.minSpeed);

		Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed + 0.025f, (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.12f};

		Vector3 acceleration = {-velocity.x * deathSettings_.accelerationRate, deathSettings_.upwardAcceleration, -velocity.z * deathSettings_.accelerationRate};

		float particleScale = deathSettings_.minScale + static_cast<float>(rand() % 100) / 100.0f * (deathSettings_.maxScale - deathSettings_.minScale);

		Vector3 scale = {particleScale, particleScale, particleScale};

		Vector3 rotationVelocity = {
		    static_cast<float>(rand() % 100) / 100.0f * deathSettings_.rotationSpeed, static_cast<float>(rand() % 100) / 100.0f * deathSettings_.rotationSpeed,
		    static_cast<float>(rand() % 100) / 100.0f * deathSettings_.rotationSpeed};

		int lifeTime = deathSettings_.lifeTime + (i % 3) * 10;

		particleManager->AddParticle(position, velocity, acceleration, scale, rotationVelocity, lifeTime);
	}
}

bool CollisionManager::CheckAllCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies, ParticleManager* particleManager, ParticleManager* deathParticleManager) {

	if (!player) {
		return false;
	}

	CheckCharacterCollisions(player, enemies);

	return CheckAttackCollisions(player, enemies, particleManager, deathParticleManager);
}