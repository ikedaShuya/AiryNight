#pragma once

#ifdef USE_IMGUI

#include "BlockManager.h"
#include "CameraController.h"
#include "CollisionManager.h"
#include "EnemyManager.h"
#include "GameClearEffect.h"
#include "GameOverEffect.h"
#include "GameStartEffect.h"
#include "Goal.h"
#include "HpBar.h"
#include "MapChipField.h"
#include "MapEditor.h"
#include "Player.h"
#include "StageDataLoader.h"
#include "StageMapLoader.h"
#include "StagePlacementData.h"
#include "StagePlacementDataSaver.h"

class MapEditorController {
public:
	bool Update(
	    MapEditor& mapEditor, int& stageNumber, StagePlacementData& placementData, StageDataLoader& dataLoader, StageMapLoader& mapLoader, StagePlacementDataSaver& dataSaver,
	    BlockManager& blockManager, EnemyManager& enemyManager, Goal& goal, GameStartEffect& gameStartEffect, GameOverEffect& gameOverEffect, GameClearEffect& gameClearEffect, HpBar& hpBar,
	    Player* player, MapChipField* mapChipField, CameraController* cameraController, CollisionManager& collisionManager);
};

#endif