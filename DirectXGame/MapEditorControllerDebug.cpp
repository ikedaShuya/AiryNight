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
#include "MapEditorController.h"
#include "Player.h"
#include "StageDataLoader.h"
#include "StageMapLoader.h"
#include "StagePlacementData.h"
#include "StagePlacementDataSaver.h"

#ifdef USE_IMGUI
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace KamataEngine;

bool MapEditorController::UpdatePlayerDebug(Player* player) {

	if (!ImGui::BeginTabItem("Player Debug")) {
		return false;
	}

	ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

	bool changed = false;

	if (player != nullptr) {
		if (player->DrawDebugGui()) {
			changed = true;
		}
	}

	ImGui::EndTabItem();

	return changed;
}

void MapEditorController::UpdateEnemyDebug(EnemyManager& enemyManager) {
	if (!ImGui::BeginTabItem("Enemy Debug")) {
		return;
	}

	ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

	enemyManager.DrawDebugGui();

	ImGui::EndTabItem();
}

bool MapEditorController::UpdateCombatDebug(Player* player) {

	if (!ImGui::BeginTabItem("Combat Debug")) {
		return false;
	}

	ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

	bool changed = false;

	ImGui::Text("COMBAT PARAMETERS");
	ImGui::Separator();

	if (player != nullptr) {

		ImGui::Spacing();
		ImGui::Text("CONTACT DAMAGE");

		int contactDamage = player->GetContactDamage();

		ImGui::SetNextItemWidth(500.0f);

		if (ImGui::SliderInt("Contact Damage", &contactDamage, 0, 50)) {
			player->SetContactDamage(contactDamage);
			changed = true;
		}

		ImGui::SameLine();

		if (ImGui::Button("Reset##ContactDamage")) {
			player->SetContactDamage(4);
			changed = true;
		}

		ImGui::Separator();

		ImGui::Spacing();
		ImGui::Text("PLAYER ATTACK DAMAGE");

		int attackDamage = player->GetPlayerAttackDamage();

		ImGui::SetNextItemWidth(500.0f);

		if (ImGui::SliderInt("Player Attack Damage", &attackDamage, 0, 10)) {
			player->SetPlayerAttackDamage(attackDamage);
			changed = true;
		}

		ImGui::SameLine();

		if (ImGui::Button("Reset##PlayerAttackDamage")) {
			player->SetPlayerAttackDamage(1);
			changed = true;
		}

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		if (ImGui::Button("Reset All", ImVec2(-1.0f, 35.0f))) {
			player->SetContactDamage(4);
			player->SetPlayerAttackDamage(1);
			changed = true;
		}
	}

	ImGui::EndTabItem();

	return changed;
}

