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
#include "StageMapLoader.h"
#include "StageObjectTypeData.h"
#include "StageMapSizeData.h"

#ifdef USE_IMGUI
#include <imgui.h>

#include <algorithm>
#include <vector>

namespace {
constexpr int kMinMapWidth = 1;
constexpr int kMaxMapWidth = 500;
constexpr int kMinMapHeight = 1;
constexpr int kMaxMapHeight = 200;

constexpr int kMapSizeInputStep = 1;
constexpr int kMapSizeFastInputStep = 10;

constexpr float kMinMapCellSize = 4.0f;
constexpr float kMaxMapCellSize = 24.0f;

constexpr int kObjectLegendItemsPerRow = 3;

constexpr float kStandardButtonHeight = 40.0f;
constexpr float kCompactButtonHeight = 32.0f;
constexpr float kPresetButtonHeight = 30.0f;

const ImVec4 kSectionTitleColor(0.4f, 0.8f, 1.0f, 1.0f);
const ImVec4 kSelectedButtonColor(0.25f, 0.55f, 0.75f, 1.0f);
const ImVec4 kEnabledStatusColor(0.3f, 1.0f, 0.5f, 1.0f);
const ImVec4 kSuccessTextColor(0.2f, 1.0f, 0.3f, 1.0f);
const ImVec4 kErrorTextColor(1.0f, 0.2f, 0.2f, 1.0f);

constexpr int kMapSizePresetCount = kStageMapSizeDataCount;

constexpr int kSelectionButtonsPerRow = 2;

constexpr int kMapSizePresetButtonsPerRow = 3;

struct ToolData {
	const char* name;
	int type;
};

constexpr ToolData kToolDatas[] = {
    {"Empty", 0},
    {"Block", 1},
};

constexpr int kToolCount = sizeof(kToolDatas) / sizeof(kToolDatas[0]);

struct EditorModeData {
	const char* name;
	const char* currentText;
	int mode;
	ImVec4 color;
};

constexpr EditorModeData kEditorModes[] = {
    {"Map Mode",    "CURRENT: MAP MODE",    0, ImVec4(0.4f, 0.8f, 1.0f, 1.0f)},
    {"Object Mode", "CURRENT: OBJECT MODE", 1, ImVec4(1.0f, 0.7f, 0.3f, 1.0f)},
};

constexpr int kEditorModeCount = sizeof(kEditorModes) / sizeof(kEditorModes[0]);
} // namespace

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
	ImGui::TextColored(kSectionTitleColor, "MAP ZOOM");
	ImGui::Separator();

	float mapCellSize = mapEditor.GetMapCellSize();

	ImGui::Text("Cell Size");

	ImGui::SetNextItemWidth(-1.0f);

	if (ImGui::SliderFloat("##CellSize", &mapCellSize, kMinMapCellSize, kMaxMapCellSize, "%.1f px")) {
		mapEditor.SetMapCellSize(mapCellSize);
	}

	ImGui::TextDisabled("Min: %.1f px  /  Max: %.1f px", kMinMapCellSize, kMaxMapCellSize);
}

void MapEditorController::UpdateRangeSelect(MapEditor& mapEditor) {

	// 範囲選択
	ImGui::Spacing();
	ImGui::TextColored(kSectionTitleColor, "SELECTION");
	ImGui::Separator();

	bool isRangeSelectMode = mapEditor.IsRangeSelectMode();

	if (ImGui::Checkbox("Range Select", &isRangeSelectMode)) {
		mapEditor.SetRangeSelectMode(isRangeSelectMode);
	}

	ImGui::SameLine();

	if (isRangeSelectMode) {
		ImGui::TextColored(kEnabledStatusColor, "ON");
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
		ImGui::TextColored(kEnabledStatusColor, "ENABLED");
	} else {
		ImGui::TextDisabled("DISABLED");
	}

	ImGui::Separator();
}

