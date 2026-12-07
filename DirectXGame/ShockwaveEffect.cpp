#include "ShockwaveEffect.h"
#include "Math.h"
#include <cassert>

using namespace KamataEngine;

void ShockwaveEffect::Initialize(Model* model, Camera* camera) {
	assert(model);
	assert(camera);

	model_ = model;
	camera_ = camera;

	worldTransform_.Initialize();
	worldTransform_.scale_ = {0.1f, 0.1f, 0.1f};

	WorldTransformUpdate(worldTransform_);
}

void ShockwaveEffect::Start(const Vector3& position) {
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = {0.1f, 0.1f, 0.1f};

	timer_ = 0;
	isActive_ = true;

	WorldTransformUpdate(worldTransform_);
}

void ShockwaveEffect::Update() {
	if (!isActive_) {
		return;
	}

	timer_++;

	float rate = static_cast<float>(timer_) / static_cast<float>(lifeTime_);

	float scale = 0.1f + rate * 2.0f;

	worldTransform_.scale_ = {scale, scale, 0.05f};

	WorldTransformUpdate(worldTransform_);

	if (timer_ >= lifeTime_) {
		isActive_ = false;
	}
}

void ShockwaveEffect::Draw() {
	if (!isActive_) {
		return;
	}

	model_->Draw(worldTransform_, *camera_);
}