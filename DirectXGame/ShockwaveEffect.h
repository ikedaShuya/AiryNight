#pragma once

#include "KamataEngine.h"

class ShockwaveEffect {
public:
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera);
	void Start(const KamataEngine::Vector3& position);
	void Update();
	void Draw();
	void Reset() {
		timer_ = 0;
		isActive_ = false;
	}

	bool IsActive() const { return isActive_; }

private:
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;

	KamataEngine::WorldTransform worldTransform_;

	int timer_ = 0;
	int lifeTime_ = 18;

	bool isActive_ = false;
};