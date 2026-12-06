#include "CollisionManager.h"
#include "Math.h"
#include <cmath>
#include <cstdlib>

using namespace KamataEngine;

// キャラクター同士の当たり判定
bool CollisionManager::IsCharacterCollision(const Character& characterA, const Character& characterB) {

	AABB aabbA = characterA.GetAABB();
	AABB aabbB = characterB.GetAABB();

	return IsCollision(aabbA, aabbB);
}

void CollisionManager::CheckAllCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies, ParticleManager* particleManager, ParticleManager* deathParticleManager) {

	if (!player) {
		return;
	}

	for (const std::unique_ptr<Enemy>& enemyPtr : enemies) {
		Enemy* enemy = enemyPtr.get();
		if (!enemy) {
			continue;
		}

		if (IsCharacterCollision(*player, *enemy)) {
			player->OnCollision(enemy);
			enemy->OnCollision(player);
		}
	}

	// 近接攻撃中のみ、剣と敵の当たり判定を行う
	if (!player->IsAttacking()) {
		return;
	}

	AABB attackAABB = player->GetSwordAABB();

	for (const std::unique_ptr<Enemy>& enemyPtr : enemies) {
		Enemy* enemy = enemyPtr.get();
		if (!enemy) {
			continue;
		}
		AABB enemyAABB = enemy->GetAABB();

		if (IsCollision(attackAABB, enemyAABB)) {

			// 実際にダメージが入った場合だけ
			if (enemy->OnHit(player)) {

				Vector3 position = enemy->GetWorldPosition();

				if (!enemy->IsDead()) {

					// 火花を放射状に飛ばす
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
				}

				// 敵を倒した場合
				if (enemy->IsDead()) {

					position = enemy->GetWorldPosition();

					// 45個の粒子を生成
					// 設定した数の粒子を生成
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

						deathParticleManager->AddParticle(position, velocity, acceleration, scale, rotationVelocity, lifeTime);
					}
				}
			}
		}
	}
}