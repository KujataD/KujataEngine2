#include "SettingsFile.h"

#include "Core/Json/JsonFile.h"

#include <array>
#include <exception>

using namespace KujataEngine;

namespace {

/// <summary>
/// 項目を1つずつ受け取って、JSONに書く。
/// </summary>
struct Writer {
	Json& json;

	template<typename T> void operator()(const char* name, T& value) { json[name] = value; }
	void operator()(const char* name, Vector3& value) { json[name] = {value.x, value.y, value.z}; }
	void operator()(const char* name, Vector4& value) { json[name] = {value.x, value.y, value.z, value.w}; }

	template<typename T> void Group(const char* name, T& value) {
		Writer child{json[name]};
		Visit(child, value);
	}
};

/// <summary>
/// 項目を1つずつ受け取って、JSONにあれば読む。型が違うと例外を投げる。
/// </summary>
struct Reader {
	const Json& json;

	template<typename T> void operator()(const char* name, T& value) {
		if (json.contains(name)) {
			json.at(name).get_to(value);
		}
	}

	void operator()(const char* name, Vector3& value) {
		if (json.contains(name)) {
			const auto array = json.at(name).get<std::array<float, 3>>();
			value = {array[0], array[1], array[2]};
		}
	}

	void operator()(const char* name, Vector4& value) {
		if (json.contains(name)) {
			const auto array = json.at(name).get<std::array<float, 4>>();
			value = {array[0], array[1], array[2], array[3]};
		}
	}

