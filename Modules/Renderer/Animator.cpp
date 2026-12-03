#include "Animator.h"

#include <cmath>
#include <cstdio>

namespace KujataEngine {

Animator::Animator(SkeletonHandle skeleton, SkinnedMeshRenderer* renderer) {
	skeleton_ = skeleton;
	renderer_ = renderer;
}

void Animator::Start() {
	time_ = GetService<ITime>();
	assets_ = GetService<IAssetLibrary>();
}

void Animator::Update() {
	if (currentIndex_ == kNoAnimation) {
		return;
	}

	// モデルが増えるとデータの置き場所が動くので、覚えておかずに毎フレーム取り出す。
	const SkeletonData& skeleton = assets_->GetSkeletonData(skeleton_);
	if (currentIndex_ >= static_cast<int>(skeleton.animations.size())) {
		return;
	}
	const AnimationData& animation = skeleton.animations[currentIndex_];

	const float deltaTime = time_->GetDeltaTime();
	currentTime_ += deltaTime * speed;
	if (animation.duration > 0.0f && currentTime_ >= animation.duration) {
		if (isLooping_) {
			currentTime_ = std::fmod(currentTime_, animation.duration);
		} else {
			currentTime_ = animation.duration;
			isFinished_ = true;
		}
	}

	SampleAnimation(skeleton, animation, currentTime_, &sampledPoses_);

	// つなぎの間は、切り替えた瞬間の姿勢から今の姿勢へ、時間の割合で寄せる。
	if (fadeRemainingSeconds_ > 0.0f) {
		fadeRemainingSeconds_ -= deltaTime;
		const float ratio = fadeRemainingSeconds_ > 0.0f ? 1.0f - fadeRemainingSeconds_ / fadeSeconds_ : 1.0f;
		BlendPoses(fadeFromPoses_, sampledPoses_, ratio, &lastPoses_);
	} else {
		lastPoses_ = sampledPoses_;
	}

	ComputeSkinMatrices(skeleton, lastPoses_, &skinMatrices_);
	renderer_->SetSkinMatrices(skinMatrices_);
}

void Animator::Play(const std::string& name, bool isLooping, float fadeSeconds) {
	if (name == currentName_) {
		return;
	}

	const SkeletonData& skeleton = assets_->GetSkeletonData(skeleton_);
	int foundIndex = kNoAnimation;
	for (size_t i = 0; i < skeleton.animations.size(); i++) {
		if (skeleton.animations[i].name == name) {
			foundIndex = static_cast<int>(i);
			break;
		}
	}

	// 名前の書き間違いは普通に起きるので、止めずに今のまま続ける。
	if (foundIndex == kNoAnimation) {
		printf("アニメーションが見つかりません: %s\n", name.c_str());
		return;
	}

	// 最初の再生はつなぐ元の姿勢がないので、すぐに切り替える。
	if (currentIndex_ != kNoAnimation && fadeSeconds > 0.0f && !lastPoses_.empty()) {
		fadeFromPoses_ = lastPoses_;
		fadeSeconds_ = fadeSeconds;
		fadeRemainingSeconds_ = fadeSeconds;
	} else {
		fadeRemainingSeconds_ = 0.0f;
	}

	currentName_ = name;
	currentIndex_ = foundIndex;
	currentTime_ = 0.0f;
	isLooping_ = isLooping;
	isFinished_ = false;
}

} // namespace KujataEngine
