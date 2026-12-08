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

bool CollisionManager::CheckAllCollisions(Player* player, const std::list<std::unique_ptr<Enemy>>& enemies, ParticleManager* particleManager, ParticleManager* deathParticleManager) {

	if (!player) {
		return false;
	}

	bool chargedHit = false;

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
		return chargedHit;
	}

	AABB attackAABB = player->GetSwordAABB();

	for (const std::unique_ptr<Enemy>& enemyPtr : enemies) {
		Enemy* enemy = enemyPtr.get();
		if (!enemy) {
			continue;
		}
		AABB enemyAABB = enemy->GetAABB();

		if (IsCollision(attackAABB, enemyAABB)) {

			// 同じコンボ段階での連続ヒットを防止
			if (player->HasHitEnemy(enemy)) {
				continue;
			}

			if (enemy->OnHit(player, player->GetAttackDamage(), player->IsChargedAttack())) {

				// 溜め攻撃が命中したらヒットストップを発生させる
				if (player->IsChargedAttack()) {
					chargedHit = true;
				}

				// ダメージが入った敵を記録
				player->RegisterHitEnemy(enemy);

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

					// 溜め攻撃専用の強い衝撃エフェクト
					if (player->IsChargedAttack()) {

						// 大きな衝撃波
						for (int i = 0; i < 32; i++) {

							float angle = (2.0f * PI * static_cast<float>(i)) / 32.0f;

							// 飛び散る速度
							float speed = 0.22f + static_cast<float>(rand() % 100) / 500.0f;

							Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed, (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.12f};

							Vector3 acceleration = {-velocity.x * 0.018f, -velocity.y * 0.018f, -velocity.z * 0.018f};

							// 細長い斬撃粒子
							float particleScale = 0.22f + static_cast<float>(rand() % 100) / 500.0f;

							Vector3 scale = {particleScale * 5.0f, particleScale * 0.45f, particleScale * 0.45f};

							Vector3 rotationVelocity = {0.2f, 0.3f, 0.35f};

							particleManager->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 40 + rand() % 16);
						}

						// 円形衝撃波
						for (int i = 0; i < 32; i++) {

							float angle = (2.0f * PI * static_cast<float>(i)) / 32.0f;

							// 円周上に粒子を配置
							float radius = 0.45f;

							Vector3 shockPosition = {position.x + std::cos(angle) * radius, position.y + std::sin(angle) * radius, position.z};

							// 円の外側へ広がる
							float speed = 0.12f;

							Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed, 0.0f};

							Vector3 acceleration = {-velocity.x * 0.01f, -velocity.y * 0.01f, 0.0f};

							Vector3 scale = {0.12f, 0.12f, 0.12f};
							Vector3 rotationVelocity = {0.0f, 0.0f, 0.0f};

							particleManager->AddParticle(shockPosition, velocity, acceleration, scale, rotationVelocity, 20);
						}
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

	return chargedHit;
}