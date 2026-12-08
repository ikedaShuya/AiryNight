#pragma once

#include "KamataEngine.h"
#include <memory>
#include <vector>

class DashAfterimage {
public:
	// 残像の最大数
	static constexpr int kMaxAfterimages = 5;

	// 残像の情報
	struct AfterimageData {
		KamataEngine::WorldTransform worldTransform;
		std::unique_ptr<KamataEngine::ObjectColor> objectColor;
		int timer = 0;
	};

	// 初期化
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera);

	// 残像を追加
	void Add(const KamataEngine::WorldTransform& worldTransform);

	// 更新
	void Update();

	// 描画
	void Draw();

	void Clear() { afterimages_.clear(); }

private:
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;

	std::vector<std::unique_ptr<AfterimageData>> afterimages_;

	static constexpr int kLifeTime = 18;
};