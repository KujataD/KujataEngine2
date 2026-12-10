#pragma once

#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"

namespace KujataEngine {

// ServiceRegistryに登録するときの名前。
const char* const kLineRendererServiceName = "LineRenderer";

/// <summary>
/// 太い線の太さを何で測るか。
/// </summary>
enum class LineWidthUnit {
	// ワールドの長さで、遠くの線ほど細く見える。
	World,

	// 画面のピクセルで、距離に関係なく同じ太さに見える。
	Pixel,
};

/// <summary>
/// 太い線を、下の色とどう混ぜるか。
/// </summary>
enum class LineBlend {
	// 色のアルファの分だけ、下の色を隠す。
	Alpha,

	// 必ず明るくなるように重ね、白を超えない。アルファは明るさに掛かるので、光る物に使う。
	Screen,
};

/// <summary>
/// 線を描くように頼む窓口で、頼んだフレームにだけ描かれるので、描き続けるには毎フレーム頼む。
/// </summary>
class ILineRenderer {
public:
	// Component::GetServiceが型から引く名前。
	static inline const char* const kServiceName = kLineRendererServiceName;

	virtual ~ILineRenderer() = default;

	/// <summary>
	/// ワールド座標の2点を結ぶ1ピクセルの線を頼む。色はRGBAで、depthTestがtrueなら物の後ろで隠れる。
	/// </summary>
	virtual void SubmitLine(const Vector3& start, const Vector3& end, const Vector4& color, bool depthTest = true) = 0;

	/// <summary>
	/// ワールド座標の2点を結び、カメラに向いた帯で描く太い線を頼む。太さは帯の幅で、単位で測り方を選ぶ。
	/// </summary>
	virtual void SubmitThickLine(const Vector3& start, const Vector3& end, const Vector4& color, float thickness, LineWidthUnit unit, bool depthTest = true, LineBlend blend = LineBlend::Alpha) = 0;
};

} // namespace KujataEngine
