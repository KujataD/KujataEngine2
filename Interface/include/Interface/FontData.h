#pragma once

#include "Core/Math/Vector2.h"
#include "Interface/AssetHandle.h"

#include <cstdint>
#include <unordered_map>

namespace KujataEngine {

/// <summary>
/// 文字1つ分の、文字の画像の中の場所と送り幅。単位は画像のピクセルで、描くときはこの四角の左上をペンの位置に合わせる。
/// </summary>
struct Glyph {
	// 画像の中の左上。
	Vector2 position = {0.0f, 0.0f};

	Vector2 size = {0.0f, 0.0f};

	// 次の文字までペンを右へ進める量。
	float advance = 0.0f;
};

/// <summary>
/// 文字を並べて焼いた1枚の画像と、文字コードから画像の中の場所を引く表。
/// </summary>
struct FontData {
	TextureHandle texture;

	// 焼いたときの文字の大きさで、単位はピクセル。描く大きさとの比で拡大する。
	float fontSize = 0.0f;

	// 1行の高さで、単位は焼いたときのピクセル。
	float lineHeight = 0.0f;

	// 画像全体の大きさで、単位はピクセル。UVの割合を出すのに使う。
	Vector2 atlasSize = {1.0f, 1.0f};

	// キーはUnicodeの文字コード。
	std::unordered_map<uint32_t, Glyph> glyphs;

	/// <summary>
	/// 文字コードの文字を返し、表になければnullptrを返す。
	/// </summary>
	const Glyph* FindGlyph(uint32_t code) const {
		auto found = glyphs.find(code);
		if (found == glyphs.end()) {
			return nullptr;
		}
		return &found->second;
	}
};

} // namespace KujataEngine
