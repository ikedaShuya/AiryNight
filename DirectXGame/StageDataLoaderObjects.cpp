#include "StageDataLoader.h"
#include "StageObjectTypeData.h"
#include <fstream>
#include <sstream>
#include <string>

void StageDataLoader::LoadStageObjects(int stageNumber, StagePlacementData& placementData) {

	std::string filePath = "Resources/stageObjects" + std::to_string(stageNumber) + ".csv";

	std::ifstream file(filePath);

	if (!file.is_open()) {
		return;
	}

	placementData.ClearObjects();

	std::string line;

	while (std::getline(file, line)) {

		std::stringstream lineStream(line);

		std::string typeName;
		int x;
		int y;
		char comma;

		if (!std::getline(lineStream, typeName, ',')) {
			continue;
		}

		if (!(lineStream >> x >> comma >> y) || comma != ',') {
			continue;
		}

		StageObjectType type;

		if (TryGetStageObjectType(typeName, type)) {
			placementData.AddObject(type, x, y);
		}
	}
}

// ステージの配置を読み込む
void StageDataLoader::LoadStagePlacement(int stageNumber, StagePlacementData& placementData) {

	// 前のステージの配置を残さない
	placementData.ClearObjects();

	// 旧CSVから初期配置を読み込む
	LoadFlagPosition(stageNumber, placementData);
	LoadPlayerPosition(stageNumber, placementData);
	LoadEnemyPositions(stageNumber, placementData);

	// 共通CSVがあれば、旧CSVの配置を上書きする
	LoadStageObjects(stageNumber, placementData);
}