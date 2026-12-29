#define NOMINMAX
#include "MapChipField.h"
#include "Player.h"
#include <algorithm>
#include <array>

using namespace KamataEngine;

// ============================================================
// マップ衝突
// ============================================================

// ブロックの境界に接触しているか判定
bool Player::IsBlockEdge(const Vector3& position, int offsetX, int offsetY) {

	MapChipField::IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(position);

	MapChipType mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);

	MapChipType mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + offsetX, indexSet.yIndex + offsetY);

	return mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock;
}

// 2つの角のどちらかがブロックの境界に接触しているか判定
bool Player::IsAnyBlockEdge(const Vector3& first, const Vector3& second, int offsetX, int offsetY) { return IsBlockEdge(first, offsetX, offsetY) || IsBlockEdge(second, offsetX, offsetY); }

void Player::CheckMapCollision(CollisionMapInfo& info) {
	CheckMapCollisionUp(info);
	CheckMapCollisionDown(info);
	CheckMapCollisionRight(info);
	CheckMapCollisionLeft(info);
}

void Player::CheckMapCollisionUp(CollisionMapInfo& info) {

	// 上昇あり？
	if (info.move.y <= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew = GetMovedCornerPositions(info.move);

	bool hit = IsAnyBlockEdge(positionsNew[kLeftTop], positionsNew[kRightTop], 0, 1);

	MapChipField::IndexSet indexSet;

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, +height_ / 2.0f, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, +height_ / 2.0f, 0));

		if (indexSetNow.yIndex != indexSet.yIndex) {
			// めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::max(0.0f, rect.bottom - worldTransform_.translation_.y - (height_ / 2.0f + collisionBlank_));
			// 天井に当たったことを記録する
			info.ceiling = true;
		}
	}
}

void Player::CheckMapCollisionDown(CollisionMapInfo& info) {

	// 下降あり？
	if (info.move.y >= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew = GetMovedCornerPositions(info.move);

	bool hit = IsAnyBlockEdge(positionsNew[kLeftBottom], positionsNew[kRightBottom], 0, -1);

	MapChipField::IndexSet indexSet;

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, -height_ / 2.0f, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, -height_ / 2.0f, 0));

		if (indexSetNow.yIndex != indexSet.yIndex) {
			//  めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.y = std::min(0.0f, rect.top - worldTransform_.translation_.y + (height_ / 2.0f + collisionBlank_));
			// 天井に当たったことを記録する
			info.landing = true;
		}
	}
}

void Player::CheckMapCollisionRight(CollisionMapInfo& info) {

	// 右移動あり？
	if (info.move.x <= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew = GetMovedCornerPositions(info.move);

	bool hit = IsAnyBlockEdge(positionsNew[kRightTop], positionsNew[kRightBottom], -1, 0);

	MapChipField::IndexSet indexSet;

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(+width_ / 2.0f, 0, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(+width_ / 2.0f, 0, 0));

		if (indexSetNow.xIndex != indexSet.xIndex) {
			// めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.left - worldTransform_.translation_.x - (width_ / 2.0f + collisionBlank_));
			// 壁に当たったことを判定結果に記録する
			info.hitWall = true;
			info.hitRightWall = true;
		}
	}
}

void Player::CheckMapCollisionLeft(CollisionMapInfo& info) {

	// 右移動あり？
	if (info.move.x >= 0) {
		return;
	}

	// 移動後の4つの角の座標
	std::array<Vector3, kNumCorner> positionsNew = GetMovedCornerPositions(info.move);

	bool hit = IsAnyBlockEdge(positionsNew[kLeftTop], positionsNew[kLeftBottom], 1, 0);

	MapChipField::IndexSet indexSet;

	// ブロックにヒット？
	if (hit) {
		// めり込みを排除する方向に移動量を設定する
		indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(-width_ / 2.0f, 0, 0));

		// 現在座標が壁の外か判定
		MapChipField::IndexSet indexSetNow;
		indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(-width_ / 2.0f, 0, 0));

		if (indexSetNow.xIndex != indexSet.xIndex) {
			// めり込み先ブロックの範囲矩形
			MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
			info.move.x = std::max(0.0f, rect.right - worldTransform_.translation_.x - (width_ / 2.0f + collisionBlank_));
			// 壁に当たったことを判定結果に記録する
			info.hitWall = true;
			info.hitLeftWall = true;
		}
	}
}

Vector3 Player::CornerPosition(const Vector3& center, Corner corner) {

	Vector3 offsetTable[kNumCorner] = {
	    {+width_ / 2.0f, -height_ / 2.0f, 0}, // kRightBottom
	    {-width_ / 2.0f, -height_ / 2.0f, 0}, // kLeftBottom
	    {+width_ / 2.0f, +height_ / 2.0f, 0}, // kRightTop
	    {-width_ / 2.0f, +height_ / 2.0f, 0}  // kLeftTop
	};

	return center + offsetTable[static_cast<uint32_t>(corner)];
}

// 移動後の4つの角の座標を取得
std::array<Vector3, Player::kNumCorner> Player::GetMovedCornerPositions(const Vector3& move) {

	std::array<Vector3, kNumCorner> positions{};

	for (uint32_t i = 0; i < positions.size(); ++i) {
		positions[i] = CornerPosition(worldTransform_.translation_ + move, static_cast<Corner>(i));
	}

	return positions;
}

void Player::UpdateOnGround(const CollisionMapInfo& info) {

	if (onGround_) {

		if (velocity_.y > 0.0f) {
			onGround_ = false;
		} else {

			// 移動後の4つの角の座標
			std::array<Vector3, kNumCorner> positionsNew = GetMovedCornerPositions(info.move);

			// 足元の位置にブロックがあるか判定
			auto isBlockAtPosition = [&](const Vector3& position) {
				MapChipField::IndexSet indexSet = mapChipField_->GetMapChipIndexSetByPosition(position);

				return mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex) == MapChipType::kBlock;
			};

			// 左右の足元を判定
			bool hit = isBlockAtPosition(positionsNew[kLeftBottom] + Vector3(0, groundSearchHeight_, 0)) || isBlockAtPosition(positionsNew[kRightBottom] + Vector3(0, groundSearchHeight_, 0));

			// 落下なら空中状態に切り替え
			if (!hit) {
				// 空中状態に切り替える
				onGround_ = false;
			}
		}

	} else {

		// 着地フラグ
		if (info.landing && velocity_.y <= 0.0f) {
			// 着地状態に切り替える（落下を止める）
			// 着地時にX速度を減衰
			velocity_.x *= (1.0f - attenuationLanding_);
			// Y速度をゼロにする
			velocity_.y = 0.0f;
			jumpCount_ = 0;
		}
	}
}

void Player::UpdateOnWall(const CollisionMapInfo& info) {
	// 壁接触状態を更新
	isTouchingRightWall_ = info.hitRightWall;
	isTouchingLeftWall_ = info.hitLeftWall;

	if (!info.hitWall) {
		return;
	}
	// 壁接触による横方向の減速
	velocity_.x *= (1.0f - attenuationWall_);

	// 空中で落下中なら壁滑り
	if (!onGround_ && velocity_.y < 0.0f) {
		velocity_.y *= wallFallRate_;
		if (velocity_.y < -kWallSlideSpeed) {
			velocity_.y = -kWallSlideSpeed;
		}
	}
}