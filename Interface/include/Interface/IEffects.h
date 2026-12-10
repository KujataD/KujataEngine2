#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/AssetHandle.h"

namespace KujataEngine {

// ServiceRegistryに登録するときの名前。
const char* const kEffectsServiceName = "Effects";

/// <summary>
/// 演出に使う画像で、白い形を色で染める。sparkは縦に長い筋の画像。
/// </summary>
struct ExplosionImages {
	TextureHandle flash;
	TextureHandle fire;
	TextureHandle spark;
	TextureHandle scrap;
	TextureHandle smoke;
};

// Emitで使う画像で、ExplosionImagesのどれか。
enum class EffectImage : uint32_t {
	Smoke,
	Scrap,
	Fire,
	Spark,
	Flash,
};

/// <summary>
/// Emitで出す粒1つ分。
/// </summary>
struct EffectParticle {
	EffectImage image;
	Vector3 position;
	Vector3 velocity;

	// 色と、aは出たときの濃さ。coverは下の色を隠す度合いで、0なら光のように足す。
	Vector4 color;
	float cover;

	// 消えるまでの秒数と、出たときと消えるときの半径。
	float life;
	float startSize;
	float endSize;

	// 板を回す角度(ラジアン)と、速度の何秒分を尾として伸ばすか。
	float rotation;
	float trailSeconds;
};

/// <summary>
/// 演出を出すように頼む窓口で、1回頼めば、消えるまで担当が動かして描く。
/// </summary>
class IEffects {
public:
	// Component::GetServiceが型から引く名前。
	static inline const char* const kServiceName = kEffectsServiceName;

	virtual ~IEffects() = default;

	/// <summary>
	/// 爆発の画像をGPUへ送る。フレームの外で1回だけ呼び、呼ぶまでは何も描かない。
	/// </summary>
	virtual void SetExplosionImages(const ExplosionImages& images) = 0;

	/// <summary>
	/// ワールド座標のpositionに、閃光と火の粉と紙くずと煙の爆発を出す。radiusは火の広がる半径。
	/// </summary>
	virtual void PlayExplosion(const Vector3& position, float radius) = 0;

	/// <summary>
	/// 粒を1つ出す。続けて出して、炎や尾のような演出を作るのに使う。
	/// </summary>
	virtual void Emit(const EffectParticle& particle) = 0;

	/// <summary>
	/// 出ている演出を全部消し、シーンを組み直すときに使う。
	/// </summary>
	virtual void Clear() = 0;
};

} // namespace KujataEngine
