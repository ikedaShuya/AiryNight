#include "StageDataLoader.h"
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

		// 種類を読み込む
		if (!std::getline(lineStream, typeName, ',')) {
			continue;
		}

		// X座標とY座標を読み込む
		if (!(lineStream >> x >> comma >> y) || comma != ',') {
			continue;
		}

		if (typeName == "Player") {
			placementData.AddObject(StageObjectType::Player, x, y);
		} else if (typeName == "Enemy") {
			placementData.AddObject(StageObjectType::Enemy, x, y);
		} else if (typeName == "Goal") {
			placementData.AddObject(StageObjectType::Goal, x, y);
		} else if (typeName == "Treasure") {
			placementData.AddObject(StageObjectType::Treasure, x, y);
		} else if (typeName == "Trap") {
			placementData.AddObject(StageObjectType::Trap, x, y);
		} else if (typeName == "Item") {
			placementData.AddObject(StageObjectType::Item, x, y);
		} else if (typeName == "Gate") {
			placementData.AddObject(StageObjectType::Gate, x, y);
		}
	}
}