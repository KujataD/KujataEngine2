#pragma once

#include "Interface/AssetHandle.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/ITime.h"
#include "SceneGraph/Component.h"
#include "SkeletonPose.h"
#include "SkinnedMeshRenderer.h"

#include <string>
#include <vector>

namespace KujataEngine {

/// <summary>
/// モデルが持つアニメーションを名前で選んで再生し、毎フレームの骨の行列をSkinnedMeshRendererへ渡すコンポーネント。
/// 切り替えるときは、前の姿勢から次のアニメーションへ滑らかにつなぐ。
/// </summary>
class Animator : public Component {
public:
	/// <summary>
	/// skeletonは再生するモデルの骨とアニメーションで、rendererは行列を渡す先。
	/// </summary>
	Animator(SkeletonHandle skeleton, SkinnedMeshRenderer* renderer);

	void Start() override;
	void Update() override;

	/// <summary>
	/// 名前のアニメーションへ切り替え、Startの後から使える。同じ名前を再生中なら何もしない。名前が見つからなければ、ログを出して今のまま続ける。
	/// fadeSecondsは、前の姿勢から滑らかにつなぐ秒数で、0ならすぐに切り替わる。
	/// </summary>
	void Play(const std::string& name, bool isLooping = true, float fadeSeconds = 0.15f);

	/// <summary>
	/// 繰り返さないアニメーションが最後まで進んでいればtrueを返す。
	/// </summary>
	bool IsFinished() const { return isFinished_; }

	const std::string& GetCurrentName() const { return currentName_; }

	// 再生の速さで、1が等速。
	float speed = 1.0f;

private:
	// まだ何も選んでいないことを表す、アニメーションの番号。
	static constexpr int kNoAnimation = -1;

	ITime* time_ = nullptr;
	IAssetLibrary* assets_ = nullptr;
	SkeletonHandle skeleton_;
	SkinnedMeshRenderer* renderer_;

	std::string currentName_;
	int currentIndex_ = kNoAnimation;
	float currentTime_ = 0.0f;
	bool isLooping_ = true;
	bool isFinished_ = false;

	// 最後に出した姿勢で、切り替えのときにここから次のアニメーションへつなぐ。
	std::vector<BonePose> lastPoses_;

	// 切り替えた瞬間の姿勢と、つなぎ終わるまでの残りの秒数と、つなぎ全体の秒数。
	std::vector<BonePose> fadeFromPoses_;
	float fadeRemainingSeconds_ = 0.0f;
	float fadeSeconds_ = 0.0f;

	// 作業用で、毎フレームの確保を避けるために持っておく。
	std::vector<BonePose> sampledPoses_;
	std::vector<Matrix4x4> skinMatrices_;
};

} // namespace KujataEngine
