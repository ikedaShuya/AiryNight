#include "BlockManager.h"
#include "Math.h"

using namespace KamataEngine;

void BlockManager::Initialize(Model* model) { model_ = model; }

void BlockManager::Generate(MapChipField* mapChipField) {

	// 既存のブロックを削除
	worldTransforms_.clear();

	// マップの大きさを取得
	const uint32_t numBlockVertical = mapChipField->GetNumBlockVertical();
	const uint32_t numBlockHorizontal = mapChipField->GetNumBlockHorizontal();

	worldTransforms_.resize(numBlockVertical);

	for (uint32_t i = 0; i < numBlockVertical; ++i) {
		worldTransforms_[i].resize(numBlockHorizontal);

		for (uint32_t j = 0; j < numBlockHorizontal; ++j) {

			// ブロック以外は生成しない
			if (mapChipField->GetMapChipTypeByIndex(j, i) != MapChipType::kBlock) {
				continue;
			}

			auto worldTransform = std::make_unique<WorldTransform>();
			worldTransform->Initialize();
			worldTransform->translation_ = mapChipField->GetMapChipPositionByIndex(j, i);

			worldTransforms_[i][j] = std::move(worldTransform);
		}
	}
}

void BlockManager::Update() {
	for (const auto& line : worldTransforms_) {
		for (const auto& block : line) {
			if (!block) {
				continue;
			}

			WorldTransformUpdate(*block);
		}
	}
}

void BlockManager::Draw(const Camera& camera) {
	for (const auto& line : worldTransforms_) {
		for (const auto& block : line) {
			if (!block) {
				continue;
			}

			model_->Draw(*block, camera);
		}
	}
}