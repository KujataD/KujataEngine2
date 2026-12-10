struct VertexOutput {
	float4 position : SV_POSITION;
	float4 color : COLOR;
	float2 uv : TEXCOORD0;
};

Texture2D<float4> gImage : register(t1);
SamplerState gSampler : register(s0);

float4 main(VertexOutput input) : SV_TARGET {
	// 色は濃さを掛け済みなので、画像の濃さは全部の成分に掛ける。
	const float4 image = gImage.Sample(gSampler, input.uv);
	return float4(input.color.rgb * image.rgb, input.color.a) * image.a;
}
