#pragma once

#include "StagePlacementData.h"

class StageDataLoader {
public:
	void LoadPlayerPosition(int stageNumber, StagePlacementData& placementData);
	void LoadFlagPosition(int stageNumber, StagePlacementData& placementData);
	void LoadEnemyPositions(int stageNumber, StagePlacementData& placementData);
	// すべての配置物を読み込む
	void LoadStageObjects(int stageNumber, StagePlacementData& placementData);

	void LoadStagePlacement(int stageNumber, StagePlacementData& placementData);
};