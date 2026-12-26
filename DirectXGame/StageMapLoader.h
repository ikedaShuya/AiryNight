#pragma once
#include "MapChipField.h"

class StageMapLoader {
public:
	static const char* GetMapFilePath(int stageNumber);

	void LoadMap(int stageNumber, MapChipField& mapChipField);
};