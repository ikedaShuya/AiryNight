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
					for (int i = 0; i < 12; i++) {
						float angle = (2.0f * PI * i) / 12.0f;

						float speed = 0.08f + static_cast<float>(rand() % 100) / 1000.0f;

						Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed, (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.04f};

						Vector3 acceleration = {-velocity.x * 0.02f, -velocity.y * 0.02f, 0.0f};

						float particleScale = 0.12f + static_cast<float>(rand() % 100) / 800.0f;

						Vector3 scale = {particleScale * 4.0f, particleScale * 0.7f, particleScale * 0.7f};

						Vector3 rotationVelocity = {0.1f, 0.2f, 0.15f};

						particleManager->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 30 + rand() % 16);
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
					for (int i = 0; i < 45; i++) {

						// 粒子ごとに飛び散る方向を少し変える
						float angle = (2.0f * PI * i) / 45.0f;
						angle += (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.5f;

						// 粒子の移動速度をゆっくりにする
						float speed = 0.06f + static_cast<float>(rand() % 100) / 1000.0f;

						Vector3 velocity = {std::cos(angle) * speed, std::sin(angle) * speed + 0.025f, (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.12f};

						Vector3 acceleration = {-velocity.x * 0.015f, 0.0003f, -velocity.z * 0.015f};

						// 粒子ごとに大きさをランダムにする
						float particleScale = 0.10f + static_cast<float>(rand() % 100) / 350.0f;
						Vector3 scale = {particleScale, particleScale, particleScale};

						// 粒子ごとに回転速度をランダムにする
						Vector3 rotationVelocity = {static_cast<float>(rand() % 100) / 100.0f, static_cast<float>(rand() % 100) / 100.0f, static_cast<float>(rand() % 100) / 100.0f};

						deathParticleManager->AddParticle(position, velocity, acceleration, scale, rotationVelocity, 45 + (i % 3) * 10);
					}
				}
			}
		}
	}

	return chargedHit;
}