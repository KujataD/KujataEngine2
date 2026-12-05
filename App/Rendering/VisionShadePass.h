#pragma once

#include "Core/IModule.h"
#include "Core/Math/Vector3.h"
#include "GraphicsKit/FullscreenEffect.h"
#include "GraphicsKit/IRenderPass.h"
#include "Interface/IGpu.h"

#include <array>
#include <cstdint>

// ServiceRegistryに登録するときの名前。
const char* const kVisionShadeServiceName = "VisionShade";

// 視界の形で、一周を分ける向きの数。
constexpr uint32_t kVisionRayCount = 720;

/// <summary>
/// 床の上で見える範囲の形。
/// </summary>
struct VisionShape {
	// 見る側の位置。
	KujataEngine::Vector3 origin;

	// 向きごとの見える距離で、Zの正の向きを0番として、Xの正の向きへ一周を等分した順に並べる。
	std::array<float, kVisionRayCount> distances;
};

/// <summary>
/// 預かった視界の形の外を、描き終わった世界の上から暗くする工程。形が届かなかったフレームは何もしない。
/// </summary>
class VisionShadePass : public KujataEngine::IModule, public KujataEngine::IRenderPass {
public:
	// Component::GetServiceが型から引く名前。
	static inline const char* const kServiceName = kVisionShadeServiceName;

	std::vector<std::string> GetProvidedServices() override;
	std::vector<std::string> GetRequiredServices() override;
	void Startup(KujataEngine::ServiceRegistry& services, KujataEngine::FrameLoop& frameLoop) override;

	/// <summary>
	/// このフレームの視界の形を預ける。
	/// </summary>
	void SetShape(const VisionShape& shape);

	void Execute(const KujataEngine::RenderContext& context) override;

	// 視界の外に重ねる黒の濃さで、0で暗くせず、1で真っ黒。
	float darkness = 0.65f;

	// 明るさの境目をぼかす幅。
	float edgeSoftness = 0.3f;

private:
	KujataEngine::IGpu* gpu_ = nullptr;
	KujataEngine::FullscreenEffect effect_;
	bool isReady_ = false;
	VisionShape shape_ = {};
	bool hasShape_ = false;
};
