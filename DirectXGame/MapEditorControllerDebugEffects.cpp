#include "CollisionManager.h"
#include "GameClearEffect.h"
#include "GameOverEffect.h"
#include "GameStartEffect.h"
#include "HpBar.h"
#include "MapEditorController.h"

#ifdef USE_IMGUI
#include <imgui.h>

using namespace KamataEngine;

void MapEditorController::UpdateEffectDebug(GameStartEffect& gameStartEffect, GameOverEffect& gameOverEffect, GameClearEffect& gameClearEffect) {

	// GameStart Effect Debug
	if (ImGui::BeginTabItem("GameStart Debug")) {

		ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

		ImGui::Text("GAME START EFFECT PARAMETERS");
		ImGui::Separator();

		int stagePreviewFrame = gameStartEffect.GetStagePreviewFrame();
		if (ImGui::SliderInt("Stage Preview Frame", &stagePreviewFrame, 0, 300)) {
			gameStartEffect.SetStagePreviewFrame(stagePreviewFrame);
		}

		int countdownFrame = gameStartEffect.GetCountdownFrame();
		if (ImGui::SliderInt("Countdown Frame", &countdownFrame, 3, 300)) {
			gameStartEffect.SetCountdownFrame(countdownFrame);
		}

		int goFrame = gameStartEffect.GetGoFrame();
		if (ImGui::SliderInt("GO Frame", &goFrame, 1, 120)) {
			gameStartEffect.SetGoFrame(goFrame);
		}

		ImGui::Separator();

		if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
			gameStartEffect.ResetParameters();
		}

		ImGui::EndTabItem();
	}

	// GameOver Effect Debug
	if (ImGui::BeginTabItem("GameOver Debug")) {

		ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

		ImGui::Text("GAME OVER EFFECT PARAMETERS");
		ImGui::Separator();

		ImGui::Text("Duration");

		int gameOverFrame = gameOverEffect.GetGameOverFrame();
		if (ImGui::SliderInt("GameOver Frame", &gameOverFrame, 2, 300)) {
			gameOverEffect.SetGameOverFrame(gameOverFrame);
		}

		int flashFrame = gameOverEffect.GetFlashFrame();
		if (ImGui::SliderInt("Flash Frame", &flashFrame, 1, gameOverFrame - 1)) {
			gameOverEffect.SetFlashFrame(flashFrame);
		}

		ImGui::Separator();
		ImGui::Text("Camera Zoom");

		int zoomFrame = gameOverEffect.GetZoomFrame();
		if (ImGui::SliderInt("Zoom Frame", &zoomFrame, 1, 120)) {
			gameOverEffect.SetZoomFrame(zoomFrame);
		}

		float zoomAmount = gameOverEffect.GetZoomAmount();
		if (ImGui::SliderFloat("Zoom Amount", &zoomAmount, 0.0f, 0.8f)) {
			gameOverEffect.SetZoomAmount(zoomAmount);
		}

		ImGui::Separator();
		ImGui::Text("Red Flash");

		float flashAlpha = gameOverEffect.GetFlashAlpha();
		if (ImGui::SliderFloat("Flash Alpha", &flashAlpha, 0.0f, 1.0f)) {
			gameOverEffect.SetFlashAlpha(flashAlpha);
		}

		ImGui::Separator();

		if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
			gameOverEffect.ResetParameters();
		}

		ImGui::EndTabItem();
	}

	// GameClear Effect Debug
	if (ImGui::BeginTabItem("GameClear Debug")) {

		ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

		ImGui::Text("GAME CLEAR EFFECT PARAMETERS");
		ImGui::Separator();

		int gameClearFrame = gameClearEffect.GetGameClearFrame();
		if (ImGui::SliderInt("GameClear Frame", &gameClearFrame, 1, 300)) {
			gameClearEffect.SetGameClearFrame(gameClearFrame);
		}

		ImGui::Separator();
		ImGui::Text("White Flash");

		int flashFrame = gameClearEffect.GetFlashFrame();
		if (ImGui::SliderInt("Flash Frame", &flashFrame, 1, gameClearFrame)) {
			gameClearEffect.SetFlashFrame(flashFrame);
		}

		float flashAlpha = gameClearEffect.GetFlashAlpha();
		if (ImGui::SliderFloat("Flash Alpha", &flashAlpha, 0.0f, 1.0f)) {
			gameClearEffect.SetFlashAlpha(flashAlpha);
		}

		ImGui::Separator();

		if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
			gameClearEffect.ResetParameters();
		}

		ImGui::EndTabItem();
	}
}

