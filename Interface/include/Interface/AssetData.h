#pragma once

#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector2.h"
#include "Core/Math/Vector3.h"

#include <cstdint>
#include <string>
#include <vector>

namespace KujataEngine {

/// <summary>
/// 頂点1個分のデータで、PipelineStateの入力とObject3D.VS.hlslのVertexInputと並びを合わせる。
/// </summary>
struct MeshVertex {
	Vector3 position;
	Vector2 uv;
	Vector3 normal;
};

// 頂点1個が従える骨の数の上限。
const int kMaxBonesPerVertex = 4;

/// <summary>
/// 頂点1個が従う骨の番号と、それぞれにどれだけ従うかの重み。重みは合わせて1で、使わない分は0。
/// </summary>
struct VertexSkin {
	uint32_t boneIndices[kMaxBonesPerVertex] = {};
	float weights[kMaxBonesPerVertex] = {};
};

/// <summary>
/// 形を表すデータで、GPUには依存しない。
/// </summary>
struct MeshData {
	std::vector<MeshVertex> vertices;
	std::vector<uint32_t> indices;

	// 骨で動かすメッシュだけが持ち、verticesと同じ並びで同じ数。骨がなければ空。
	std::vector<VertexSkin> skins;
};

/// <summary>
/// 骨1本分のデータ。
/// </summary>
struct Bone {
	std::string name;

	// 親の骨の番号で、親がなければ-1。親は必ず自分より前の番号にある。
	int32_t parentIndex = -1;

	// 読み込んだときの姿勢での、親から見た位置と向きと大きさ。
	Matrix4x4 localTransform = MakeIdentity();

	// localTransformを位置と回転と拡大に分けた値で、アニメーションが動かさない骨の姿勢に使う。
	Vector3 bindPosition = {0.0f, 0.0f, 0.0f};
	Quaternion bindRotation = Quaternion::Identity();
	Vector3 bindScale = {1.0f, 1.0f, 1.0f};

	// 読み込んだときの姿勢で、モデルの空間の点を、この骨から見た点に直す行列。
	Matrix4x4 inverseBindMatrix = MakeIdentity();
};

/// <summary>
/// アニメーションのキー1個分で、timeは始まりからの秒数。
/// </summary>
struct Vector3Key {
	float time = 0.0f;
	Vector3 value = {0.0f, 0.0f, 0.0f};
};

/// <summary>
/// 回転のキー1個分で、timeは始まりからの秒数。
/// </summary>
struct QuaternionKey {
	float time = 0.0f;
	Quaternion value = Quaternion::Identity();
};

/// <summary>
/// 骨1本を動かすキーの並びで、どれも時刻の順。親から見た値で、キーのない種類は読み込んだときの姿勢のままにする。
/// </summary>
struct BoneTrack {
	uint32_t boneIndex = 0;
	std::vector<Vector3Key> positions;
	std::vector<QuaternionKey> rotations;
	std::vector<Vector3Key> scales;
};

/// <summary>
/// アニメーション1本分のデータで、トラックのない骨は動かさない。
/// </summary>
struct AnimationData {
	std::string name;

	// 始まりから終わりまでの秒数。
	float duration = 0.0f;

	std::vector<BoneTrack> tracks;
};

/// <summary>
/// モデルの骨の親子と、その骨を動かすアニメーション。骨は番号の順に親から子へ並ぶ。
/// </summary>
struct SkeletonData {
	std::vector<Bone> bones;
	std::vector<AnimationData> animations;
};

/// <summary>
/// 画像の画素の形式で、特定のグラフィックスAPIには依存しない。
/// </summary>
enum class ImageFormat {
	Rgba8Srgb,
};

/// <summary>
/// ミップマップの1段分の画素。
/// </summary>
struct ImageMip {
	uint32_t width = 0;
	uint32_t height = 0;
	uint32_t rowPitch = 0;
	std::vector<uint8_t> pixels;
};

/// <summary>
/// ミップマップを全段含む画像のデータ。
/// </summary>
struct ImageData {
	ImageFormat format = ImageFormat::Rgba8Srgb;
	std::vector<ImageMip> mips;
};

/// <summary>
/// 圧縮を解いた1つの音で、形式と波形を持つ。
/// </summary>
struct SoundData {
	// WindowsのWAVEFORMATEXと、その後ろに続く拡張部分のバイト列。
	std::vector<uint8_t> formatBytes;

	// 波形のバイト列。
	std::vector<uint8_t> pcmBytes;
};

} // namespace KujataEngine
