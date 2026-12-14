#include "BlockManager.h"
#include "CameraController.h"
#include "EnemyManager.h"
#include "Goal.h"
#include "MapChipField.h"
#include "MapEditor.h"
#include "MapEditorController.h"
#include "Player.h"
#include "StagePlacementData.h"
#include "StagePlacementDataSaver.h"

#ifdef USE_IMGUI
#include <imgui.h>

#include <algorithm>
#include <vector>

using namespace KamataEngine;

void MapEditorController::UpdateMapInfo(MapEditor& mapEditor, MapChipField* mapChipField) {

	float cellSize = mapEditor.GetMapCellSize();

	ImGui::Text("MAP SIZE: %u x %u", mapChipField->GetNumBlockHorizontal(), mapChipField->GetNumBlockVertical());

	ImGui::SameLine();

	ImGui::Text("CELL: %.1f px", cellSize);

	ImGui::Separator();
}

void MapEditorController::UpdateMapZoom(MapEditor& mapEditor) {

	// マップの拡大・縮小
	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "MAP ZOOM");
	ImGui::Separator();

	float mapCellSize = mapEditor.GetMapCellSize();

	ImGui::Text("Cell Size");

	ImGui::SetNextItemWidth(-1.0f);

	if (ImGui::SliderFloat("##CellSize", &mapCellSize, 4.0f, 24.0f, "%.1f px")) {
		mapEditor.SetMapCellSize(mapCellSize);
	}

	ImGui::TextDisabled("Min: 4.0 px  /  Max: 24.0 px");
}

void MapEditorController::UpdateRangeSelect(MapEditor& mapEditor) {

	// 範囲選択
	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "SELECTION");
	ImGui::Separator();

	bool isRangeSelectMode = mapEditor.IsRangeSelectMode();

	if (ImGui::Checkbox("Range Select", &isRangeSelectMode)) {
		mapEditor.SetRangeSelectMode(isRangeSelectMode);
	}

	ImGui::SameLine();

	if (isRangeSelectMode) {
		ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.5f, 1.0f), "ON");
	} else {
		ImGui::TextDisabled("OFF");
	}

	ImGui::Separator();
}

void MapEditorController::UpdateEditMode(MapEditor& mapEditor) {

	bool isEditing = mapEditor.IsEditing();

	ImGui::Spacing();

	if (ImGui::Checkbox("Edit Mode", &isEditing)) {
		mapEditor.SetEditing(isEditing);
	}

	ImGui::SameLine();

	if (isEditing) {
		ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.5f, 1.0f), "ENABLED");
	} else {
		ImGui::TextDisabled("DISABLED");
	}

	ImGui::Separator();
}

void MapEditorController::UpdateEditorMode(MapEditor& mapEditor, int& editorMode) {

	float modeButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

	ImGui::Spacing();

	if (editorMode == 0) {
		ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "CURRENT: MAP MODE");
	} else {
		ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "CURRENT: OBJECT MODE");
	}

	ImGui::Spacing();

	// Map Mode
	if (editorMode == 0) {
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
	}

	if (ImGui::Button("Map Mode", ImVec2(modeButtonWidth, 32))) {
		editorMode = 0;
	}

	if (editorMode == 0) {
		ImGui::PopStyleColor();
	}

	ImGui::SameLine();

	// Object Mode
	if (editorMode == 1) {
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
	}

	if (ImGui::Button("Object Mode", ImVec2(modeButtonWidth, 32))) {
		editorMode = 1;
	}

	if (editorMode == 1) {
		ImGui::PopStyleColor();
	}

	mapEditor.SetEditorMode(editorMode);
}

void MapEditorController::UpdateObjectType(MapEditor& mapEditor) {

	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "OBJECT TYPE");
	ImGui::Separator();

	int selectedObjectType = mapEditor.GetSelectedObjectType();

	float objectButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

	const char* objectNames[] = {"Player", "Enemy", "Goal", "Treasure", "Trap", "Item", "Gate"};

	for (int i = 0; i < 7; i++) {

		if (selectedObjectType == i) {
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
		}

		if (ImGui::Button(objectNames[i], ImVec2(objectButtonWidth, 40))) {
			selectedObjectType = i;
		}

		if (selectedObjectType == i) {
			ImGui::PopStyleColor();
		}

		if (i % 2 == 0) {
			ImGui::SameLine();
		}
	}

	mapEditor.SetSelectedObjectType(selectedObjectType);
}

