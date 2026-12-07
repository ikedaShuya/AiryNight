#include "DashAfterimage.h"
#include "Math.h"
#include <algorithm>

using namespace KamataEngine;

// 初期化
void DashAfterimage::Initialize(Model* model, Camera* camera) {
	model_ = model;
	camera_ = camera;

	afterimages_.clear();
}

// 残像を追加
void DashAfterimage::Add(const WorldTransform& worldTransform) {

	if (model_ == nullptr || camera_ == nullptr) {
		return;
	}

	if (afterimages_.size() >= kMaxAfterimages) {
		afterimages_.erase(afterimages_.begin());
	}

	auto afterimage = std::make_unique<AfterimageData>();

	afterimage->worldTransform.Initialize();
	afterimage->worldTransform.translation_ = worldTransform.translation_;
	afterimage->worldTransform.rotation_ = worldTransform.rotation_;
	afterimage->worldTransform.scale_ = worldTransform.scale_;

	afterimage->objectColor = std::make_unique<ObjectColor>();
	afterimage->objectColor->Initialize();
	afterimage->objectColor->SetColor(Vector4(0.2f, 0.75f, 1.0f, 0.45f));

	afterimage->timer = 0;

	WorldTransformUpdate(afterimage->worldTransform);

	afterimages_.push_back(std::move(afterimage));
}

// 更新
void DashAfterimage::Update() {

	for (auto& afterimage : afterimages_) {

		afterimage->timer++;

		float lifeRate = static_cast<float>(afterimage->timer) / static_cast<float>(kLifeTime);
		float alpha = 0.45f * (1.0f - lifeRate) * (1.0f - lifeRate);

		afterimage->objectColor->SetColor(Vector4(0.2f, 0.75f, 1.0f, alpha));

		WorldTransformUpdate(afterimage->worldTransform);
	}

	afterimages_.erase(std::remove_if(afterimages_.begin(), afterimages_.end(), [](const std::unique_ptr<AfterimageData>& afterimage) { return afterimage->timer >= kLifeTime; }), afterimages_.end());
}

// 描画
void DashAfterimage::Draw() {

	if (model_ == nullptr || camera_ == nullptr) {
		return;
	}

	for (const auto& afterimage : afterimages_) {
		model_->Draw(afterimage->worldTransform, *camera_, afterimage->objectColor.get());
	}
}