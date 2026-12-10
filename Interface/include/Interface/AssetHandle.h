#pragma once

#include <cstdint>

namespace KujataEngine {

/// <summary>
/// 読み込んだメッシュを指す番号で、0番は代わりの立方体を表す。
/// </summary>
struct MeshHandle {
	uint32_t id = 0;
};

/// <summary>
/// 読み込んだ画像を指す番号で、0番は代わりのピンクの画像を表す。
/// </summary>
struct TextureHandle {
	uint32_t id = 0;
};

/// <summary>
/// 読み込んだ音を指す番号で、0番は何も鳴らない音を表す。
/// </summary>
struct SoundHandle {
	uint32_t id = 0;
};

/// <summary>
/// 読み込んだ文字の画像と表を指す番号で、0番は文字が1つもない物を表す。
/// </summary>
struct FontHandle {
	uint32_t id = 0;
};

/// <summary>
/// 読み込んだ骨の親子を指す番号で、0番は骨が1本もないことを表す。
/// </summary>
struct SkeletonHandle {
	uint32_t id = 0;
};

/// <summary>
/// モデルを描くのに必要なメッシュと画像と骨の組。
/// </summary>
struct ModelHandles {
	MeshHandle mesh;
	TextureHandle texture;
	SkeletonHandle skeleton;
};

} // namespace KujataEngine