void MapEditorController::UpdateToolSelection(MapEditor& mapEditor, int& editMapType) {

	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "TOOL");
	ImGui::Separator();

	float toolButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

	if (editMapType == 0) {
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
	}

	if (ImGui::Button("Empty", ImVec2(toolButtonWidth, 40))) {
		editMapType = 0;
	}

	if (editMapType == 0) {
		ImGui::PopStyleColor();
	}

	ImGui::SameLine();

	if (editMapType == 1) {
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.75f, 1.0f));
	}

	if (ImGui::Button("Block", ImVec2(toolButtonWidth, 40))) {
		editMapType = 1;
	}

	if (editMapType == 1) {
		ImGui::PopStyleColor();
	}

	mapEditor.SetEditMapType(editMapType);
}

bool MapEditorController::UpdateMapSizeControls(
    MapEditor& mapEditor, StagePlacementData& placementData, BlockManager& blockManager, EnemyManager& enemyManager, Player* player, Goal& goal, CameraController* cameraController,
    MapChipField* mapChipField) {

	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "MAP SIZE");
	ImGui::Separator();

	int mapWidthInput = mapEditor.GetMapWidthInput();
	int mapHeightInput = mapEditor.GetMapHeightInput();

	float inputWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

	// Width
	ImGui::BeginGroup();
	ImGui::Text("Width");
	ImGui::SetNextItemWidth(inputWidth);
	ImGui::InputInt("##MapWidth", &mapWidthInput, 1, 10);
	ImGui::EndGroup();

	ImGui::SameLine();

	// Height
	ImGui::BeginGroup();
	ImGui::Text("Height");
	ImGui::SetNextItemWidth(inputWidth);
	ImGui::InputInt("##MapHeight", &mapHeightInput, 1, 10);
	ImGui::EndGroup();

	ImGui::Text("Presets");

	float presetButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2.0f) / 3.0f;

	if (ImGui::Button("60 x 25", ImVec2(presetButtonWidth, 30))) {
		mapWidthInput = 60;
		mapHeightInput = 25;
	}

	ImGui::SameLine();

	if (ImGui::Button("100 x 35", ImVec2(presetButtonWidth, 30))) {
		mapWidthInput = 100;
		mapHeightInput = 35;
	}

	ImGui::SameLine();

	if (ImGui::Button("150 x 50", ImVec2(presetButtonWidth, 30))) {
		mapWidthInput = 150;
		mapHeightInput = 50;
	}

	mapEditor.SetMapSizeInputs(mapWidthInput, mapHeightInput);

	bool changed = false;

	if (ImGui::Button("Apply Map Size", ImVec2(-1.0f, 32.0f))) {
		changed = true;

		ApplyMapSize(mapEditor, mapWidthInput, mapHeightInput, placementData, blockManager, enemyManager, player, goal, cameraController, mapChipField);
	}

	ImGui::Text("Min: 1 x 1 / Max: 500 x 200");
	ImGui::Separator();

	return changed;
}

void MapEditorController::ApplyMapSize(
    MapEditor& mapEditor, int& mapWidthInput, int& mapHeightInput, StagePlacementData& placementData, BlockManager& blockManager, EnemyManager& enemyManager, Player* player, Goal& goal,
    CameraController* cameraController, MapChipField* mapChipField) {

	if (mapWidthInput < 1) {
		mapWidthInput = 1;
	}
	if (mapHeightInput < 1) {
		mapHeightInput = 1;
	}
	if (mapWidthInput > 500) {
		mapWidthInput = 500;
	}
	if (mapHeightInput > 200) {
		mapHeightInput = 200;
	}

	uint32_t oldWidth = mapChipField->GetNumBlockHorizontal();
	uint32_t oldHeight = mapChipField->GetNumBlockVertical();

	mapChipField->ResizeMap(static_cast<uint32_t>(mapWidthInput), static_cast<uint32_t>(mapHeightInput));

	mapEditor.SetMapSizeInputs(mapWidthInput, mapHeightInput);

	std::vector<StagePlacementData::ObjectPosition> objects = placementData.GetObjects();

	placementData.ClearObjects();

	for (const StagePlacementData::ObjectPosition& object : objects) {

		int newX = 0;
		int newY = 0;

		if (oldWidth > 1) {
			newX = (object.x * (mapWidthInput - 1) + static_cast<int>((oldWidth - 1) / 2)) / static_cast<int>(oldWidth - 1);
		}

		if (oldHeight > 1) {
			newY = (object.y * (mapHeightInput - 1) + static_cast<int>((oldHeight - 1) / 2)) / static_cast<int>(oldHeight - 1);
		}

		newX = (std::max)(0, (std::min)(newX, mapWidthInput - 1));
		newY = (std::max)(0, (std::min)(newY, mapHeightInput - 1));

		int bestX = -1;
		int bestY = -1;
		int bestDistance = 999999;

		for (int y = 0; y < mapHeightInput; y++) {
			for (int x = 0; x < mapWidthInput; x++) {

				if (mapChipField->GetMapChipTypeByIndex(x, y) == MapChipType::kBlock) {
					continue;
				}

				if (placementData.HasAnyObject(x, y)) {
					continue;
				}

				int distanceX = x - newX;
				if (distanceX < 0) {
					distanceX = -distanceX;
				}

				int distanceY = y - newY;
				if (distanceY < 0) {
					distanceY = -distanceY;
				}

				int distance = distanceX + distanceY;

				if (distance < bestDistance) {
					bestDistance = distance;
					bestX = x;
					bestY = y;
				}
			}
		}

		if (bestX != -1) {
			placementData.AddObject(object.type, bestX, bestY);
		}
	}

	blockManager.Generate(mapChipField);
	enemyManager.Generate(placementData, mapChipField);

	player->SetPosition(mapChipField->GetMapChipPositionByIndex(placementData.GetPlayerX(), placementData.GetPlayerY()));

	goal.SetPosition(mapChipField->GetMapChipPositionByIndex(placementData.GetFlagX(), placementData.GetFlagY()));

	cameraController->SetMovableAreaByMapSize(mapChipField->GetNumBlockHorizontal(), mapChipField->GetNumBlockVertical());

	cameraController->Reset();
}

