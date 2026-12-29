#include "CameraController.h"
#include "Math.h"
#include "Player.h"
#include <cassert>
#include <cstdlib>

using namespace KamataEngine;

void CameraController::Initialize(Camera* camera) {

	// カメラの初期化
	camera_ = camera;
}

void CameraController::SetMovableAreaByMapSize(uint32_t mapWidth, uint32_t mapHeight) {
	// 画面端でマップ外が見えにくいよう、カメラ中心の移動範囲を設定する。
	float right = static_cast<float>(mapWidth) - 12.0f;
	float top = static_cast<float>(mapHeight) - 6.7f;
	if (right < 10.556f) {
		right = 10.556f;
	}
	if (top < 13.3f) {
		top = 13.3f;
	}
	movableArea_ = {10.556f, right, 0.0f, top};
}

void CameraController::Update() {

	assert(camera_);
	assert(target_);

	// 追従対象のワールドトランスフォームを参照
	const WorldTransform& targetWorldTransform = target_->GetWorldTransform();

	const Vector3& targetVelocity = target_->GetVelocity();

	// カメラ座標を指定範囲内に制限する
	auto limitPosition = [](float& value, float minimum, float maximum) {
		if (value < minimum) {
			value = minimum;
		}

		if (value > maximum) {
			value = maximum;
		}
	};

	// 追従対象とオフセットと追従対象の速度からカメラの目標座標を計算
	destination_ = targetWorldTransform.translation_ + targetOffset_ + targetVelocity * velocityBias_;

	// 座標補間によりゆったり追従
	camera_->translation_ = Lerp(camera_->translation_, destination_, interpolationRate_);

	// 追従対象が画面外に出ないように修正
	camera_->translation_.x = max(camera_->translation_.x, destination_.x + targetMargin.left);
	camera_->translation_.x = min(camera_->translation_.x, destination_.x + targetMargin.right);
	camera_->translation_.y = max(camera_->translation_.y, destination_.y + targetMargin.bottom);
	camera_->translation_.y = min(camera_->translation_.y, destination_.y + targetMargin.top);

	// 移動範囲制限
	limitPosition(camera_->translation_.x, movableArea_.left, movableArea_.right);

	limitPosition(camera_->translation_.y, movableArea_.bottom, movableArea_.top);

	// カメラシェイク
	shakeOffset_ = {};

	if (shakeTimer_ > 0) {
		shakeOffset_.x = (static_cast<float>(rand() % 2001) / 1000.0f - 1.0f) * shakePower_;
		shakeOffset_.y = (static_cast<float>(rand() % 2001) / 1000.0f - 1.0f) * shakePower_;

		shakeTimer_--;
		shakePower_ *= 0.9f;
	}

	camera_->translation_.x += shakeOffset_.x;
	camera_->translation_.y += shakeOffset_.y;

	// 行列を更新する
	camera_->UpdateMatrix();
}

void CameraController::Reset() {

	assert(camera_);
	assert(target_);

	// 追従対象のワールドトランスフォームを参照
	const WorldTransform& targetWorldTransform = target_->GetWorldTransform();
	// 追従対象とオフセットからカメラの座標を計算
	camera_->translation_ = targetWorldTransform.translation_ + targetOffset_;

	shakeTimer_ = 0;
	shakePower_ = 0.0f;
	shakeOffset_ = {};
	camera_->UpdateMatrix();
}

void CameraController::StartShake(float power, int duration) {
	shakePower_ = power;
	shakeTimer_ = duration;
}

void CameraController::ResetParameters() {

	targetOffset_ = {0.0f, 0.0f, -15.0f};

	interpolationRate_ = 0.1f;
	velocityBias_ = 5.0f;

	movableArea_ = {0.0f, 100.0f, 0.0f, 20.0f};
}