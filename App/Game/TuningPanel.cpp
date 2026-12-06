#include "TuningPanel.h"

#include "SceneNames.h"
#include "SettingsFile.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

using namespace KujataEngine;

TuningPanel::TuningPanel(PlayerSettings* player, EnemySettings* enemy, GameSettings* game, DebugSettings* debug, const std::filesystem::path& filePath, const std::string* stageError) {
	stageError_ = stageError;
	player_ = player;
	enemy_ = enemy;
	game_ = game;
	debug_ = debug;
	filePath_ = filePath;
}

void TuningPanel::Start() {
	sceneSwitcher_ = GetService<ISceneSwitcher>();
}

#ifdef USE_IMGUI

namespace {

// Ctrlを押しながらのクリックで数を打ち込んでも、範囲から出ないようにする。
constexpr ImGuiSliderFlags kClamp = ImGuiSliderFlags_AlwaysClamp;

void SliderFloat(const char* label, float* value, float minValue, float maxValue, const char* format = "%.2f") {
	ImGui::SliderFloat(label, value, minValue, maxValue, format, kClamp);
}

void SliderInt(const char* label, int* value, int minValue, int maxValue) {
	ImGui::SliderInt(label, value, minValue, maxValue, "%d", kClamp);
}

void DragVector3(const char* label, Vector3* value) {
	ImGui::DragFloat3(label, &value->x, 0.005f, -3.0f, 3.0f, "%.3f", kClamp);
}

void DragSize(const char* label, Vector3* value) {
	ImGui::DragFloat3(label, &value->x, 0.01f, 0.05f, 3.0f, "%.2f", kClamp);
}

void DrawGun(GunModel* gun) {
	DragVector3("握る位置", &gun->gripPoint);
	DragVector3("銃口の位置", &gun->muzzlePoint);
	SliderFloat("銃の大きさ", &gun->scale, 0.1f, 2.0f);
}

/// <summary>
/// ゲームを作り直すまで効かない項目の見出しを出す。
/// </summary>
void RebuildHeading() {
	ImGui::SeparatorText("作り直すと効く");
}

} // namespace

