#pragma once

#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Vector2.h"
#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"
#include "Interface/AssetHandle.h"

#include <cstdint>

namespace KujataEngine {

/// <summary>
/// 描くときのカメラの情報で、画面の縦横比は描く側が決める。
/// </summary>
struct CameraData {
	Matrix4x4 view;
	float fovYRadians;
	float nearZ;
	float farZ;
};

/// <summary>
/// 平行光源の情報で、directionは光が進む向きを表す長さ1のベクトル。
/// </summary>
struct DirectionalLightData {
	Vector3 direction;
	Vector3 color;
	float intensity;
};

/// <summary>
/// 画面に貼る2Dの画像1枚分の依頼。位置と大きさの単位は描き先のピクセルで、原点は左上、Yは下向き。
/// </summary>
struct SpriteData {
	TextureHandle texture;

	// 画面のどこを基準にするかで、0から1の割合。左上が(0,0)、右下が(1,1)。
	Vector2 anchor;

	// 画像の中の、位置と回転の中心で、0から1の割合。
	Vector2 pivot;

	// 基準からpivotまでのずれ。
	Vector2 position;

	Vector2 size;

	// pivotまわりの回転で、単位はラジアン。Yが下向きなので、正で時計回り。
	float rotation;

	Vector4 color;
	Matrix4x4 uvTransform;

	// 大きいほど手前。
	int sortingOrder;
};

/// <summary>
/// 描きたい物があるコンポーネントが、描画の担当に描く物を頼むための窓口。
/// </summary>
class IRenderQueue {
public:
	virtual ~IRenderQueue() = default;

	/// <summary>
	/// このフレームで使うカメラを指定する。
	/// </summary>
	virtual void SetCamera(const CameraData& camera) = 0;

	/// <summary>
	/// このフレームで使う平行光源を指定する。
	/// </summary>
	virtual void SetDirectionalLight(const DirectionalLightData& light) = 0;

	/// <summary>
	/// メッシュを描くように頼む。tintは画像の色に掛ける。isUnlitがtrueなら、光の計算をせずに色をそのまま出す。
	/// </summary>
	virtual void Submit(MeshHandle mesh, TextureHandle texture, const Matrix4x4& world, const Vector4& tint, bool isUnlit) = 0;

	/// <summary>
	/// 骨で動かすメッシュを描くように頼む。skinMatricesは、頂点を読み込んだときの位置から今の位置へ運ぶ行列で、骨の番号の順にboneCount個。
	/// 呼んでいる間に写し取るので、呼んだ後で配列を変えてよい。
	/// </summary>
	virtual void SubmitSkinned(MeshHandle mesh, TextureHandle texture, const Matrix4x4& world, const Vector4& tint, bool isUnlit, const Matrix4x4* skinMatrices, uint32_t boneCount) = 0;

	/// <summary>
	/// 画面に貼る2Dの画像を描くように頼む。
	/// </summary>
	virtual void SubmitSprite(const SpriteData& sprite) = 0;
};

} // namespace KujataEngine
