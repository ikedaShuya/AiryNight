#include "Enemy.h"
#include "EnemyManager.h"

#ifdef USE_IMGUI
#include <imgui.h>

namespace {

// float型のパラメータ設定
struct EnemyFloatParameterData {
	const char* label;
	float EnemyParameters::* member;
	float minValue;
	float maxValue;
};

// int型のパラメータ設定
struct EnemyIntParameterData {
	const char* label;
	int EnemyParameters::* member;
	int minValue;
	int maxValue;
};

// 移動
constexpr EnemyFloatParameterData kMovementParameters[] = {
    {"Walk Speed",    &EnemyParameters::walkSpeed,    0.001f, 0.1f },
    {"Move Duration", &EnemyParameters::moveDuration, 0.1f,   10.0f},
    {"Wait Duration", &EnemyParameters::waitDuration, 0.1f,   10.0f},
};

// サイズ・衝突
constexpr EnemyFloatParameterData kSizeParameters[] = {
    {"Width",                &EnemyParameters::width,              0.1f, 2.0f},
    {"Height",               &EnemyParameters::height,             0.1f, 2.0f},
    {"Blank",                &EnemyParameters::blank,              0.0f, 0.2f},
    {"Floor Ahead Distance", &EnemyParameters::floorAheadDistance, 0.0f, 1.0f},
};

// 落下
constexpr EnemyFloatParameterData kFallingParameters[] = {
    {"Gravity",        &EnemyParameters::gravity,      0.001f, 0.1f},
    {"Max Fall Speed", &EnemyParameters::maxFallSpeed, 0.01f,  2.0f},
    {"Fall Death Y",   &EnemyParameters::fallDeathY,   -30.0f, 0.0f},
};

// HP・ダメージ
constexpr EnemyIntParameterData kHpParameters[] = {
    {"Max HP",           &EnemyParameters::maxHp,           1, 20 },
    {"Invincible Frame", &EnemyParameters::invincibleFrame, 0, 120},
};

// ノックバック
constexpr EnemyFloatParameterData kKnockbackParameters[] = {
    {"Knockback Attenuation",    &EnemyParameters::knockbackAttenuation,   0.0f, 1.0f},
    {"Knockback Power",          &EnemyParameters::knockbackPower,         0.0f, 1.0f},
    {"Knockback Turn Threshold", &EnemyParameters::knockbackTurnThreshold, 0.0f, 0.1f},
};

// アニメーション
constexpr EnemyFloatParameterData kAnimationParameters[] = {
    {"Base Angle",       &EnemyParameters::baseAngle,      -3.14f, 3.14f},
    {"Neck Roll Angle",  &EnemyParameters::neckRollAngle,  0.0f,   3.14f},
    {"Neck Roll Speed",  &EnemyParameters::neckRollSpeed,  0.0f,   10.0f},
    {"Neck Nod Angle",   &EnemyParameters::neckNodAngle,   0.0f,   1.5f },
    {"Neck Nod Speed",   &EnemyParameters::neckNodSpeed,   0.0f,   10.0f},
    {"Body Sway Amount", &EnemyParameters::bodySwayAmount, 0.0f,   0.1f },
    {"Body Sway Speed",  &EnemyParameters::bodySwaySpeed,  0.0f,   5.0f },
    {"Return Speed",     &EnemyParameters::returnSpeed,    0.001f, 1.0f },
};

// float型スライダーの共通描画
template<size_t N> void DrawFloatParameters(EnemyParameters& p, const EnemyFloatParameterData (&data)[N]) {

	const EnemyParameters defaultParameters{};

	for (const auto& item : data) {
		ImGui::SliderFloat(item.label, &(p.*item.member), item.minValue, item.maxValue);

		ImGui::SameLine();

		ImGui::PushID(item.label);

		if (ImGui::Button("Reset")) {
			p.*item.member = defaultParameters.*item.member;
		}

		ImGui::PopID();
	}
}

// int型スライダーの共通描画
template<size_t N> bool DrawIntParameters(EnemyParameters& p, const EnemyIntParameterData (&data)[N]) {

	const EnemyParameters defaultParameters{};
	bool changed = false;

	for (const auto& item : data) {
		if (ImGui::SliderInt(item.label, &(p.*item.member), item.minValue, item.maxValue)) {

			changed = true;
		}

		ImGui::SameLine();

		ImGui::PushID(item.label);

		if (ImGui::Button("Reset")) {
			p.*item.member = defaultParameters.*item.member;
			changed = true;
		}

		ImGui::PopID();
	}

	return changed;
}

} // namespace

#endif

void EnemyManager::DrawDebugGui() {
#ifdef USE_IMGUI

	EnemyParameters& p = Enemy::GetParameters();

	ImGui::Text("Enemy Parameters");
	ImGui::SameLine();

	// 全パラメータを初期値に戻す
	if (ImGui::Button("Reset All")) {
		p = EnemyParameters{};

		for (const auto& enemy : enemies_) {
			enemy->SetMaxHp(p.maxHp);
		}
	}

	// 移動
	if (ImGui::CollapsingHeader("Movement", ImGuiTreeNodeFlags_DefaultOpen)) {
		DrawFloatParameters(p, kMovementParameters);
	}

	// サイズ・衝突
	if (ImGui::CollapsingHeader("Size / Collision", ImGuiTreeNodeFlags_DefaultOpen)) {
		DrawFloatParameters(p, kSizeParameters);
	}

	// 落下
	if (ImGui::CollapsingHeader("Falling", ImGuiTreeNodeFlags_DefaultOpen)) {
		DrawFloatParameters(p, kFallingParameters);
	}

	// HP・ダメージ
	if (ImGui::CollapsingHeader("HP / Damage", ImGuiTreeNodeFlags_DefaultOpen)) {
		const int previousMaxHp = p.maxHp;

		DrawIntParameters(p, kHpParameters);

		// 最大HPが変わった場合のみ反映
		if (p.maxHp != previousMaxHp) {
			for (const auto& enemy : enemies_) {
				enemy->SetMaxHp(p.maxHp);
			}
		}
	}

	// ノックバック
	if (ImGui::CollapsingHeader("Knockback", ImGuiTreeNodeFlags_DefaultOpen)) {
		DrawFloatParameters(p, kKnockbackParameters);
	}

	// アニメーション
	if (ImGui::CollapsingHeader("Animation", ImGuiTreeNodeFlags_DefaultOpen)) {
		DrawFloatParameters(p, kAnimationParameters);
	}

#endif
}