void MapEditorController::UpdateGoalDebug(Goal& goal) {

	if (!ImGui::BeginTabItem("Goal Debug")) {
		return;
	}

	ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

	ImGui::Text("Goal Parameters");

	ImGui::SameLine();

	if (ImGui::Button("Reset All##Goal")) {
		goal.ResetParameters();
	}

	// Pole
	if (ImGui::CollapsingHeader("Pole", ImGuiTreeNodeFlags_DefaultOpen)) {
		float poleWidth = goal.GetPoleWidth();
		if (ImGui::SliderFloat("Pole Width", &poleWidth, 0.05f, 2.0f))
			goal.SetPoleWidth(poleWidth);
		ImGui::SameLine();
		if (ImGui::Button("Reset##PoleWidth"))
			goal.SetPoleWidth(0.15f);

		float poleHeight = goal.GetPoleHeight();
		if (ImGui::SliderFloat("Pole Height", &poleHeight, 0.1f, 10.0f))
			goal.SetPoleHeight(poleHeight);
		ImGui::SameLine();
		if (ImGui::Button("Reset##PoleHeight"))
			goal.SetPoleHeight(4.0f);

		float poleDepth = goal.GetPoleDepth();
		if (ImGui::SliderFloat("Pole Depth", &poleDepth, 0.05f, 2.0f))
			goal.SetPoleDepth(poleDepth);
		ImGui::SameLine();
		if (ImGui::Button("Reset##PoleDepth"))
			goal.SetPoleDepth(0.15f);

		float poleOffsetY = goal.GetPoleOffsetY();
		if (ImGui::SliderFloat("Pole Offset Y", &poleOffsetY, -5.0f, 5.0f))
			goal.SetPoleOffsetY(poleOffsetY);
		ImGui::SameLine();
		if (ImGui::Button("Reset##PoleOffsetY"))
			goal.SetPoleOffsetY(1.0f);
	}

	// Flag
	if (ImGui::CollapsingHeader("Flag", ImGuiTreeNodeFlags_DefaultOpen)) {
		float flagWidth = goal.GetFlagWidth();
		if (ImGui::SliderFloat("Flag Width", &flagWidth, 0.05f, 3.0f))
			goal.SetFlagWidth(flagWidth);
		ImGui::SameLine();
		if (ImGui::Button("Reset##FlagWidth"))
			goal.SetFlagWidth(0.8f);

		float flagHeight = goal.GetFlagHeight();
		if (ImGui::SliderFloat("Flag Height", &flagHeight, 0.05f, 3.0f))
			goal.SetFlagHeight(flagHeight);
		ImGui::SameLine();
		if (ImGui::Button("Reset##FlagHeight"))
			goal.SetFlagHeight(0.5f);

		float flagDepth = goal.GetFlagDepth();
		if (ImGui::SliderFloat("Flag Depth", &flagDepth, 0.05f, 2.0f))
			goal.SetFlagDepth(flagDepth);
		ImGui::SameLine();
		if (ImGui::Button("Reset##FlagDepth"))
			goal.SetFlagDepth(0.1f);

		float flagOffsetX = goal.GetFlagOffsetX();
		if (ImGui::SliderFloat("Flag Offset X", &flagOffsetX, -3.0f, 3.0f))
			goal.SetFlagOffsetX(flagOffsetX);
		ImGui::SameLine();
		if (ImGui::Button("Reset##FlagOffsetX"))
			goal.SetFlagOffsetX(0.4f);

		float flagOffsetY = goal.GetFlagOffsetY();
		if (ImGui::SliderFloat("Flag Offset Y", &flagOffsetY, -3.0f, 6.0f))
			goal.SetFlagOffsetY(flagOffsetY);
		ImGui::SameLine();
		if (ImGui::Button("Reset##FlagOffsetY"))
			goal.SetFlagOffsetY(2.8f);
	}

	// Goal Range
	if (ImGui::CollapsingHeader("Goal Range", ImGuiTreeNodeFlags_DefaultOpen)) {
		float rangeWidth = goal.GetRangeWidth();
		if (ImGui::SliderFloat("Range Width", &rangeWidth, 0.1f, 5.0f))
			goal.SetRangeWidth(rangeWidth);
		ImGui::SameLine();
		if (ImGui::Button("Reset##RangeWidth"))
			goal.SetRangeWidth(1.0f);

		float rangeUp = goal.GetRangeUp();
		if (ImGui::SliderFloat("Range Up", &rangeUp, 0.1f, 10.0f))
			goal.SetRangeUp(rangeUp);
		ImGui::SameLine();
		if (ImGui::Button("Reset##RangeUp"))
			goal.SetRangeUp(3.0f);

		float rangeDown = goal.GetRangeDown();
		if (ImGui::SliderFloat("Range Down", &rangeDown, 0.1f, 5.0f))
			goal.SetRangeDown(rangeDown);
		ImGui::SameLine();
		if (ImGui::Button("Reset##RangeDown"))
			goal.SetRangeDown(1.0f);
	}

	ImGui::EndTabItem();
}

