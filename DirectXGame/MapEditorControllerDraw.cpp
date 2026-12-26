#include "MapChipField.h"
#include "MapEditor.h"
#include "MapEditorController.h"
#include "StagePlacementData.h"
#include "StageObjectTypeData.h"

#ifdef USE_IMGUI
#include <algorithm>
#include <cmath>
#include <imgui.h>

using namespace KamataEngine;

// オブジェクトの描画関数
using ObjectDrawFunction = void (*)(ImDrawList*, ImVec2, float, float, int, ImU32);

// 円形描画
void DrawObjectCircle(ImDrawList* drawList, ImVec2 center, float cellSize, float, int, ImU32 color) { drawList->AddCircleFilled(center, cellSize * 0.45f, color); }

// 敵の描画
void DrawObjectEnemy(ImDrawList* drawList, ImVec2 center, float cellSize, float, int, ImU32 color) {
	drawList->AddCircleFilled(center, cellSize * 0.45f, color);
	drawList->AddCircle(center, cellSize * 0.45f, IM_COL32(255, 255, 255, 255), 0, 2.0f);
}

// ゴールの描画
void DrawObjectGoal(ImDrawList* drawList, ImVec2 center, float cellSize, float, int, ImU32 color) {
	drawList->AddRectFilled(ImVec2(center.x - cellSize * 0.45f, center.y - cellSize * 0.45f), ImVec2(center.x + cellSize * 0.45f, center.y + cellSize * 0.45f), color);
}

// ゲートの描画
void DrawObjectGate(ImDrawList* drawList, ImVec2 center, float cellSize, float mapStartY, int objectY, ImU32 color) {
	ImVec2 p1 = {center.x - cellSize * 0.3f, mapStartY + objectY * cellSize};
	ImVec2 p2 = {center.x + cellSize * 0.3f, mapStartY + (objectY + 2) * cellSize};

	drawList->AddRectFilled(p1, p2, color);
}

// オブジェクトの種類と描画関数の対応表
struct ObjectDrawData {
	StageObjectType type;
	ObjectDrawFunction drawFunction;
};

constexpr ObjectDrawData kObjectDrawTable[] = {
    {StageObjectType::Player,   DrawObjectCircle},
    {StageObjectType::Enemy,    DrawObjectEnemy },
    {StageObjectType::Goal,     DrawObjectGoal  },
    {StageObjectType::Treasure, DrawObjectCircle},
    {StageObjectType::Trap,     DrawObjectCircle},
    {StageObjectType::Item,     DrawObjectCircle},
    {StageObjectType::Gate,     DrawObjectGate  },
};

// オブジェクトの種類から描画関数を取得
ObjectDrawFunction GetObjectDrawFunction(StageObjectType type) {

	for (const ObjectDrawData& data : kObjectDrawTable) {
		if (data.type == type) {
			return data.drawFunction;
		}
	}

	return DrawObjectCircle;
}

// マップチップの種類と描画色の対応表
struct MapChipDrawData {
	MapChipType type;
	ImU32 color;
};

constexpr MapChipDrawData kMapChipDrawTable[] = {
    {MapChipType::kBlock, IM_COL32(90, 130, 190, 255)},
    {MapChipType::kBlank, IM_COL32(45, 55,  65,  255)},
};

