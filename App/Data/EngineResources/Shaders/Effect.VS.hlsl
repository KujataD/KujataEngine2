// EffectPass.cppのEffectConstantsと並びを合わせる。
cbuffer EffectConstants : register(b0) {
	float4x4 gView;
	float4x4 gProjection;
};

// Effects.hのEffectSpriteと並びを合わせる。
struct EffectSprite {
	float3 start;
	float halfWidth;
	float3 end;
	float rotation;
	float4 color;
};

StructuredBuffer<EffectSprite> gSprites : register(t0);

// 今描く画像の、最初の粒の番号。
cbuffer DrawConstants : register(b1) {
	uint gFirstSprite;
};

struct VertexOutput {
	float4 position : SV_POSITION;
	float4 color : COLOR;

	float2 uv : TEXCOORD0;
};

// 板の6頂点の、xは始点の側(-1)か終点の側(1)か、yは横のどちら側か。
static const float2 kCorners[6] = {
	float2(-1.0f, -1.0f),
	float2(-1.0f, 1.0f),
	float2(1.0f, -1.0f),
	float2(1.0f, -1.0f),
	float2(-1.0f, 1.0f),
	float2(1.0f, 1.0f),
};

static const float kMinLength = 0.0001f;

VertexOutput main(uint vertexId : SV_VertexID) {
	const EffectSprite sprite = gSprites[gFirstSprite + vertexId / 6];
	const float2 corner = kCorners[vertexId % 6];
	const float halfWidth = max(sprite.halfWidth, kMinLength);

	// カメラから見た面の上で、始点から終点への向きに板を伸ばす。
	const float3 startView = mul(float4(sprite.start, 1.0f), gView).xyz;
	const float3 endView = mul(float4(sprite.end, 1.0f), gView).xyz;
	const float2 delta = endView.xy - startView.xy;
	const float length2d = length(delta);
	const float2 turned = float2(-sin(sprite.rotation), cos(sprite.rotation));
	const float2 along = length2d > kMinLength ? delta / length2d : turned;
	const float2 across = float2(-along.y, along.x);

	float3 position = corner.x < 0.0f ? startView : endView;
	position.xy += along * (corner.x * halfWidth) + across * (corner.y * halfWidth);

	// 床に半分埋もれないように、半幅の分だけカメラへ寄せる。
	position.z -= halfWidth;

	VertexOutput output;
	output.position = mul(float4(position, 1.0f), gProjection);
	output.color = sprite.color;
	// 画像の上を、始点から終点への向きに合わせる。
	output.uv = float2(0.5f - corner.y * 0.5f, 0.5f - corner.x * 0.5f);
	return output;
}
