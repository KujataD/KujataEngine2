#include "SkeletonPose.h"

#include "Core/Math/Interpolation.h"

namespace KujataEngine {

/// <summary>
/// 時刻の順に並んだキーから、timeをはさむ2つのキーの番号と、その間の割合を求める。キーは1つ以上あること。
/// </summary>
template <typename Key> static void FindKeys(const std::vector<Key>& keys, float time, size_t* first, size_t* second, float* ratio) {
	// 範囲の外は、端のキーの値のままにする。
	if (time <= keys.front().time) {
		*first = 0;
		*second = 0;
		*ratio = 0.0f;
		return;
	}
	if (time >= keys.back().time) {
		*first = keys.size() - 1;
		*second = keys.size() - 1;
		*ratio = 0.0f;
		return;
	}

	size_t next = 1;
	while (keys[next].time < time) {
		next++;
	}
	*first = next - 1;
	*second = next;

	const float span = keys[next].time - keys[next - 1].time;
	*ratio = span > 0.0f ? (time - keys[next - 1].time) / span : 0.0f;
}

static Vector3 SampleVector3(const std::vector<Vector3Key>& keys, float time) {
	size_t first = 0;
	size_t second = 0;
	float ratio = 0.0f;
	FindKeys(keys, time, &first, &second, &ratio);
	return Lerp(keys[first].value, keys[second].value, ratio);
}

static Quaternion SampleQuaternion(const std::vector<QuaternionKey>& keys, float time) {
	size_t first = 0;
	size_t second = 0;
	float ratio = 0.0f;
	FindKeys(keys, time, &first, &second, &ratio);
	return Quaternion::Slerp(keys[first].value, keys[second].value, ratio);
}

void SampleAnimation(const SkeletonData& skeleton, const AnimationData& animation, float time, std::vector<BonePose>* poses) {
	poses->resize(skeleton.bones.size());
	for (size_t i = 0; i < skeleton.bones.size(); i++) {
		(*poses)[i].position = skeleton.bones[i].bindPosition;
		(*poses)[i].rotation = skeleton.bones[i].bindRotation;
		(*poses)[i].scale = skeleton.bones[i].bindScale;
	}

	for (const BoneTrack& track : animation.tracks) {
		if (track.boneIndex >= poses->size()) {
			continue;
		}

		BonePose& pose = (*poses)[track.boneIndex];
		if (!track.positions.empty()) {
			pose.position = SampleVector3(track.positions, time);
		}
		if (!track.rotations.empty()) {
			pose.rotation = SampleQuaternion(track.rotations, time);
		}
		if (!track.scales.empty()) {
			pose.scale = SampleVector3(track.scales, time);
		}
	}
}

void BlendPoses(const std::vector<BonePose>& from, const std::vector<BonePose>& to, float ratio, std::vector<BonePose>* result) {
	if (from.size() != to.size()) {
		*result = to;
		return;
	}

	result->resize(to.size());
	for (size_t i = 0; i < to.size(); i++) {
		(*result)[i].position = Lerp(from[i].position, to[i].position, ratio);
		(*result)[i].rotation = Quaternion::Slerp(from[i].rotation, to[i].rotation, ratio);
		(*result)[i].scale = Lerp(from[i].scale, to[i].scale, ratio);
	}
}

void ComputeSkinMatrices(const SkeletonData& skeleton, const std::vector<BonePose>& poses, std::vector<Matrix4x4>* skinMatrices) {
	const size_t boneCount = skeleton.bones.size();
	skinMatrices->resize(boneCount);
	if (poses.size() != boneCount) {
		for (Matrix4x4& matrix : *skinMatrices) {
			matrix = MakeIdentity();
		}
		return;
	}

	// 親は必ず前の番号にあるので、順に回せば親のモデルの空間での行列は求め終わっている。
	std::vector<Matrix4x4> globalTransforms(boneCount);
	for (size_t i = 0; i < boneCount; i++) {
		// 行ベクトルに掛けるので、拡大、回転、移動、親の順に掛ける。
		Matrix4x4 local = MakeScaleMatrix(poses[i].scale) * poses[i].rotation.ToMatrix() * MakeTranslateMatrix(poses[i].position);
		const int32_t parentIndex = skeleton.bones[i].parentIndex;
		globalTransforms[i] = parentIndex >= 0 ? local * globalTransforms[parentIndex] : local;

		// 読み込んだときの位置の頂点を、骨から見た点に直してから、今の骨の行列で運ぶ。
		(*skinMatrices)[i] = skeleton.bones[i].inverseBindMatrix * globalTransforms[i];
	}
}

} // namespace KujataEngine
