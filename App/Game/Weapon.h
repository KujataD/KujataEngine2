#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "SceneGraph/Component.h"
#include "Interface/AssetHandle.h"
#include "Interface/IAudio.h"
#include "Interface/IPhysicsQuery.h"
#include "Interface/ITime.h"

#include <cstdint>
#include <memory>

class HeldModelRenderer;
class NoiseBoard;

/// <summary>
/// 決まった間隔で弾を撃ち、弾倉が空になったらリロードする部品。
/// </summary>
class Weapon : public KujataEngine::Component {
public:
	Weapon(KujataEngine::MeshHandle bulletMesh, KujataEngine::TextureHandle bulletTexture);

	void Start() override;
	void Update() override;

	/// <summary>
	/// 間隔が空いていて弾が残っていれば、銃口から指定の点の方へ水平に弾を撃ち、trueを返す。空なら代わりにリロードを始める。
	/// </summary>
	bool TryFire(const KujataEngine::Vector3& target);

	/// <summary>
	/// 弾倉が満タンでなく、リロード中でもなければリロードを始める。
	/// </summary>
	void StartReload();

	bool IsReloading() const { return reloadRemainingSeconds_ > 0.0f; }

	/// <summary>
	/// リロードの進み具合を0から1で返し、リロード中でなければ0を返す。
	/// </summary>
	float GetReloadProgress() const;

	int GetAmmo() const { return ammo_; }

	/// <summary>
	/// 撃った弾が相手に当たった数を、置いてからの合計で返す。
	/// </summary>
	int GetHitCount() const { return *hitCount_; }

	// 弾と弾の間隔で、単位は秒。
	float interval = 0.1f;

	// 弾倉に入る弾の数で、0なら弾が尽きない。
	int magazineSize = 0;

	// リロードにかかる秒数。
	float reloadSeconds = 1.5f;

	// 弾が1秒に進む距離。
	float bulletSpeed = 20.0f;

	// 弾が1発で減らすHP。
	int bulletDamage = 4;

	// 弾の大きさで、当たり判定にも掛かる。
	float bulletScale = 0.1f;

	// 撃ったときに音を伝える場所と、その音が聞こえる距離。noiseBoardがnullptrなら音を立てない。
	NoiseBoard* noiseBoard = nullptr;
	float noiseRadius = 0.0f;

	// 弾と、弾が引く光の筋の色。
	KujataEngine::Vector4 bulletTint = {1.0f, 0.35f, 0.1f, 1.0f};

	// 光の筋の太さで、弾の大きさに掛ける割合。弾からはみ出さないように1以下にする。
	float tracerWidthRatio = 0.8f;

	// 弾を出す銃で、必ず指定する。
	const HeldModelRenderer* gun = nullptr;

	// 弾のLayerと、弾が当たる相手のLayerのマスク。
	uint32_t bulletLayer = 0;
	uint32_t targetLayerMask = 0;

	// 撃ったときに鳴らす音で、0番のままなら鳴らない。
	KujataEngine::SoundHandle fireSound;

	// 撃ったときの音量で、1がそのままの大きさ。
	float fireVolume = 0.3f;

	// リロードを始めたとき、途中、詰め終わったときに鳴らす音で、0番のままなら鳴らない。
	KujataEngine::SoundHandle reloadStartSound;
	KujataEngine::SoundHandle reloadMidSound;
	KujataEngine::SoundHandle reloadEndSound;

	// 途中の音を鳴らす時点で、リロードの進み具合の0から1で表す。
	float reloadMidSoundTiming = 0.5f;

	// リロードの音の音量で、1がそのままの大きさ。
	float reloadVolume = 0.3f;

private:
	// 狙う点が銃口からこれより近いと、銃口からでは向きが乱れる。
	static constexpr float kMinMuzzleAimDistance = 0.3f;

	/// <summary>
	/// originから指定の向きへ飛ぶ弾を1発置く。
	/// </summary>
	void SpawnBullet(const KujataEngine::Vector3& origin, const KujataEngine::Vector3& direction);

	/// <summary>
	/// 弾を出す位置と向きを求める。銃口が壁や相手にめり込んでいるときは、その手前の面を位置にする。
	/// </summary>
	void AimFromMuzzle(const KujataEngine::Vector3& target, KujataEngine::Vector3* origin, KujataEngine::Vector3* direction) const;

	KujataEngine::ITime* time_ = nullptr;
	KujataEngine::IAudio* audio_ = nullptr;
	KujataEngine::IPhysicsQuery* physicsQuery_ = nullptr;
	KujataEngine::MeshHandle bulletMesh_;
	KujataEngine::TextureHandle bulletTexture_;

	// 次に撃てるまでの秒数。
	float cooldownSeconds_ = 0.0f;

	// 弾倉に残っている弾の数。
	int ammo_ = 0;

	// リロードが終わるまでの秒数で、0以下ならリロード中ではない。
	float reloadRemainingSeconds_ = 0.0f;

	// 今のリロードで、途中の音をもう鳴らしたかどうか。
	bool hasPlayedReloadMidSound_ = false;

	// 撃った弾が当たった数で、弾にも同じものを持たせる。
	std::shared_ptr<int> hitCount_ = std::make_shared<int>(0);
};
