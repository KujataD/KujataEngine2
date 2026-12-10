// 頂点の入力を使わず、番号0から2の3頂点で、画面全体を覆う大きな三角形を作る。
float4 main(uint vertexId : SV_VertexID) : SV_POSITION {
	const float2 corner = float2((vertexId << 1) & 2, vertexId & 2);
	return float4(corner.x * 2.0f - 1.0f, 1.0f - corner.y * 2.0f, 0.0f, 1.0f);
}