	template<typename T> void Group(const char* name, T& value) {
		if (json.contains(name)) {
			Reader child{json.at(name)};
			Visit(child, value);
		}
	}
};

// 読むと書くで項目がずれないように、項目の一覧はここに1回だけ書く。項目を足したら、ここにも足す。

template<typename Archive> void Visit(Archive& archive, GunModel& gun) {
	archive("gripPoint", gun.gripPoint);
	archive("muzzlePoint", gun.muzzlePoint);
	archive("scale", gun.scale);
}

template<typename Archive> void Visit(Archive& archive, VisionSettings& vision) {
	archive("halfAngle", vision.halfAngle);
	archive("range", vision.range);
	archive("nearRadius", vision.nearRadius);
	archive("wallRevealDepth", vision.wallRevealDepth);
}

template<typename Archive> void Visit(Archive& archive, SpreadSettings& spread) {
	archive("hipRadius", spread.hipRadius);
	archive("aimingRadius", spread.aimingRadius);
	archive("bloomPerShot", spread.bloomPerShot);
	archive("maxBloom", spread.maxBloom);
	archive("bloomRecoverPerSecond", spread.bloomRecoverPerSecond);
}

template<typename Archive> void Visit(Archive& archive, RecoilSettings& recoil) {
	archive("kickForwardDistance", recoil.kickForwardDistance);
	archive("kickForwardJitter", recoil.kickForwardJitter);
	archive("kickSideJitter", recoil.kickSideJitter);
	archive("aimingKickScale", recoil.aimingKickScale);
	archive("recoverDistancePerSecond", recoil.recoverDistancePerSecond);
	archive("cameraKickDistance", recoil.cameraKickDistance);
}

template<typename Archive> void Visit(Archive& archive, NoiseSettings& noise) {
	archive("gunshotRadius", noise.gunshotRadius);
	archive("walkRadius", noise.walkRadius);
	archive("sprintRadius", noise.sprintRadius);
	archive("aimingRadius", noise.aimingRadius);
	archive("footstepInterval", noise.footstepInterval);
}

template<typename Archive> void Visit(Archive& archive, PlayerSettings& player) {
	archive("hp", player.hp);
	archive("moveSpeed", player.moveSpeed);
	archive("aimingSpeedScale", player.aimingSpeedScale);
	archive("sprintSpeedScale", player.sprintSpeedScale);
	archive("fireInterval", player.fireInterval);
	archive("bulletSpeed", player.bulletSpeed);
	archive("bulletDamage", player.bulletDamage);
	archive("magazineSize", player.magazineSize);
	archive("reloadSeconds", player.reloadSeconds);
	archive("colliderCenter", player.colliderCenter);
	archive("colliderSize", player.colliderSize);
	archive.Group("gun", player.gun);
	archive.Group("vision", player.vision);
	archive.Group("spread", player.spread);
	archive.Group("recoil", player.recoil);
	archive.Group("noise", player.noise);
}

template<typename Archive> void Visit(Archive& archive, EnemySettings& enemy) {
	archive("hp", enemy.hp);
	archive("chaseSpeed", enemy.chaseSpeed);
	archive("keepDistance", enemy.keepDistance);
	archive("resumeMargin", enemy.resumeMargin);
	archive("wanderSpeed", enemy.wanderSpeed);
	archive("wanderFrequency", enemy.wanderFrequency);
	archive("repathSeconds", enemy.repathSeconds);
	archive("corpseSeconds", enemy.corpseSeconds);
	archive("patrolSpeed", enemy.patrolSpeed);
	archive("patrolWaitSeconds", enemy.patrolWaitSeconds);
	archive("detectDistance", enemy.detectDistance);
	archive("detectHalfAngle", enemy.detectHalfAngle);
	archive("aiUpdateRadius", enemy.aiUpdateRadius);
	archive("alertSeconds", enemy.alertSeconds);
	archive("alertSpeed", enemy.alertSpeed);
	archive("loseSightSeconds", enemy.loseSightSeconds);
	archive("lookAroundSpeed", enemy.lookAroundSpeed);
	archive("gunshotNoiseRadius", enemy.gunshotNoiseRadius);
	archive("markerHeight", enemy.markerHeight);
	archive("markerSize", enemy.markerSize);
	archive("patrolMarkerColor", enemy.patrolMarkerColor);
	archive("alertMarkerColor", enemy.alertMarkerColor);
	archive("attackMarkerColor", enemy.attackMarkerColor);
	archive("fireInterval", enemy.fireInterval);
	archive("bulletSpeed", enemy.bulletSpeed);
	archive("bulletDamage", enemy.bulletDamage);
	archive("bulletTint", enemy.bulletTint);
	archive("colliderCenter", enemy.colliderCenter);
	archive("colliderSize", enemy.colliderSize);
	archive.Group("gun", enemy.gun);
}

template<typename Archive> void Visit(Archive& archive, ObjectiveSettings& objective) {
	archive("plantSeconds", objective.plantSeconds);
	archive("interactRadius", objective.interactRadius);
	archive("plantNoiseRadius", objective.plantNoiseRadius);
	archive("fuseSeconds", objective.fuseSeconds);
	archive("exitRadius", objective.exitRadius);
	archive("takedownRange", objective.takedownRange);
	archive("takedownBackHalfAngle", objective.takedownBackHalfAngle);
	archive("takedownSeconds", objective.takedownSeconds);
}

template<typename Archive> void Visit(Archive& archive, GameSettings& game) {
	archive("cameraHeight", game.cameraHeight);
	archive("hipLookAhead", game.hipLookAhead);
	archive("aimLookAhead", game.aimLookAhead);
	archive("characterModelScale", game.characterModelScale);
	archive.Group("objective", game.objective);
}

} // namespace

bool LoadSettings(const std::filesystem::path& filePath, PlayerSettings* player, EnemySettings* enemy, GameSettings* game, std::string* errorMessage) {
	Json json;
	if (!LoadJsonFile(filePath, &json, errorMessage)) {
		return false;
	}

	// 途中で失敗しても半分だけ変わらないように、写しに読んでから入れ替える。
	PlayerSettings loadedPlayer = *player;
	EnemySettings loadedEnemy = *enemy;
	GameSettings loadedGame = *game;
	try {
		Reader reader{json};
		reader.Group("player", loadedPlayer);
		reader.Group("enemy", loadedEnemy);
		reader.Group("game", loadedGame);
	} catch (const std::exception& exception) {
		*errorMessage = exception.what();
		return false;
	}

	*player = loadedPlayer;
	*enemy = loadedEnemy;
	*game = loadedGame;
	return true;
}

bool SaveSettings(const std::filesystem::path& filePath, const PlayerSettings& player, const EnemySettings& enemy, const GameSettings& game, std::string* errorMessage) {
	PlayerSettings savedPlayer = player;
	EnemySettings savedEnemy = enemy;
	GameSettings savedGame = game;

	Json json;
	Writer writer{json};
	writer.Group("player", savedPlayer);
	writer.Group("enemy", savedEnemy);
	writer.Group("game", savedGame);
	return SaveJsonFile(filePath, json, errorMessage);
}
