#pragma once

#include "StageObjectType.h"
#include <string>

// オブジェクトの種類・名前・色の対応表
struct StageObjectTypeData {
	StageObjectType type;
	const char* name;
	int red;
	int green;
	int blue;
};

inline constexpr StageObjectTypeData kStageObjectTypeDatas[] = {
    {StageObjectType::Player,   "Player",   50,  150, 255},
    {StageObjectType::Enemy,    "Enemy",    255, 70,  70 },
    {StageObjectType::Goal,     "Goal",     255, 220, 0  },
    {StageObjectType::Treasure, "Treasure", 255, 180, 50 },
    {StageObjectType::Trap,     "Trap",     180, 50,  255},
    {StageObjectType::Item,     "Item",     50,  255, 150},
    {StageObjectType::Gate,     "Gate",     180, 200, 220},
};

// オブジェクトの種類数
inline constexpr int kStageObjectTypeCount = sizeof(kStageObjectTypeDatas) / sizeof(kStageObjectTypeDatas[0]);

// 名前からオブジェクトの種類を取得
inline bool TryGetStageObjectType(const std::string& name, StageObjectType& type) {

	for (const StageObjectTypeData& data : kStageObjectTypeDatas) {
		if (name == data.name) {
			type = data.type;
			return true;
		}
	}

	return false;
}

// オブジェクトの種類から名前を取得
inline const char* GetStageObjectTypeName(StageObjectType type) {

	for (const StageObjectTypeData& data : kStageObjectTypeDatas) {
		if (type == data.type) {
			return data.name;
		}
	}

	return nullptr;
}

// オブジェクトの種類からデータを取得
inline const StageObjectTypeData* GetStageObjectTypeData(StageObjectType type) {

	for (const StageObjectTypeData& data : kStageObjectTypeDatas) {
		if (type == data.type) {
			return &data;
		}
	}

	return nullptr;
}