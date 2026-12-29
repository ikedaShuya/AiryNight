#define NOMINMAX
#include "Player.h"
#include "PlayerHpObserver.h"
#include <string>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

using namespace KamataEngine;

// ============================================================
// デバッグGUI
// ============================================================

bool Player::DrawDebugGui() {

	bool changed = false;

	int oldHp = hp_;
	int oldMaxHp = maxHp_;

	// 項目名とスライダーの開始位置を統一
	const float labelWidth = 135.0f;

	// Float用スライダー
	auto DrawFloat = [&](const char* label, const char* id, float* value, float min, float max, float defaultValue, const char* format) {
		ImGui::AlignTextToFramePadding();
		ImGui::Text("%s", label);
		ImGui::SameLine(labelWidth);

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 65.0f);

		if (ImGui::SliderFloat(id, value, min, max, format)) {
			changed = true;
		}

		ImGui::SameLine();

		std::string resetId = std::string("Reset") + id;
		if (ImGui::Button(resetId.c_str(), ImVec2(60, 0))) {
			*value = defaultValue;
			changed = true;
		}
	};

	// Int用スライダー
	auto DrawInt = [&](const char* label, const char* id, int* value, int min, int max, int defaultValue) {
		ImGui::AlignTextToFramePadding();
		ImGui::Text("%s", label);
		ImGui::SameLine(labelWidth);

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 65.0f);

		if (ImGui::SliderInt(id, value, min, max)) {
			changed = true;
		}

		ImGui::SameLine();

		std::string resetId = std::string("Reset") + id;
		if (ImGui::Button(resetId.c_str(), ImVec2(60, 0))) {
			*value = defaultValue;
			changed = true;
		}
	};

	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "PLAYER PARAMETERS");
	ImGui::Separator();
	ImGui::Spacing();

	ImGui::Columns(2, "PlayerDebugColumns", false);

	// 左列：移動
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "MOVEMENT");
	ImGui::Separator();

	DrawFloat("Acceleration", "##Acceleration", &acceleration_, 0.0f, 0.1f, 0.045f, "%.3f");
	DrawFloat("Attenuation", "##Attenuation", &attenuation_, 0.0f, 1.0f, 0.22f, "%.2f");
	DrawFloat("Max Run Speed", "##MaxRunSpeed", &limitRunSpeed_, 0.0f, 0.5f, 0.22f, "%.3f");
	DrawFloat("Turn Time", "##TurnTime", &timeTurn_, 0.01f, 1.0f, 0.16f, "%.2f");
	DrawFloat("Landing Attenuation", "##LandingAttenuation", &attenuationLanding_, 0.0f, 1.0f, 0.03f, "%.2f");
	DrawFloat("Wall Attenuation", "##WallAttenuation", &attenuationWall_, 0.0f, 1.0f, 0.2f, "%.2f");
	DrawFloat("Ground Search Height", "##GroundSearchHeight", &groundSearchHeight_, 0.0f, 0.5f, 0.06f, "%.2f");
	DrawFloat("Collision Blank", "##CollisionBlank", &collisionBlank_, 0.0f, 0.2f, 0.04f, "%.3f");
	DrawFloat("Wall Fall Rate", "##WallFallRate", &wallFallRate_, 0.0f, 1.0f, 0.9f, "%.2f");

	ImGui::Spacing();

	// ジャンプ
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "JUMP");
	ImGui::Separator();

	DrawFloat("Gravity", "##Gravity", &gravityAcceleration_, 0.0f, 0.1f, 0.040f, "%.3f");
	DrawFloat("Max Fall Speed", "##MaxFallSpeed", &limitFallSpeed_, 0.0f, 1.0f, 0.48f, "%.3f");
	DrawFloat("Jump Power", "##JumpPower", &jumpAcceleration_, 0.0f, 1.0f, 0.52f, "%.3f");
	DrawInt("Jump Buffer", "##JumpBufferFrame", &jumpBufferFrame_, 0, 30, 8);
	DrawInt("Max Jump Count", "##MaxJumpCount", &maxJumpCount_, 1, 5, 2);
	DrawFloat("Second Jump Fall Rate", "##SecondJumpFallRate", &secondJumpFallRate_, 0.0f, 1.0f, 0.98f, "%.2f");
	DrawFloat("Second Jump Power Rate", "##SecondJumpPowerRate", &secondJumpPowerRate_, 0.1f, 2.0f, 1.0f, "%.2f");

	// 右列
	ImGui::NextColumn();

	// プレイヤーサイズ
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "PLAYER SIZE");
	ImGui::Separator();

	DrawFloat("Width", "##Width", &width_, 0.1f, 2.0f, 0.8f, "%.2f");
	DrawFloat("Height", "##Height", &height_, 0.1f, 2.0f, 0.8f, "%.2f");

	ImGui::Spacing();

	// 攻撃
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "ATTACK");
	ImGui::Separator();

	DrawInt("Duration", "##AttackFrame", &attackFrame_, 1, 60, 12);
	DrawFloat("Attack Width", "##AttackWidth", &attackWidth_, 0.1f, 5.0f, 1.6f, "%.2f");
	DrawFloat("Attack Height", "##AttackHeight", &attackHeight_, 0.1f, 5.0f, 1.6f, "%.2f");
	DrawFloat("Attack Offset", "##AttackOffset", &attackOffset_, 0.0f, 3.0f, 0.7f, "%.2f");
	DrawFloat("Sword Offset", "##SwordOffset", &swordOffsetX_, 0.0f, 3.0f, 1.3f, "%.2f");
	DrawFloat("Sword Hitbox Length", "##SwordHitboxLength", &swordHitboxLength_, 0.1f, 3.0f, 1.0f, "%.2f");
	DrawFloat("Sword Hitbox Width", "##SwordHitboxWidth", &swordHitboxWidth_, 0.1f, 2.0f, 0.3f, "%.2f");
	DrawFloat("Sword Hitbox Height", "##SwordHitboxHeight", &swordHitboxHeight_, 0.1f, 3.0f, 0.8f, "%.2f");
	DrawFloat("Sword Hitbox Depth", "##SwordHitboxDepth", &swordHitboxDepth_, 0.1f, 2.0f, 0.15f, "%.2f");
	DrawFloat("Sword Hitbox Center", "##SwordHitboxCenter", &swordHitboxCenterRate_, 0.0f, 1.0f, 0.25f, "%.2f");

	ImGui::Spacing();

	// HP
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "HP");
	ImGui::Separator();

	DrawInt("Max HP", "##MaxHP", &maxHp_, 1, 100, 20);

	if (hp_ > maxHp_) {
		hp_ = maxHp_;
	}

	DrawInt("Current HP", "##CurrentHP", &hp_, 0, maxHp_, 20);

	ImGui::Spacing();

	if (ImGui::Button("Recover HP", ImVec2(120, 25))) {
		hp_ = maxHp_;
		changed = true;
	}

	ImGui::Spacing();

	// ダメージ
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "DAMAGE");
	ImGui::Separator();

	DrawInt("Invincible Frames", "##DamageCoolTime", &damageCoolTimeFrame_, 0, 180, 60);

	ImGui::Columns(1);

	ImGui::Spacing();
	ImGui::Separator();

	// 初期値に戻す
	if (ImGui::Button("Reset Parameters", ImVec2(180, 30))) {
		ResetDebugParameters();
		changed = true;
	}

	if (hp_ != oldHp || maxHp_ != oldMaxHp) {
		for (PlayerHpObserver* observer : observers_) {
			if (observer != nullptr) {
				observer->OnHpChanged(hp_, maxHp_);
			}
		}
	}

	return changed;
}

