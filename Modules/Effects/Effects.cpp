#include "Effects.h"

#include "Core/Assert.h"
#include "EffectPass.h"
#include "GraphicsKit/IRenderPasses.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IGpu.h"
#include "Interface/ITime.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace KujataEngine {

// 粒が落ちて止まる床の高さ。
static const float kFloorHeight = 0.03f;

Effects::Effects() : pass_(std::make_unique<EffectPass>()) {}

// unique_ptrがEffectPassを消すには中身が見えている必要があるので、ここで定義する。
Effects::~Effects() = default;

std::vector<std::string> Effects::GetProvidedServices() {
	return { kEffectsServiceName };
}

std::vector<std::string> Effects::GetRequiredServices() {
	return { kRenderPassesServiceName, kGpuServiceName, kAssetLibraryServiceName, kTimeServiceName };
}

void Effects::Startup(ServiceRegistry& services, FrameLoop& frameLoop) {
	IRenderPasses* renderPasses = static_cast<IRenderPasses*>(services.Get(kRenderPassesServiceName));
	KUJATA_ASSERT(renderPasses != nullptr);

	IGpu* gpu = static_cast<IGpu*>(services.Get(kGpuServiceName));
	KUJATA_ASSERT(gpu != nullptr);

	IAssetLibrary* assets = static_cast<IAssetLibrary*>(services.Get(kAssetLibraryServiceName));
	KUJATA_ASSERT(assets != nullptr);

	time_ = static_cast<ITime*>(services.Get(kTimeServiceName));
	KUJATA_ASSERT(time_ != nullptr);

	assets_ = assets;
	gpu_ = gpu;

	// 画面全体を暗くする効果の後に描いて、暗い所の爆発も光って見えるようにする。
	pass_->Initialize(gpu, renderPasses, assets->GetEngineResourcesDirectory(), &sprites_, &counts_);
	renderPasses->AddPass(pass_.get(), RenderStage::Debug, 1);

	// 受け取る側がIEffects*に戻せるように、void*にする前にIEffects*へ変換する。
	services.Register(kEffectsServiceName, static_cast<IEffects*>(this));

	// ゲームの更新で頼まれた爆発が、同じフレームから見えるように、更新の後で進める。
	frameLoop.Register(kLateUpdate, [this]() { Advance(time_->GetDeltaTime()); });
}

void Effects::SetExplosionImages(const ExplosionImages& images) {
	// EffectKindの順に渡す。
	pass_->LoadImages(gpu_, {&assets_->GetImageData(images.smoke), &assets_->GetImageData(images.scrap), &assets_->GetImageData(images.fire),
	                            &assets_->GetImageData(images.spark), &assets_->GetImageData(images.flash)});
}

