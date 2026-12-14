#pragma once

#include "StageObjectType.h"
#include <cstdint>
#include <vector>

// ステージの配置データ
class StagePlacementData {
public:
	// 配置物の座標
	struct ObjectPosition {
		StageObjectType type;
		int x;
		int y;
	};

	// 既存コードとの互換性用
	struct EnemyPosition {
		uint32_t x;
		uint32_t y;
	};

	// 配置物一覧を取得
	const std::vector<ObjectPosition>& GetObjects() const { return objects_; }

	// 配置物を追加
	void AddObject(StageObjectType type, int x, int y) {
		objects_.push_back({type, x, y});

		if (type == StageObjectType::Enemy) {
			enemyPositionsDirty_ = true;
		}
	}

	// 指定した配置物を削除
	void RemoveObject(StageObjectType type, int x, int y) {
		for (auto it = objects_.begin(); it != objects_.end(); ++it) {

			// 通常の削除
			if (it->type == type && it->x == x && it->y == y) {
				objects_.erase(it);

				if (type == StageObjectType::Enemy) {
					enemyPositionsDirty_ = true;
				}

				return;
			}

			// Gateは下側の座標を指定しても削除できる
			if (type == StageObjectType::Gate && it->type == StageObjectType::Gate && it->x == x && it->y + 1 == y) {
				objects_.erase(it);
				return;
			}
		}
	}

	// 指定した場所に配置物があるか確認
	bool HasObject(StageObjectType type, int x, int y) const {
		for (const ObjectPosition& object : objects_) {
			if (object.type == type && object.x == x && object.y == y) {
				return true;
			}
		}
		return false;
	}

	// 指定した場所に配置物があるか確認
	bool HasAnyObject(int x, int y) const {
		for (const ObjectPosition& object : objects_) {

			// 配置物本体
			if (object.x == x && object.y == y) {
				return true;
			}

			// Gateは上下2マスを占有する
			if (object.type == StageObjectType::Gate && object.x == x && object.y + 1 == y) {
				return true;
			}
		}

		return false;
	}

	void ClearObjects() {
		objects_.clear();
		enemyPositionsDirty_ = true;
	}

	// ------------------------------
	// 既存コードとの互換性用
	// ------------------------------

	int GetPlayerX() const {
		for (const auto& object : objects_) {
			if (object.type == StageObjectType::Player) {
				return object.x;
			}
		}
		return 1;
	}

	int GetPlayerY() const {
		for (const auto& object : objects_) {
			if (object.type == StageObjectType::Player) {
				return object.y;
			}
		}
		return 12;
	}

	void SetPlayerPosition(int x, int y) {
		RemoveObjectsByType(StageObjectType::Player);
		AddObject(StageObjectType::Player, x, y);
	}

	int GetFlagX() const {
		for (const auto& object : objects_) {
			if (object.type == StageObjectType::Goal) {
				return object.x;
			}
		}
		return 97;
	}

	int GetFlagY() const {
		for (const auto& object : objects_) {
			if (object.type == StageObjectType::Goal) {
				return object.y;
			}
		}
		return 12;
	}

	void SetFlagPosition(int x, int y) {
		RemoveObjectsByType(StageObjectType::Goal);
		AddObject(StageObjectType::Goal, x, y);
	}

	const std::vector<EnemyPosition>& GetEnemyPositions() const {
		if (enemyPositionsDirty_) {
			enemyPositions_.clear();

			for (const auto& object : objects_) {
				if (object.type == StageObjectType::Enemy) {
					enemyPositions_.push_back({static_cast<uint32_t>(object.x), static_cast<uint32_t>(object.y)});
				}
			}

			enemyPositionsDirty_ = false;
		}

		return enemyPositions_;
	}

	void AddEnemyPosition(uint32_t x, uint32_t y) { AddObject(StageObjectType::Enemy, static_cast<int>(x), static_cast<int>(y)); }

	void RemoveEnemyPosition(uint32_t x, uint32_t y) { RemoveObject(StageObjectType::Enemy, static_cast<int>(x), static_cast<int>(y)); }

	bool HasEnemyPosition(uint32_t x, uint32_t y) const { return HasObject(StageObjectType::Enemy, static_cast<int>(x), static_cast<int>(y)); }

	void ClearEnemyPositions() { RemoveObjectsByType(StageObjectType::Enemy); }

private:
	void RemoveObjectsByType(StageObjectType type) {
		for (auto it = objects_.begin(); it != objects_.end();) {
			if (it->type == type) {
				it = objects_.erase(it);
			} else {
				++it;
			}
		}

		if (type == StageObjectType::Enemy) {
			enemyPositionsDirty_ = true;
		}
	}

private:
	std::vector<ObjectPosition> objects_;

	// 古いコードとの互換性用キャッシュ
	mutable std::vector<EnemyPosition> enemyPositions_;
	mutable bool enemyPositionsDirty_ = true;
};