void TuningPanel::Update() {
	debug_->isPanelUsingMouse = ImGui::GetIO().WantCaptureMouse;

	ImGui::SetNextWindowPos({10.0f, 10.0f}, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({380.0f, 520.0f}, ImGuiCond_FirstUseEver);
	if (ImGui::Begin("調整")) {
		DrawFileButtons();
		if (ImGui::BeginTabBar("tabs")) {
			if (ImGui::BeginTabItem("ステージ")) {
				DrawStageTab();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("自機")) {
				DrawPlayerTab();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("敵")) {
				DrawEnemyTab();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("全体")) {
				DrawGameTab();
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("デバッグ")) {
				DrawDebugTab();
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
	}
	ImGui::End();
}

void TuningPanel::DrawFileButtons() {
	std::string error;
	if (ImGui::Button("保存")) {
		status_ = SaveSettings(filePath_, *player_, *enemy_, *game_, &error) ? "保存しました。" : "保存できません: " + error;
	}
	ImGui::SameLine();
	if (ImGui::Button("読込")) {
		status_ = LoadSettings(filePath_, player_, enemy_, game_, &error) ? "読み込みました。" : "読み込めません: " + error;
	}
	ImGui::SameLine();
	if (ImGui::Button("ゲームを作り直す")) {
		sceneSwitcher_->ChangeScene(SceneName::kGame);
	}
	if (!status_.empty()) {
		ImGui::TextWrapped("%s", status_.c_str());
	}
}

void TuningPanel::DrawStageTab() {
	for (int number = 1; number <= 3; number++) {
		const std::string label = "ステージ " + std::to_string(number);
		if (ImGui::RadioButton(label.c_str(), debug_->stageNumber == number)) {
			debug_->stageNumber = number;
			sceneSwitcher_->ChangeScene(SceneName::kGame);
		}
	}
	ImGui::TextWrapped("マップは Data/Stages のCSVで直し、保存してから「ゲームを作り直す」を押します。");
	if (!stageError_->empty()) {
		ImGui::TextColored({1.0f, 0.4f, 0.4f, 1.0f}, "読めないので、前のマップを出しています。");
		ImGui::TextWrapped("%s", stageError_->c_str());
	}
}

void TuningPanel::DrawPlayerTab() {
	ImGui::PushID("player");
	if (ImGui::CollapsingHeader("移動と射撃", ImGuiTreeNodeFlags_DefaultOpen)) {
		SliderFloat("移動速度", &player_->moveSpeed, 0.0f, 10.0f);
		SliderFloat("構え中の速さの割合", &player_->aimingSpeedScale, 0.0f, 1.0f);
		SliderFloat("走る速さの割合", &player_->sprintSpeedScale, 1.0f, 3.0f);
		SliderFloat("撃つ間隔(秒)", &player_->fireInterval, 0.05f, 2.0f);
		SliderFloat("弾の速さ", &player_->bulletSpeed, 1.0f, 80.0f, "%.1f");
		SliderInt("弾の威力", &player_->bulletDamage, 0, 50);
		SliderFloat("リロード(秒)", &player_->reloadSeconds, 0.0f, 5.0f);
	}
	if (ImGui::CollapsingHeader("視界")) {
		ImGui::SliderAngle("扇形の片側の角度", &player_->vision.halfAngle, 5.0f, 180.0f, "%.0f deg", kClamp);
		SliderFloat("見える距離", &player_->vision.range, 1.0f, 30.0f, "%.1f");
		SliderFloat("近くの円の半径", &player_->vision.nearRadius, 0.0f, 10.0f);
		SliderFloat("壁の奥を照らす距離", &player_->vision.wallRevealDepth, 0.0f, 2.0f);
	}
	if (ImGui::CollapsingHeader("散らばり")) {
		SliderFloat("腰だめの半径", &player_->spread.hipRadius, 0.0f, 3.0f);
		SliderFloat("構えの半径", &player_->spread.aimingRadius, 0.0f, 3.0f);
		SliderFloat("1発で広がる半径", &player_->spread.bloomPerShot, 0.0f, 1.0f);
		SliderFloat("広がりの上限", &player_->spread.maxBloom, 0.0f, 5.0f);
		SliderFloat("1秒に戻る半径", &player_->spread.bloomRecoverPerSecond, 0.0f, 10.0f);
	}
	if (ImGui::CollapsingHeader("反動")) {
		SliderFloat("奥へ跳ねる距離", &player_->recoil.kickForwardDistance, 0.0f, 3.0f);
		SliderFloat("奥のばらつき", &player_->recoil.kickForwardJitter, 0.0f, 1.0f);
		SliderFloat("横の揺れ", &player_->recoil.kickSideJitter, 0.0f, 2.0f);
		SliderFloat("構え中の跳ねの割合", &player_->recoil.aimingKickScale, 0.0f, 1.0f);
		SliderFloat("1秒に戻る距離", &player_->recoil.recoverDistancePerSecond, 0.0f, 20.0f);
		SliderFloat("カメラを押す距離", &player_->recoil.cameraKickDistance, 0.0f, 1.0f);
	}
	if (ImGui::CollapsingHeader("音")) {
		SliderFloat("銃声が聞こえる距離", &player_->noise.gunshotRadius, 0.0f, 40.0f, "%.1f");
		SliderFloat("歩きの足音の距離", &player_->noise.walkRadius, 0.0f, 20.0f, "%.1f");
		SliderFloat("走りの足音の距離", &player_->noise.sprintRadius, 0.0f, 30.0f, "%.1f");
		SliderFloat("構え中の足音の距離", &player_->noise.aimingRadius, 0.0f, 20.0f, "%.1f");
		SliderFloat("足音の間隔(秒)", &player_->noise.footstepInterval, 0.1f, 1.5f);
	}
	if (ImGui::CollapsingHeader("銃の持ち方")) {
		DrawGun(&player_->gun);
	}
	RebuildHeading();
	SliderInt("最大HP", &player_->hp, 1, 1000);
	SliderInt("弾倉の弾数", &player_->magazineSize, 1, 30);
	DragVector3("当たり判定の中心", &player_->colliderCenter);
	DragSize("当たり判定の大きさ", &player_->colliderSize);
	ImGui::PopID();
}

void TuningPanel::DrawEnemyTab() {
	ImGui::PushID("enemy");
	if (ImGui::CollapsingHeader("移動", ImGuiTreeNodeFlags_DefaultOpen)) {
		SliderFloat("追う速さ", &enemy_->chaseSpeed, 0.0f, 10.0f);
		SliderFloat("近づくのをやめる距離", &enemy_->keepDistance, 0.0f, 15.0f);
		SliderFloat("また近づくまでの余裕", &enemy_->resumeMargin, 0.0f, 5.0f);
		SliderFloat("揺れの速度", &enemy_->wanderSpeed, 0.0f, 5.0f);
		SliderFloat("揺れの細かさ", &enemy_->wanderFrequency, 0.0f, 3.0f);
		SliderFloat("道順を調べ直す間隔(秒)", &enemy_->repathSeconds, 0.05f, 3.0f);
		SliderFloat("倒れて消えるまで(秒)", &enemy_->corpseSeconds, 0.0f, 10.0f, "%.1f");
	}
	if (ImGui::CollapsingHeader("巡回と気づき", ImGuiTreeNodeFlags_DefaultOpen)) {
		SliderFloat("巡回の速さ", &enemy_->patrolSpeed, 0.0f, 5.0f);
		SliderFloat("点で待つ秒数", &enemy_->patrolWaitSeconds, 0.0f, 10.0f, "%.1f");
		SliderFloat("見つける距離", &enemy_->detectDistance, 0.0f, 20.0f, "%.1f");
		ImGui::SliderAngle("見つける片側の角度", &enemy_->detectHalfAngle, 0.0f, 180.0f, "%.0f deg", kClamp);
	}
	if (ImGui::CollapsingHeader("警戒", ImGuiTreeNodeFlags_DefaultOpen)) {
		SliderFloat("AIを動かす自機からの距離", &enemy_->aiUpdateRadius, 5.0f, 80.0f, "%.0f");
		SliderFloat("巡回に戻るまで(秒)", &enemy_->alertSeconds, 0.0f, 30.0f, "%.1f");
		SliderFloat("調べに行く速さ", &enemy_->alertSpeed, 0.0f, 5.0f);
		SliderFloat("見失って警戒に下がるまで(秒)", &enemy_->loseSightSeconds, 0.0f, 30.0f, "%.1f");
		SliderFloat("見渡す回る速さ", &enemy_->lookAroundSpeed, 0.0f, 10.0f);
		SliderFloat("敵の銃声が聞こえる距離", &enemy_->gunshotNoiseRadius, 0.0f, 40.0f, "%.1f");
	}
	if (ImGui::CollapsingHeader("頭の上の目")) {
		SliderFloat("高さ", &enemy_->markerHeight, 0.5f, 5.0f);
		SliderFloat("大きさ", &enemy_->markerSize, 0.1f, 2.0f);
		ImGui::ColorEdit4("巡回の色", &enemy_->patrolMarkerColor.x);
		ImGui::ColorEdit4("警戒の色", &enemy_->alertMarkerColor.x);
		ImGui::ColorEdit4("攻撃の色", &enemy_->attackMarkerColor.x);
	}
	if (ImGui::CollapsingHeader("射撃", ImGuiTreeNodeFlags_DefaultOpen)) {
		SliderFloat("撃つ間隔(秒)", &enemy_->fireInterval, 0.05f, 5.0f);
		SliderFloat("弾の速さ", &enemy_->bulletSpeed, 1.0f, 80.0f, "%.1f");
		SliderInt("弾の威力", &enemy_->bulletDamage, 0, 50);
		ImGui::ColorEdit4("弾の色", &enemy_->bulletTint.x);
	}
	if (ImGui::CollapsingHeader("銃の持ち方")) {
		DrawGun(&enemy_->gun);
	}
	RebuildHeading();
	SliderInt("最大HP", &enemy_->hp, 1, 1000);
	DragVector3("当たり判定の中心", &enemy_->colliderCenter);
	DragSize("当たり判定の大きさ", &enemy_->colliderSize);
	ImGui::PopID();
}

void TuningPanel::DrawGameTab() {
	SliderFloat("カメラの高さ", &game_->cameraHeight, 3.0f, 40.0f, "%.1f");
	SliderFloat("腰だめの先読み", &game_->hipLookAhead, 0.0f, 8.0f);
	SliderFloat("構えの先読み", &game_->aimLookAhead, 0.0f, 8.0f);
	RebuildHeading();
	SliderFloat("キャラの大きさ", &game_->characterModelScale, 0.5f, 3.0f);

	if (ImGui::CollapsingHeader("爆弾と脱出", ImGuiTreeNodeFlags_DefaultOpen)) {
		SliderFloat("置くのにかかる秒数", &game_->objective.plantSeconds, 0.5f, 10.0f, "%.1f");
		SliderFloat("設置点に近づく距離", &game_->objective.interactRadius, 0.3f, 3.0f);
		SliderFloat("置く音が聞こえる距離", &game_->objective.plantNoiseRadius, 0.0f, 20.0f, "%.1f");
		SliderFloat("起爆までの秒数", &game_->objective.fuseSeconds, 5.0f, 180.0f, "%.0f");
		SliderFloat("脱出口に近づく距離", &game_->objective.exitRadius, 0.3f, 3.0f);
	}
	if (ImGui::CollapsingHeader("背後から倒す", ImGuiTreeNodeFlags_DefaultOpen)) {
		SliderFloat("倒せる距離", &game_->objective.takedownRange, 0.5f, 4.0f);
		ImGui::SliderAngle("背後の広さ(真後ろから片側)", &game_->objective.takedownBackHalfAngle, 0.0f, 180.0f, "%.0f deg", kClamp);
		SliderFloat("倒す間動けない秒数", &game_->objective.takedownSeconds, 0.0f, 3.0f);
	}
}

void TuningPanel::DrawDebugTab() {
	ImGui::Checkbox("自機を無敵にする", &debug_->isPlayerInvincible);
	ImGui::Checkbox("敵を止める", &debug_->areEnemiesFrozen);
	ImGui::Checkbox("視界の線を出す", &debug_->showsVisionOutline);
	ImGui::Checkbox("敵の道順を出す", &debug_->showsEnemyPaths);
	ImGui::Checkbox("敵が見つける扇を出す", &debug_->showsEnemyVision);
}

#else

void TuningPanel::Update() {}

#endif // USE_IMGUI
