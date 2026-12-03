#pragma once

#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector3.h"
#include "Interface/AssetData.h"

#include <vector>

namespace KujataEngine {

/// <summary>
/// 骨1本の、親から見た位置と回転と拡大。
/// </summary>
struct BonePose {
	Vector3 position = {0.0f, 0.0f, 0.0f};
	Quaternion rotation = Quaternion::Identity();
	Vector3 scale = {1.0f, 1.0f, 1.0f};
};

/// <summary>
/// アニメーションの指定の時刻での姿勢を、骨の番号の順に求める。アニメーションが動かさない骨は、読み込んだときの姿勢にする。
/// timeは始まりからの秒数で、範囲の外なら端のキーの値になる。
/// </summary>
void SampleAnimation(const SkeletonData& skeleton, const AnimationData& animation, float time, std::vector<BonePose>* poses);

/// <summary>
/// 2つの姿勢を骨ごとに混ぜる。ratioが0ならfrom、1ならtoになる。骨の数が違うときはtoをそのまま返す。
/// </summary>
void BlendPoses(const std::vector<BonePose>& from, const std::vector<BonePose>& to, float ratio, std::vector<BonePose>* result);

/// <summary>
/// 姿勢から、頂点を読み込んだときの位置から今の位置へ運ぶ行列を、骨の番号の順に求める。
/// </summary>
void ComputeSkinMatrices(const SkeletonData& skeleton, const std::vector<BonePose>& poses, std::vector<Matrix4x4>* skinMatrices);

} // namespace KujataEngine
