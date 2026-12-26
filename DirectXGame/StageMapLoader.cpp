#include "StageMapLoader.h"

// ステージごとのマップファイル
namespace {
const char* kMapFilePaths[] = {
    "Resources/blocks.csv",
    "Resources/blocks2.csv",
    "Resources/blocks3.csv",
};
}

// ステージ番号からマップファイルを取得
const char* StageMapLoader::GetMapFilePath(int stageNumber) {

	constexpr int mapFileCount = sizeof(kMapFilePaths) / sizeof(kMapFilePaths[0]);

	if (stageNumber < 1 || stageNumber > mapFileCount) {
		return kMapFilePaths[mapFileCount - 1];
	}

	return kMapFilePaths[stageNumber - 1];
}

// マップ読み込み
void StageMapLoader::LoadMap(int stageNumber, MapChipField& mapChipField) { mapChipField.LoadMapChipCsv(GetMapFilePath(stageNumber)); }