// デバッグパラメータを初期値に戻す
void Player::ResetDebugParameters() {

	acceleration_ = 0.045f;
	attenuation_ = 0.22f;
	limitRunSpeed_ = 0.22f;

	gravityAcceleration_ = 0.040f;
	limitFallSpeed_ = 0.48f;
	jumpAcceleration_ = 0.52f;
	jumpBufferFrame_ = 8;
	maxJumpCount_ = 2;

	width_ = 0.8f;
	height_ = 0.8f;

	attackFrame_ = 12;
	attackWidth_ = 1.6f;
	attackHeight_ = 1.6f;
	attackOffset_ = 0.7f;
	swordOffsetX_ = 1.3f;

	damageCoolTimeFrame_ = 60;

	maxHp_ = 20;
	hp_ = maxHp_;
	timeTurn_ = 0.16f;
	attenuationLanding_ = 0.03f;
	attenuationWall_ = 0.2f;
	secondJumpFallRate_ = 0.98f;
	groundSearchHeight_ = 0.06f;
	collisionBlank_ = 0.04f;
	wallFallRate_ = 0.9f;

	secondJumpPowerRate_ = 1.0f;

	swordHitboxLength_ = 1.0f;
	swordHitboxWidth_ = 0.3f;
	swordHitboxHeight_ = 0.8f;
	swordHitboxDepth_ = 0.15f;
	swordHitboxCenterRate_ = 0.25f;
}