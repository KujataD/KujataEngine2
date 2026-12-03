// SkinnedPass.cppのSkinnedTransformDataと並びを合わせる。
cbuffer TransformData : register(b0) {
	float4x4 gWorldViewProjection;
	float4x4 gWorldInverseTranspose;
	float4 gTint;
	float gUnlit;

	// このメッシュの骨の行列が、gBonesの何番目から並んでいるか。
	uint gFirstBone;
	float2 gPadding;
};

// 頂点を読み込んだときの位置から今の位置へ運ぶ行列で、このフレームに描く全部の骨の分が並ぶ。
StructuredBuffer<float4x4> gBones : register(t0);

// 1本目はAssetData.hのMeshVertex、2本目はVertexSkinと並びを合わせる。
struct VertexInput {
	float3 position : POSITION;
	float2 texcoord : TEXCOORD;
	float3 normal : NORMAL;
	uint4 boneIndices : BLENDINDICES;
	float4 boneWeights : BLENDWEIGHT;
};

// Object3D.PS.hlslのVertexOutputと並びを合わせる。
struct VertexOutput {
	float4 position : SV_POSITION;
	float2 texcoord : TEXCOORD;
	float3 normal : NORMAL;
	float4 tint : COLOR;
	nointerpolation float unlit : UNLIT;
};

VertexOutput main(VertexInput input) {
	// 従う骨の行列を、重みで混ぜて1つにする。
	float4x4 skin = gBones[gFirstBone + input.boneIndices.x] * input.boneWeights.x;
	skin += gBones[gFirstBone + input.boneIndices.y] * input.boneWeights.y;
	skin += gBones[gFirstBone + input.boneIndices.z] * input.boneWeights.z;
	skin += gBones[gFirstBone + input.boneIndices.w] * input.boneWeights.w;

	const float4 skinnedPosition = mul(float4(input.position, 1.0f), skin);
	const float3 skinnedNormal = mul(input.normal, (float3x3)skin);

	VertexOutput output;
	output.position = mul(skinnedPosition, gWorldViewProjection);
	output.texcoord = input.texcoord;
	// 拡大が軸ごとに違っても面に垂直なままになるように、逆転置行列で法線を回す。
	output.normal = mul(skinnedNormal, (float3x3)gWorldInverseTranspose);

	// ピクセルシェーダーはb0を見ないので、出力で渡す。
	output.tint = gTint;
	output.unlit = gUnlit;
	return output;
}
