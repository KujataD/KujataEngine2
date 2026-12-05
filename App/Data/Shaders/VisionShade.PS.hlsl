// VisionShadePass.hのkVisionRayCountと合わせる。
static const uint kVisionRayCount = 720;
static const float kTwoPi = 6.28318530718f;

// VisionShadePass.cppのVisionShadeConstantsと並びを合わせる。
cbuffer VisionShadeConstants : register(b0) {
	float4x4 gClipToWorld;
	float3 gOrigin;
	float gDarkness;
	float2 gTargetSize;
	float gEdgeSoftness;
	float gPadding;
	float4 gDistances[kVisionRayCount / 4];
};

Texture2D<float> gDepth : register(t0);

// 向きの番号の、見える距離を返す。
float GetDistance(uint index) {
	return gDistances[index / 4][index % 4];
}

float4 main(float4 screenPosition : SV_POSITION) : SV_TARGET {
	// このピクセルに描かれている物の、世界の位置を、深度から戻す。
	const float depth = gDepth.Load(int3(screenPosition.xy, 0));
	const float2 clip = float2(screenPosition.x / gTargetSize.x * 2.0f - 1.0f, 1.0f - screenPosition.y / gTargetSize.y * 2.0f);
	const float4 world = mul(float4(clip, depth, 1.0f), gClipToWorld);
	const float2 offset = world.xz / world.w - gOrigin.xz;

	// Zの正の向きを0とした一周の割合で、隣り合う2つの向きの距離を混ぜる。
	const float turn = frac(atan2(offset.x, offset.y) / kTwoPi + 1.0f) * kVisionRayCount;
	const uint index = (uint)turn % kVisionRayCount;
	const float limit = lerp(GetDistance(index), GetDistance((index + 1) % kVisionRayCount), frac(turn));

	// 見える距離より遠いほど、黒を濃く重ねる。
	const float outside = smoothstep(limit - gEdgeSoftness * 0.5f, limit + gEdgeSoftness * 0.5f, length(offset));
	return float4(0.0f, 0.0f, 0.0f, outside * gDarkness);
}