void MapEditorController::UpdateCameraDebug(CameraController* cameraController) {

	if (!ImGui::BeginTabItem("Camera Debug")) {
		return;
	}

	ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

	ImGui::Text("Camera Parameters");

	ImGui::SameLine();

	if (ImGui::Button("Reset All##Camera")) {
		cameraController->ResetParameters();
	}

	// 追従オフセット
	if (ImGui::CollapsingHeader("Target Offset", ImGuiTreeNodeFlags_DefaultOpen)) {

		Vector3 offset = cameraController->GetTargetOffset();

		if (ImGui::SliderFloat("Offset X", &offset.x, -30.0f, 30.0f)) {
			cameraController->SetTargetOffset(offset);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##OffsetX")) {
			offset.x = 0.0f;
			cameraController->SetTargetOffset(offset);
		}

		if (ImGui::SliderFloat("Offset Y", &offset.y, -30.0f, 30.0f)) {
			cameraController->SetTargetOffset(offset);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##OffsetY")) {
			offset.y = 0.0f;
			cameraController->SetTargetOffset(offset);
		}

		if (ImGui::SliderFloat("Offset Z", &offset.z, -50.0f, -1.0f)) {
			cameraController->SetTargetOffset(offset);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##OffsetZ")) {
			offset.z = -15.0f;
			cameraController->SetTargetOffset(offset);
		}
	}

	// 追従性能
	if (ImGui::CollapsingHeader("Follow Settings", ImGuiTreeNodeFlags_DefaultOpen)) {

		float interpolation = cameraController->GetInterpolationRate();

		if (ImGui::SliderFloat("Interpolation Rate", &interpolation, 0.01f, 1.0f)) {
			cameraController->SetInterpolationRate(interpolation);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##Interpolation")) {
			cameraController->SetInterpolationRate(0.1f);
		}

		float velocityBias = cameraController->GetVelocityBias();

		if (ImGui::SliderFloat("Velocity Bias", &velocityBias, 0.0f, 20.0f)) {
			cameraController->SetVelocityBias(velocityBias);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##VelocityBias")) {
			cameraController->SetVelocityBias(5.0f);
		}
	}

	// カメラ移動範囲
	if (ImGui::CollapsingHeader("Movable Area", ImGuiTreeNodeFlags_DefaultOpen)) {

		CameraController::Rect area = cameraController->GetMovableArea();

		if (ImGui::SliderFloat("Area Left", &area.left, -100.0f, 100.0f)) {
			cameraController->SetMovableArea(area);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##AreaLeft")) {
			area.left = 0.0f;
			cameraController->SetMovableArea(area);
		}

		if (ImGui::SliderFloat("Area Right", &area.right, -100.0f, 500.0f)) {
			cameraController->SetMovableArea(area);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##AreaRight")) {
			area.right = 100.0f;
			cameraController->SetMovableArea(area);
		}

		if (ImGui::SliderFloat("Area Bottom", &area.bottom, -100.0f, 100.0f)) {
			cameraController->SetMovableArea(area);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##AreaBottom")) {
			area.bottom = 0.0f;
			cameraController->SetMovableArea(area);
		}

		if (ImGui::SliderFloat("Area Top", &area.top, -100.0f, 200.0f)) {
			cameraController->SetMovableArea(area);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset##AreaTop")) {
			area.top = 20.0f;
			cameraController->SetMovableArea(area);
		}
	}

	// プレイヤーの画面内移動許容範囲
	if (ImGui::CollapsingHeader("Target Margin", ImGuiTreeNodeFlags_DefaultOpen)) {

		CameraController::Rect margin = CameraController::GetTargetMargin();

		ImGui::Text("Default values are fixed.");

		ImGui::Text("Left: %.2f", margin.left);
		ImGui::Text("Right: %.2f", margin.right);
		ImGui::Text("Bottom: %.2f", margin.bottom);
		ImGui::Text("Top: %.2f", margin.top);
	}

	ImGui::EndTabItem();
}

#endif