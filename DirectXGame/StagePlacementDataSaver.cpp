#include "StagePlacementDataSaver.h"
#include <Windows.h>
#include <fstream>
#include <string>

bool StagePlacementDataSaver::Save(int stageNumber, const StagePlacementData& placementData) {

	OutputDebugStringA(("保存するオブジェクト数: " + std::to_string(placementData.GetObjects().size()) + "\n").c_str());
	std::string stageNumberText = std::to_string(stageNumber);

	// 敵の配置を保存
	std::string enemyFilePath = "Resources/enemies" + stageNumberText + ".csv";

	std::ofstream enemyFile(enemyFilePath);
	if (!enemyFile.is_open()) {
		OutputDebugStringA("敵CSVを開けませんでした\n");
		return false;
	}

	for (const StagePlacementData::EnemyPosition& position : placementData.GetEnemyPositions()) {
		enemyFile << position.x << "," << position.y << "\n";
	}
	enemyFile.close();

	// プレイヤーの配置を保存
	std::string playerFilePath = "Resources/player" + stageNumberText + ".csv";

	std::ofstream playerFile(playerFilePath);
	if (!playerFile.is_open()) {
		OutputDebugStringA("プレイヤーCSVを開けませんでした\n");
		return false;
	}

	playerFile << placementData.GetPlayerX() << "," << placementData.GetPlayerY() << "\n";
	playerFile.close();

	// ゴールの配置を保存
	std::string flagFilePath = "Resources/flag" + stageNumberText + ".csv";

	std::ofstream flagFile(flagFilePath);
	if (!flagFile.is_open()) {
		OutputDebugStringA("ゴールCSVを開けませんでした\n");
		return false;
	}

	flagFile << placementData.GetFlagX() << "," << placementData.GetFlagY() << "\n";
	flagFile.close();

	// すべての配置物を保存
	std::string objectFilePath = "Resources/stageObjects" + stageNumberText + ".csv";
	std::ofstream objectFile(objectFilePath);

	if (!objectFile.is_open()) {
		OutputDebugStringA("配置物CSVを開けませんでした\n");
		return false;
	}

	for (const StagePlacementData::ObjectPosition& object : placementData.GetObjects()) {

		std::string typeName;

		switch (object.type) {
		case StageObjectType::Player:
			typeName = "Player";
			break;

		case StageObjectType::Enemy:
			typeName = "Enemy";
			break;

		case StageObjectType::Goal:
			typeName = "Goal";
			break;

		case StageObjectType::Treasure:
			typeName = "Treasure";
			break;

		case StageObjectType::Trap:
			typeName = "Trap";
			break;

		case StageObjectType::Item:
			typeName = "Item";
			break;

		case StageObjectType::Gate:
			typeName = "Gate";
			break;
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