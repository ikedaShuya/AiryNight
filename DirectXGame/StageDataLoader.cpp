#include "StageDataLoader.h"
#include <Windows.h>
#include <fstream>
#include <string>

// 敵の初期配置データ
struct EnemySpawnData {
	int x;
	int y;
};

// ステージデータ
struct StageData {
	const char* playerFile;
	const char* flagFile;
	const char* enemyFile;

	int playerX;
	int playerY;

	int flagX;
	int flagY;
		
	const EnemySpawnData* enemies;
	int enemyCount;
};

// ステージ1の敵配置
namespace {
const EnemySpawnData kStage1Enemies[] = {
    {6,  12},
    {20, 12},
    {40, 12},
    {65, 12},
    {88, 12}
};

// ステージ2の敵配置
const EnemySpawnData kStage2Enemies[] = {
    {5,  12},
    {18, 12},
    {30, 12},
    {42, 12},
    {55, 12},
    {72, 12},
    {88, 12}
};

// ステージ3の敵配置
const EnemySpawnData kStage3Enemies[] = {
    {5,  12},
    {15, 12},
    {25, 12},
    {35, 12},
    {45, 12},
    {55, 12},
    {65, 12},
    {78, 12},
    {90, 12}
};

// ステージデータテーブル
const StageData kStageDatas[] = {
    {"Resources/player1.csv", "Resources/flag1.csv", "Resources/enemies1.csv", 1, 12, 97, 12, kStage1Enemies, static_cast<int>(sizeof(kStage1Enemies) / sizeof(kStage1Enemies[0]))},
    {"Resources/player2.csv", "Resources/flag2.csv", "Resources/enemies2.csv", 1, 12, 97, 12, kStage2Enemies, static_cast<int>(sizeof(kStage2Enemies) / sizeof(kStage2Enemies[0]))},
    {"Resources/player3.csv", "Resources/flag3.csv", "Resources/enemies3.csv", 1, 12, 97, 12, kStage3Enemies, static_cast<int>(sizeof(kStage3Enemies) / sizeof(kStage3Enemies[0]))}
};

// ステージ番号からデータを取得
const StageData& GetStageData(int stageNumber) {
	constexpr int kStageCount = static_cast<int>(sizeof(kStageDatas) / sizeof(kStageDatas[0]));

	int index = stageNumber - 1;

	if (index < 0 || index >= kStageCount) {
		index = kStageCount - 1;
	}

	return kStageDatas[index];
}

// CSVから座標を読み込む
bool LoadPositionFromCsv(const char* filePath, int& x, int& y) {
	std::ifstream file(filePath);

	if (!file.is_open()) {
		return false;
	}

	char comma;
	file >> x >> comma >> y;

	return file && comma == ',';
}
} // namespace

// プレイヤーの配置を読み込む
void StageDataLoader::LoadPlayerPosition(int stageNumber, StagePlacementData& placementData) {

	const StageData& data = GetStageData(stageNumber);

	int x = data.playerX;
	int y = data.playerY;

	LoadPositionFromCsv(data.playerFile, x, y);

	placementData.SetPlayerPosition(x, y);
}

// ゴールの配置を読み込む
void StageDataLoader::LoadFlagPosition(int stageNumber, StagePlacementData& placementData) {

	const StageData& data = GetStageData(stageNumber);

	int x = data.flagX;
	int y = data.flagY;

	LoadPositionFromCsv(data.flagFile, x, y);

	placementData.SetFlagPosition(x, y);
}

// 敵の配置を読み込む
void StageDataLoader::LoadEnemyPositions(int stageNumber, StagePlacementData& placementData) {

	const StageData& data = GetStageData(stageNumber);

	placementData.ClearEnemyPositions();

	// データテーブルから初期配置を登録
	for (int i = 0; i < data.enemyCount; i++) {
		placementData.AddEnemyPosition(data.enemies[i].x, data.enemies[i].y);
	}

	// CSVが存在する場合はCSVの配置を優先
	std::ifstream file(data.enemyFile);

	if (!file.is_open()) {
		return;
	}

	placementData.ClearEnemyPositions();

	int x;
	int y;
	char comma;

	while (file >> x >> comma >> y) {
		if (comma == ',') {
			placementData.AddEnemyPosition(x, y);
		}
	}
}