void MapEditorController::DrawMap(
    MapEditor& mapEditor, StagePlacementData& placementData, MapChipField* mapChipField, int editorMode, int editMapType, bool canEditMap, bool isHovered, int mouseX, int mouseY, float cellSize,
    ImVec2 mapStart) {

	// マップ描画
	ImDrawList* drawList = ImGui::GetWindowDrawList();

	// 現在の編集モードを表示
	if (editorMode == 1) {
		int selectedType = mapEditor.GetSelectedObjectType();

		int objectTypeCount = kStageObjectTypeCount;

		const char* objectName = "Unknown";

		if (selectedType >= 0 && selectedType < objectTypeCount) {
			objectName = kStageObjectTypeDatas[selectedType].name;
		}

		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "PLACING: %s", objectName);
	} else {
		if (editMapType == 0) {
			ImGui::TextColored(ImVec4(0.7f, 0.8f, 0.9f, 1.0f), "TOOL: EMPTY");
		} else {
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "TOOL: BLOCK");
		}
	}

	if (isHovered) {
		ImGui::SameLine();

		ImGui::TextColored(ImVec4(0.4f, 0.9f, 1.0f, 1.0f), "POSITION: X %d / Y %d", mouseX, mouseY);
	}

	ImGui::SetCursorScreenPos(mapStart);

	// マップ描画範囲を制限
	ImVec2 clipMin = ImGui::GetWindowPos();
	ImVec2 clipMax = ImVec2(clipMin.x + ImGui::GetWindowSize().x, clipMin.y + ImGui::GetWindowSize().y);

	drawList->PushClipRect(clipMin, clipMax, true);

	// 現在表示されている範囲を取得
	ImVec2 visibleMin = drawList->GetClipRectMin();
	ImVec2 visibleMax = drawList->GetClipRectMax();

	// 表示範囲に入っているセルの開始位置と終了位置
	int startX = static_cast<int>(std::floor((visibleMin.x - mapStart.x) / cellSize));
	int endX = static_cast<int>(std::ceil((visibleMax.x - mapStart.x) / cellSize));

	int startY = static_cast<int>(std::floor((visibleMin.y - mapStart.y) / cellSize));
	int endY = static_cast<int>(std::ceil((visibleMax.y - mapStart.y) / cellSize));

	// マップの範囲内に制限
	startX = (std::max)(0, startX);
	startY = (std::max)(0, startY);

	endX = (std::min)(static_cast<int>(mapChipField->GetNumBlockHorizontal()), endX);
	endY = (std::min)(static_cast<int>(mapChipField->GetNumBlockVertical()), endY);

	// 表示されているセルだけ描画
	for (int y = startY; y < endY; y++) {

		for (int x = startX; x < endX; x++) {

			ImVec2 p1 = {mapStart.x + x * cellSize, mapStart.y + y * cellSize};
			ImVec2 p2 = {p1.x + cellSize, p1.y + cellSize};

			MapChipType chipType = mapChipField->GetMapChipTypeByIndex(x, y);

			// 初期色
			ImU32 color = IM_COL32(45, 55, 65, 255);

			// 対応表から色を取得
			for (const MapChipDrawData& data : kMapChipDrawTable) {
				if (data.type == chipType) {
					color = data.color;
					break;
				}
			}

			drawList->AddRectFilled(p1, p2, color);

			// セルの境界線
			drawList->AddRect(p1, p2, IM_COL32(25, 30, 38, 255), 0.0f, 0, 1.0f);
		}
	}

	// マウス位置のマスをハイライト
	if (canEditMap) {
		ImVec2 p1 = {mapStart.x + mouseX * cellSize, mapStart.y + mouseY * cellSize};

		ImVec2 p2 = {p1.x + cellSize, p1.y + cellSize};

		drawList->AddRectFilled(p1, p2, IM_COL32(255, 255, 255, 45));

		drawList->AddRect(p1, p2, IM_COL32(255, 255, 0, 255), 0.0f, 0, 2.0f);
	}

	// 配置物の描画
	for (const StagePlacementData::ObjectPosition& object : placementData.GetObjects()) {

		// 画面外の配置物は描画しない
		if (object.x < startX || object.x >= endX || object.y < startY || object.y >= endY) {
			continue;
		}

		ImVec2 center = {mapStart.x + (object.x + 0.5f) * cellSize, mapStart.y + (object.y + 0.5f) * cellSize};

		const StageObjectTypeData* objectData = GetStageObjectTypeData(object.type);

		ImU32 color = IM_COL32(255, 255, 255, 255);

		if (objectData != nullptr) {
			color = IM_COL32(objectData->red, objectData->green, objectData->blue, 255);
		}

		// 描画関数を取得
		ObjectDrawFunction drawFunction = GetObjectDrawFunction(object.type);

		// 描画
		drawFunction(drawList, center, cellSize, mapStart.y, object.y, color);
	}

	// 配置予定オブジェクトのプレビュー
	if (editorMode == 1 && canEditMap) {

		int selectedType = mapEditor.GetSelectedObjectType();

		ImVec2 center = {mapStart.x + (mouseX + 0.5f) * cellSize, mapStart.y + (mouseY + 0.5f) * cellSize};

		StageObjectType selectedObjectType = static_cast<StageObjectType>(selectedType);

		const StageObjectTypeData* previewData = GetStageObjectTypeData(selectedObjectType);

		ImU32 previewColor = IM_COL32(255, 255, 255, 120);

		if (previewData != nullptr) {
			previewColor = IM_COL32(previewData->red, previewData->green, previewData->blue, 120);
		}

		bool canPlaceObject = mapChipField->GetMapChipTypeByIndex(mouseX, mouseY) == MapChipType::kBlank && !placementData.HasAnyObject(mouseX, mouseY);

		if (static_cast<StageObjectType>(selectedType) == StageObjectType::Gate) {
			canPlaceObject = canPlaceObject && mouseY + 1 < static_cast<int>(mapChipField->GetNumBlockVertical()) && mapChipField->GetMapChipTypeByIndex(mouseX, mouseY + 1) == MapChipType::kBlank &&
			                 !placementData.HasAnyObject(mouseX, mouseY + 1);
		}

		// 配置できない場所は赤色にする
		if (!canPlaceObject) {
			previewColor = IM_COL32(255, 50, 50, 150);
		}

		// 描画関数を取得
		ObjectDrawFunction drawFunction = GetObjectDrawFunction(selectedObjectType);

		// プレビューを描画
		drawFunction(drawList, center, cellSize, mapStart.y, mouseY, previewColor);
	}

	// 範囲選択中の枠
	if (mapEditor.IsSelectingMapRange()) {

		int minX = mapEditor.GetRangeStartX();
		int maxX = mapEditor.GetRangeEndX();
		int minY = mapEditor.GetRangeStartY();
		int maxY = mapEditor.GetRangeEndY();

		if (minX > maxX) {
			int temp = minX;
			minX = maxX;
			maxX = temp;
		}

		if (minY > maxY) {
			int temp = minY;
			minY = maxY;
			maxY = temp;
		}

		ImVec2 p1 = {mapStart.x + minX * cellSize, mapStart.y + minY * cellSize};
		ImVec2 p2 = {mapStart.x + (maxX + 1) * cellSize, mapStart.y + (maxY + 1) * cellSize};

		int selectedWidth = maxX - minX + 1;
		int selectedHeight = maxY - minY + 1;

		char selectionText[64];
		sprintf_s(selectionText, "SELECTED: %d x %d", selectedWidth, selectedHeight);

		drawList->AddText(ImVec2(p1.x, p1.y - 18.0f), IM_COL32(255, 220, 0, 255), selectionText);

		drawList->AddRectFilled(p1, p2, IM_COL32(50, 150, 255, 55));
			
		drawList->AddRect(p1, p2, IM_COL32(50, 180, 255, 255), 0.0f, 0, 3.0f);
	}

	drawList->PopClipRect();
}

#endif