void Effects::PlayExplosion(const Vector3& position, float radius) {
	const float turn = std::numbers::pi_v<float> * 2.0f;

	for (int i = 0; i < 4; i++) {
		const Vector3 direction = RandomDirection();
		particles_.push_back({EffectKind::Smoke, Random(0.0f, turn), position + direction * (radius * 0.2f), {direction.x * radius, Random(0.4f, 1.2f), direction.z * radius},
		    0.0f, Random(0.8f, 1.4f), radius * 0.45f, radius * Random(0.9f, 1.2f), {0.3f, 0.28f, 0.3f, 0.7f}, 1.0f, 0.0f, -0.4f, 3.0f});
	}
	for (int i = 0; i < 5; i++) {
		const Vector3 velocity = RandomDirection() * (radius * Random(2.0f, 4.0f));
		particles_.push_back({EffectKind::Scrap, Random(0.0f, turn), position, velocity, 0.0f, Random(0.7f, 1.3f), radius * 0.3f, radius * 0.5f,
		    {0.9f, 0.1f, 0.08f, 1.0f}, 1.0f, 0.0f, 6.0f, 2.5f});
	}
	for (int i = 0; i < 6; i++) {
		const Vector3 direction = RandomDirection();
		particles_.push_back({EffectKind::Fire, Random(0.0f, turn), position, direction * (radius * Random(2.0f, 3.5f)), 0.0f, Random(0.18f, 0.34f),
		    radius * Random(0.6f, 0.85f), radius * 0.4f, {1.0f, Random(0.4f, 0.7f), 0.1f, 1.0f}, 0.3f, 0.0f, -1.0f, 9.0f});
	}
	for (int i = 0; i < 18; i++) {
		const Vector3 velocity = RandomDirection() * (radius * Random(5.0f, 10.0f));
		particles_.push_back({EffectKind::Spark, 0.0f, position, velocity, 0.0f, Random(0.18f, 0.45f), radius * 0.4f, radius * 0.2f,
		    {1.0f, Random(0.7f, 0.95f), 0.35f, 1.0f}, 0.0f, 0.06f, 8.0f, 4.0f});
	}
	particles_.push_back({EffectKind::Flash, Random(-0.4f, 0.4f), position, {}, 0.0f, 0.1f, radius * 1.8f, radius * 1.2f, {1.0f, 0.92f, 0.6f, 1.0f}, 0.0f, 0.0f, 0.0f, 0.0f});
}

void Effects::Emit(const EffectParticle& particle) {
	// EffectImageはEffectKindと同じ順に並んでいる。
	particles_.push_back({static_cast<EffectKind>(particle.image), particle.rotation, particle.position, particle.velocity, 0.0f, particle.life, particle.startSize,
	    particle.endSize, particle.color, particle.cover, particle.trailSeconds, 0.0f, 0.0f});
}

void Effects::Clear() {
	particles_.clear();
	sprites_.clear();
	counts_ = {};
}

void Effects::Advance(float deltaTime) {
	for (Particle& particle : particles_) {
		particle.age += deltaTime;
		particle.velocity.y -= particle.gravity * deltaTime;
		particle.velocity = particle.velocity * (std::max)(1.0f - particle.drag * deltaTime, 0.0f);
		particle.position = particle.position + particle.velocity * deltaTime;

		// 床に着いた紙くずは、そこで止める。
		if (particle.position.y < kFloorHeight) {
			particle.position.y = kFloorHeight;
			particle.velocity = {};
		}
	}
	std::erase_if(particles_, [](const Particle& particle) { return particle.age >= particle.life; });

	// 描く側が画像ごとにまとめて描けるように、種類の順に並べる。
	sprites_.clear();
	counts_ = {};
	for (uint32_t kind = 0; kind < kEffectKindCount; kind++) {
		for (const Particle& particle : particles_) {
			if (static_cast<uint32_t>(particle.kind) != kind || sprites_.size() >= kMaxEffectSpriteCount) {
				continue;
			}
			const float ratio = particle.age / particle.life;
			const float size = particle.startSize + (particle.endSize - particle.startSize) * ratio;
			const float opacity = particle.color.w * (1.0f - ratio * ratio);

			EffectSprite sprite = {};
			sprite.start = particle.position - particle.velocity * particle.trailSeconds;
			sprite.end = particle.position;
			sprite.halfWidth = size;
			sprite.rotation = particle.rotation;
			sprite.color = {particle.color.x * opacity, particle.color.y * opacity, particle.color.z * opacity, particle.cover * opacity};
			sprites_.push_back(sprite);
			counts_[kind]++;
		}
	}
}

float Effects::Random(float min, float max) {
	return std::uniform_real_distribution<float>(min, max)(random_);
}

Vector3 Effects::RandomDirection() {
	const float angle = Random(0.0f, std::numbers::pi_v<float> * 2.0f);
	const float up = Random(0.1f, 1.0f);
	const float side = std::sqrt(1.0f - up * up);
	return {std::sin(angle) * side, up, std::cos(angle) * side};
}

} // namespace KujataEngine
