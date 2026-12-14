#include "Goal.h"
#include "Math.h"

using namespace KamataEngine;

void Goal::Initialize(const Vector3& position) {
	position_ = position;

	worldTransformPole_.Initialize();
	worldTransformFlag_.Initialize();

	SetPosition(position);
}

void Goal::SetPosition(const Vector3& position) {
	position_ = position;

	worldTransformPole_.scale_ = {poleWidth_, poleHeight_, poleDepth_};
	worldTransformFlag_.scale_ = {flagWidth_, flagHeight_, flagDepth_};

	worldTransformPole_.translation_ = {position_.x, position_.y + poleOffsetY_, position_.z};

	worldTransformFlag_.translation_ = {position_.x + flagOffsetX_, position_.y + flagOffsetY_, position_.z};

	WorldTransformUpdate(worldTransformPole_);
	WorldTransformUpdate(worldTransformFlag_);
}

void Goal::Draw(Model* model, const Camera& camera) {
	model->Draw(worldTransformPole_, camera);
	model->Draw(worldTransformFlag_, camera);
}

bool Goal::IsPlayerInGoalRange(const Vector3& playerPosition) const {
	const float distanceX = playerPosition.x - position_.x;
	const float distanceY = playerPosition.y - position_.y;

	const bool isInsideX = distanceX > -rangeWidth_ && distanceX < rangeWidth_;
	const bool isInsideY = distanceY > -rangeDown_ && distanceY < rangeUp_;

	return isInsideX && isInsideY;
}

// ポールのサイズ変更
void Goal::SetPoleWidth(float value) {
	poleWidth_ = value;
	SetPosition(position_);
}

void Goal::SetPoleHeight(float value) {
	poleHeight_ = value;
	SetPosition(position_);
}

void Goal::SetPoleDepth(float value) {
	poleDepth_ = value;
	SetPosition(position_);
}

// 旗のサイズ変更
void Goal::SetFlagWidth(float value) {
	flagWidth_ = value;
	SetPosition(position_);
}

void Goal::SetFlagHeight(float value) {
	flagHeight_ = value;
	SetPosition(position_);
}

void Goal::SetFlagDepth(float value) {
	flagDepth_ = value;
	SetPosition(position_);
}

void Goal::SetPoleOffsetY(float value) {
	poleOffsetY_ = value;
	SetPosition(position_);
}

void Goal::SetFlagOffsetX(float value) {
	flagOffsetX_ = value;
	SetPosition(position_);
}

void Goal::SetFlagOffsetY(float value) {
	flagOffsetY_ = value;
	SetPosition(position_);
}

void Goal::ResetParameters() {
	// ポールのサイズ
	poleWidth_ = 0.15f;
	poleHeight_ = 4.0f;
	poleDepth_ = 0.15f;

	// 旗のサイズ
	flagWidth_ = 0.8f;
	flagHeight_ = 0.5f;
	flagDepth_ = 0.1f;

	// ゴール判定範囲
	rangeWidth_ = 1.0f;
	rangeUp_ = 3.0f;
	rangeDown_ = 1.0f;

	// 位置調整
	poleOffsetY_ = 1.0f;
	flagOffsetX_ = 0.4f;
	flagOffsetY_ = 2.8f;

	SetPosition(position_);
}