void MapEditorController::UpdateEditorMode(MapEditor& mapEditor, int& editorMode) {

	float modeButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * (kEditorModeCount - 1)) / kEditorModeCount;

	ImGui::Spacing();

	// 現在のモード表示
	for (int i = 0; i < kEditorModeCount; i++) {
		if (editorMode == kEditorModes[i].mode) {
			ImGui::TextColored(kEditorModes[i].color, "%s", kEditorModes[i].currentText);
			break;
		}
	}

	ImGui::Spacing();

	// モード選択ボタン
	for (int i = 0; i < kEditorModeCount; i++) {

		bool isSelected = editorMode == kEditorModes[i].mode;

		if (isSelected) {
			ImGui::PushStyleColor(ImGuiCol_Button, kSelectedButtonColor);
		}

		if (ImGui::Button(kEditorModes[i].name, ImVec2(modeButtonWidth, kCompactButtonHeight))) {
			editorMode = kEditorModes[i].mode;
		}

		if (isSelected) {
			ImGui::PopStyleColor();
		}

		if (i < kEditorModeCount - 1) {
			ImGui::SameLine();
		}
	}

	mapEditor.SetEditorMode(editorMode);
}

void MapEditorController::UpdateObjectType(MapEditor& mapEditor) {

	ImGui::Spacing();
	ImGui::TextColored(kSectionTitleColor, "OBJECT TYPE");
	ImGui::Separator();

	int selectedObjectType = mapEditor.GetSelectedObjectType();

	float objectButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * (kSelectionButtonsPerRow - 1)) / kSelectionButtonsPerRow;

	for (int i = 0; i < kStageObjectTypeCount; i++) {

		bool isSelected = selectedObjectType == i;

		if (isSelected) {
			ImGui::PushStyleColor(ImGuiCol_Button, kSelectedButtonColor);
		}

		if (ImGui::Button(kStageObjectTypeDatas[i].name, ImVec2(objectButtonWidth, kStandardButtonHeight))) {
			selectedObjectType = i;
		}

		if (isSelected) {
			ImGui::PopStyleColor();
		}

		// 指定列数ごとに改行
		if (i % kSelectionButtonsPerRow != kSelectionButtonsPerRow - 1 && i < kStageObjectTypeCount - 1) {
			ImGui::SameLine();
		}
	}

	mapEditor.SetSelectedObjectType(selectedObjectType);
}

void MapEditorController::UpdateToolSelection(MapEditor& mapEditor, int& editMapType) {

	ImGui::Spacing();
	ImGui::TextColored(kSectionTitleColor, "TOOL");
	ImGui::Separator();

	float toolButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * (kSelectionButtonsPerRow - 1)) / kSelectionButtonsPerRow;

	for (int i = 0; i < kToolCount; i++) {

		bool isSelected = editMapType == kToolDatas[i].type;

		if (isSelected) {
			ImGui::PushStyleColor(ImGuiCol_Button, kSelectedButtonColor);
		}

		if (ImGui::Button(kToolDatas[i].name, ImVec2(toolButtonWidth, kStandardButtonHeight))) {
			editMapType = kToolDatas[i].type;
		}

		if (isSelected) {
			ImGui::PopStyleColor();
		}

		if (i % kSelectionButtonsPerRow != kSelectionButtonsPerRow - 1 && i < kToolCount - 1) {
			ImGui::SameLine();
		}
	}

	mapEditor.SetEditMapType(editMapType);
}

