#include "StagePlacementDataSaver.h"
#include "StageObjectTypeData.h"
#include <Windows.h>
#include <fstream>
#include <string>

bool StagePlacementDataSaver::Save(int stageNumber, const StagePlacementData& placementData) {

	OutputDebugStringA(("保存するオブジェクト数: " + std::to_string(placementData.GetObjects().size()) + "\n").c_str());
	std::string stageNumberText = std::to_string(stageNumber);

	// CSVファイルを開く共通処理
	auto openFile = [](std::ofstream& file, const std::string& path, const char* errorMessage) {
		file.open(path);

		if (!file.is_open()) {
			OutputDebugStringA(errorMessage);
			return false;
		}

		return true;
	};

	// 敵の配置を保存
	std::string enemyFilePath = "Resources/enemies" + stageNumberText + ".csv";
	std::ofstream enemyFile;

	if (!openFile(enemyFile, enemyFilePath, "敵CSVを開けませんでした\n")) {
		return false;
	}

	for (const StagePlacementData::EnemyPosition& position : placementData.GetEnemyPositions()) {
		enemyFile << position.x << "," << position.y << "\n";
	}
	enemyFile.close();

	// プレイヤーの配置を保存
	std::string playerFilePath = "Resources/player" + stageNumberText + ".csv";
	std::ofstream playerFile;

	if (!openFile(playerFile, playerFilePath, "プレイヤーCSVを開けませんでした\n")) {
		return false;
	}

	playerFile << placementData.GetPlayerX() << "," << placementData.GetPlayerY() << "\n";
	playerFile.close();

	// ゴールの配置を保存
	std::string flagFilePath = "Resources/flag" + stageNumberText + ".csv";
	std::ofstream flagFile;

	if (!openFile(flagFile, flagFilePath, "ゴールCSVを開けませんでした\n")) {
		return false;
	}

	flagFile << placementData.GetFlagX() << "," << placementData.GetFlagY() << "\n";
	flagFile.close();

	// すべての配置物を保存
	std::string objectFilePath = "Resources/stageObjects" + stageNumberText + ".csv";
	std::ofstream objectFile;

	if (!openFile(objectFile, objectFilePath, "配置物CSVを開けませんでした\n")) {
		return false;
	}

	for (const StagePlacementData::ObjectPosition& object : placementData.GetObjects()) {

		const char* typeName = GetStageObjectTypeName(object.type);

		if (typeName == nullptr) {
			continue;
		}

		objectFile << typeName << "," << object.x << "," << object.y << "\n";
	}

	objectFile.close();

	// 保存結果を確認
	if (!objectFile) {
		OutputDebugStringA("配置物CSVの書き込みに失敗しました\n");
		return false;
	}

	OutputDebugStringA("配置物CSVの保存完了\n");

	return true;
}