void MapEditorController::UpdateHpBarDebug(HpBar& hpBar) {

	if (!ImGui::BeginTabItem("HpBar Debug")) {
		return;
	}

	ImGui::SetWindowSize(ImVec2(760, 500), ImGuiCond_Always);

	ImGui::Text("HP BAR PARAMETERS");
	ImGui::Separator();

	Vector2 position = hpBar.GetPosition();
	Vector2 size = hpBar.GetSize();

	ImGui::Text("Position");

	if (ImGui::SliderFloat("Position X", &position.x, 0.0f, 1280.0f)) {
		hpBar.SetPosition(position);
	}

	if (ImGui::SliderFloat("Position Y", &position.y, 0.0f, 720.0f)) {
		hpBar.SetPosition(position);
	}

	ImGui::Separator();
	ImGui::Text("Size");

	if (ImGui::SliderFloat("Width", &size.x, 1.0f, 500.0f)) {
		hpBar.SetSize(size);
	}

	if (ImGui::SliderFloat("Height", &size.y, 1.0f, 100.0f)) {
		hpBar.SetSize(size);
	}

	ImGui::Separator();

	if (ImGui::Button("Reset Parameters", ImVec2(-1.0f, 35.0f))) {
		hpBar.ResetParameters();
	}

	ImGui::EndTabItem();
}

void MapEditorController::UpdateParticleDebug(CollisionManager& collisionManager) {

	if (!ImGui::BeginTabItem("Particle Debug")) {
		return;
	}

	ImGui::SetWindowSize(ImVec2(760, 720), ImGuiCond_Always);

	ImGui::Text("ATTACK PARTICLE PARAMETERS");
	ImGui::Separator();

	auto& attack = collisionManager.GetAttackSettings();

	ImGui::SliderInt("Attack Count", &attack.count, 1, 50);
	ImGui::SliderFloat("Attack Min Speed", &attack.minSpeed, 0.01f, 0.5f);
	ImGui::SliderFloat("Attack Max Speed", &attack.maxSpeed, 0.01f, 0.5f);
	ImGui::SliderFloat("Attack Min Scale", &attack.minScale, 0.01f, 0.5f);
	ImGui::SliderFloat("Attack Max Scale", &attack.maxScale, 0.01f, 0.8f);
	ImGui::SliderInt("Attack Min Life", &attack.minLifeTime, 1, 120);
	ImGui::SliderInt("Attack Max Life", &attack.maxLifeTime, 1, 120);
	ImGui::SliderFloat("Attack Acceleration", &attack.accelerationRate, 0.0f, 0.1f);
	ImGui::SliderFloat("Attack Rotation X", &attack.rotationSpeedX, 0.0f, 1.0f);
	ImGui::SliderFloat("Attack Rotation Y", &attack.rotationSpeedY, 0.0f, 1.0f);
	ImGui::SliderFloat("Attack Rotation Z", &attack.rotationSpeedZ, 0.0f, 1.0f);

	// 最小値と最大値の逆転を防止
	if (attack.maxSpeed < attack.minSpeed) {
		attack.maxSpeed = attack.minSpeed;
	}

	if (attack.maxScale < attack.minScale) {
		attack.maxScale = attack.minScale;
	}

	if (attack.maxLifeTime < attack.minLifeTime) {
		attack.maxLifeTime = attack.minLifeTime;
	}

	if (ImGui::Button("Reset Attack Parameters", ImVec2(-1.0f, 30.0f))) {
		attack.count = 12;
		attack.minSpeed = 0.08f;
		attack.maxSpeed = 0.18f;
		attack.minScale = 0.12f;
		attack.maxScale = 0.245f;
		attack.minLifeTime = 30;
		attack.maxLifeTime = 45;
		attack.accelerationRate = 0.02f;
		attack.rotationSpeedX = 0.1f;
		attack.rotationSpeedY = 0.2f;
		attack.rotationSpeedZ = 0.15f;
	}

	ImGui::Spacing();
	ImGui::Separator();

	ImGui::Text("DEATH PARTICLE PARAMETERS");
	ImGui::Separator();

	auto& death = collisionManager.GetDeathSettings();

	ImGui::SliderInt("Death Count", &death.count, 1, 100);
	ImGui::SliderFloat("Death Min Speed", &death.minSpeed, 0.01f, 0.5f);
	ImGui::SliderFloat("Death Max Speed", &death.maxSpeed, 0.01f, 0.5f);
	ImGui::SliderFloat("Death Min Scale", &death.minScale, 0.01f, 0.5f);
	ImGui::SliderFloat("Death Max Scale", &death.maxScale, 0.01f, 0.8f);
	ImGui::SliderInt("Death Life", &death.lifeTime, 1, 120);
	ImGui::SliderFloat("Death Acceleration", &death.accelerationRate, 0.0f, 0.1f);
	ImGui::SliderFloat("Death Upward Acceleration", &death.upwardAcceleration, 0.0f, 0.005f);
	ImGui::SliderFloat("Death Rotation Speed", &death.rotationSpeed, 0.0f, 5.0f);

	// 最小値と最大値の逆転を防止
	if (death.maxSpeed < death.minSpeed) {
		death.maxSpeed = death.minSpeed;
	}

	if (death.maxScale < death.minScale) {
		death.maxScale = death.minScale;
	}

	if (ImGui::Button("Reset Death Parameters", ImVec2(-1.0f, 30.0f))) {
		death.count = 45;
		death.minSpeed = 0.06f;
		death.maxSpeed = 0.16f;
		death.minScale = 0.10f;
		death.maxScale = 0.385f;
		death.lifeTime = 45;
		death.accelerationRate = 0.015f;
		death.upwardAcceleration = 0.0003f;
		death.rotationSpeed = 1.0f;
	}

	ImGui::EndTabItem();
}

#endif