bool MapEditorController::UpdateMapSizeControls(
    MapEditor& mapEditor, StagePlacementData& placementData, BlockManager& blockManager, EnemyManager& enemyManager, Player* player, Goal& goal, CameraController* cameraController,
    MapChipField* mapChipField) {

	ImGui::Spacing();
	ImGui::TextColored(kSectionTitleColor, "MAP SIZE");
	ImGui::Separator();

	int mapWidthInput = mapEditor.GetMapWidthInput();
	int mapHeightInput = mapEditor.GetMapHeightInput();

	float inputWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2.0f;

	// Width
	ImGui::BeginGroup();
	ImGui::Text("Width");
	ImGui::SetNextItemWidth(inputWidth);
	ImGui::InputInt("##MapWidth", &mapWidthInput, kMapSizeInputStep, kMapSizeFastInputStep);
	ImGui::EndGroup();

	ImGui::SameLine();

	// Height
	ImGui::BeginGroup();
	ImGui::Text("Height");
	ImGui::SetNextItemWidth(inputWidth);
	ImGui::InputInt("##MapHeight", &mapHeightInput, kMapSizeInputStep, kMapSizeFastInputStep);
	ImGui::EndGroup();

	ImGui::Text("Presets");

	// プリセット数に合わせてボタン幅を計算
	float presetButtonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * (kMapSizePresetButtonsPerRow - 1)) / kMapSizePresetButtonsPerRow;

	for (int i = 0; i < kMapSizePresetCount; i++) {

		if (ImGui::Button(kStageMapSizeDatas[i].name, ImVec2(presetButtonWidth, kPresetButtonHeight))) {
			mapWidthInput = kStageMapSizeDatas[i].width;
			mapHeightInput = kStageMapSizeDatas[i].height;
		}

		if (i % kMapSizePresetButtonsPerRow != kMapSizePresetButtonsPerRow - 1 && i < kMapSizePresetCount - 1) {
			ImGui::SameLine();
		}
	}

	mapEditor.SetMapSizeInputs(mapWidthInput, mapHeightInput);

	bool changed = false;

	if (ImGui::Button("Apply Map Size", ImVec2(-1.0f, kCompactButtonHeight))) {
		changed = true;

		ApplyMapSize(mapEditor, mapWidthInput, mapHeightInput, placementData, blockManager, enemyManager, player, goal, cameraController, mapChipField);
	}

	ImGui::Text("Min: %d x %d / Max: %d x %d", kMinMapWidth, kMinMapHeight, kMaxMapWidth, kMaxMapHeight);
	ImGui::Separator();

	return changed;
}

void MapEditorController::ApplyMapSize(
    MapEditor& mapEditor, int& mapWidthInput, int& mapHeightInput, StagePlacementData& placementData, BlockManager& blockManager, EnemyManager& enemyManager, Player* player, Goal& goal,
    CameraController* cameraController, MapChipField* mapChipField) {

	// 入力値を範囲内に収める
	mapWidthInput = (std::max)(kMinMapWidth, (std::min)(mapWidthInput, kMaxMapWidth));
	mapHeightInput = (std::max)(kMinMapHeight, (std::min)(mapHeightInput, kMaxMapHeight));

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

	for (int i = 0; i < kStageObjectTypeCount; i++) {

		const StageObjectTypeData& data = kStageObjectTypeDatas[i];

		ImGui::ColorButton(data.name, ImVec4(data.red / 255.0f, data.green / 255.0f, data.blue / 255.0f, 1.0f), 0, ImVec2(12, 12));

		ImGui::SameLine();
		ImGui::Text("%s", data.name);

		// 指定列数ごとに改行
		if (i % kObjectLegendItemsPerRow != kObjectLegendItemsPerRow - 1 && i < kStageObjectTypeCount - 1) {
			ImGui::SameLine();
		}
	}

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

	if (ImGui::Button("Save", ImVec2(-1.0f, kStandardButtonHeight))) {

		// マップを保存
		bool mapSaved = false;

		mapSaved = mapChipField->SaveMapChipCsv(StageMapLoader::GetMapFilePath(stageNumber));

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
		ImGui::TextColored(kSuccessTextColor, "Saved!");
	}

	if (saveFailed) {
		ImGui::TextColored(kErrorTextColor, "Save Failed!");
	}
}

#endif