void MapEditorController::UpdateObjectLegend() {

	// 配置物の凡例
	ImGui::Text("OBJECT LEGEND");
	ImGui::Separator();

	// 1段目
	ImGui::ColorButton("##LegendPlayer", ImVec4(50 / 255.0f, 150 / 255.0f, 255 / 255.0f, 1.0f), 0, ImVec2(12, 12));
	ImGui::SameLine();
	ImGui::Text("Player");
	ImGui::SameLine();

	ImGui::ColorButton("##LegendEnemy", ImVec4(255 / 255.0f, 70 / 255.0f, 70 / 255.0f, 1.0f), 0, ImVec2(12, 12));
	ImGui::SameLine();
	ImGui::Text("Enemy");
	ImGui::SameLine();

	ImGui::ColorButton("##LegendGoal", ImVec4(255 / 255.0f, 220 / 255.0f, 0.0f, 1.0f), 0, ImVec2(12, 12));
	ImGui::SameLine();
	ImGui::Text("Goal");

	ImGui::NewLine();

	// 2段目
	ImGui::ColorButton("##LegendTreasure", ImVec4(255 / 255.0f, 180 / 255.0f, 50 / 255.0f, 1.0f), 0, ImVec2(12, 12));
	ImGui::SameLine();
	ImGui::Text("Treasure");
	ImGui::SameLine();

	ImGui::ColorButton("##LegendTrap", ImVec4(180 / 255.0f, 50 / 255.0f, 255 / 255.0f, 1.0f), 0, ImVec2(12, 12));
	ImGui::SameLine();
	ImGui::Text("Trap");
	ImGui::SameLine();

	ImGui::ColorButton("##LegendItem", ImVec4(50 / 255.0f, 255 / 255.0f, 150 / 255.0f, 1.0f), 0, ImVec2(12, 12));
	ImGui::SameLine();
	ImGui::Text("Item");

	ImGui::Separator();
}

void MapEditorController::UpdateSaveControls(MapEditor& mapEditor, int stageNumber, StagePlacementData& placementData, StagePlacementDataSaver& dataSaver, MapChipField* mapChipField) {

	// 保存メッセージ
	mapEditor.UpdateSaveMessageTimer();

	static bool saveFailed = false;
	static float saveFailedTimer = 0.0f;

	if (saveFailedTimer > 0.0f) {
		saveFailedTimer -= ImGui::GetIO().DeltaTime;
	} else {
		saveFailed = false;
	}

	if (ImGui::Button("Save", ImVec2(-1.0f, 40.0f))) {

		// マップを保存
		bool mapSaved = false;

		if (stageNumber == 1) {
			mapSaved = mapChipField->SaveMapChipCsv("Resources/blocks.csv");
		} else if (stageNumber == 2) {
			mapSaved = mapChipField->SaveMapChipCsv("Resources/blocks2.csv");
		} else {
			mapSaved = mapChipField->SaveMapChipCsv("Resources/blocks3.csv");
		}

		// 配置データを保存
		bool placementSaved = dataSaver.Save(stageNumber, placementData);

		// 両方成功した場合だけ成功表示
		saveFailed = !mapSaved || !placementSaved;

		if (!saveFailed) {
			mapEditor.StartSaveMessageTimer();
		} else {
			saveFailedTimer = 3.0f;
		}
	}

	if (mapEditor.IsSaveMessageVisible()) {
		ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.3f, 1.0f), "Saved!");
	}

	if (saveFailed) {
		ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "Save Failed!");
	}
}

#endif