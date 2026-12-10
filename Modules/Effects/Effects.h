#pragma once

#include "Core/IModule.h"
#include "Core/Math/Vector4.h"
#include "Interface/IEffects.h"

#include <array>
#include <cstdint>
#include <memory>
#include <random>
#include <vector>

namespace KujataEngine {

// 中身はEffects.cppだけが知っていればよいので、クラスの名前だけを伝える。
class EffectPass;
class IAssetLibrary;
class IGpu;
class ITime;

// 同時に出せる粒の数で、超えた分は出さない。
const uint32_t kMaxEffectSpriteCount = 8192;

/// <summary>
/// 描く粒1つ分で、始点と終点を結ぶ向きに画像の上を合わせた板になる。Effect.VS.hlslのEffectSpriteと並びを合わせる。
/// </summary>
struct EffectSprite {
	Vector3 start;
	float halfWidth;
	Vector3 end;

	// 始点と終点が同じときに板を回す角度で、単位はラジアン。
	float rotation;

	// 色に濃さを掛けた値で、aが0なら下の色に足し、1なら下の色を隠す。
	Vector4 color;
};

// 粒の種類で、後ろにある物ほど手前に描く。
enum class EffectKind : uint32_t {
	Smoke,
	Scrap,
	Fire,
	Spark,
	Flash,
};
const uint32_t kEffectKindCount = 5;

/// <summary>
/// 演出を出す窓口を出し、粒を動かして、描く工程に渡すモジュール。
/// </summary>
class Effects : public IModule, public IEffects {
public:
	Effects();
	~Effects() override;

	std::vector<std::string> GetProvidedServices() override;
	std::vector<std::string> GetRequiredServices() override;
	void Startup(ServiceRegistry& services, FrameLoop& frameLoop) override;

	void SetExplosionImages(const ExplosionImages& images) override;
	void PlayExplosion(const Vector3& position, float radius) override;
	void Emit(const EffectParticle& particle) override;
	void Clear() override;

private:
	// 動いている粒1つ分。
	struct Particle {
		EffectKind kind;
		float rotation;
		Vector3 position;
		Vector3 velocity;
		float age;
		float life;

		// 出たときと消えるときの半径。
		float startSize;
		float endSize;

		// 色と、aは出たときの濃さ。
		Vector4 color;

		// 下の色を隠す度合いで、0なら光のように足す。
		float cover;

		// 速度の何秒分を尾として伸ばすか。
		float trailSeconds;

		// 下向きの加速度で、負なら昇る。と、1秒で速度が落ちる割合の強さ。
		float gravity;
		float drag;
	};

	/// <summary>
	/// 粒を進めて、寿命の過ぎた粒を消し、描く形を作り直す。
	/// </summary>
	void Advance(float deltaTime);

	/// <summary>
	/// minからmaxまでの乱数を返す。
	/// </summary>
	float Random(float min, float max);

	/// <summary>
	/// 上半分を向いた、長さ1の乱数の向きを返す。
	/// </summary>
	Vector3 RandomDirection();

	std::vector<Particle> particles_;
	std::vector<EffectSprite> sprites_;
	// 種類ごとの粒の数で、sprites_はこの順に並ぶ。
	std::array<uint32_t, kEffectKindCount> counts_ = {};
	std::unique_ptr<EffectPass> pass_;
	IAssetLibrary* assets_ = nullptr;
	IGpu* gpu_ = nullptr;
	ITime* time_ = nullptr;
	std::mt19937 random_{20261209};
};

} // namespace KujataEngine
