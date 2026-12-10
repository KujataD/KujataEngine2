#include "TextRenderer.h"

#include "Interface/IRenderQueue.h"
#include "SpriteLayout.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace KujataEngine {

// 改行の文字コード。
static const uint32_t kNewLine = 0x0A;

/// <summary>
/// UTF-8の文字列を文字コードの並びにする。壊れたバイトは飛ばす。
/// </summary>
static std::vector<uint32_t> DecodeUtf8(const std::string& text) {
	std::vector<uint32_t> codes;
	size_t index = 0;
	while (index < text.size()) {
		const uint8_t lead = static_cast<uint8_t>(text[index]);
		int length = 0;
		uint32_t code = 0;
		if (lead < 0x80) {
			length = 1;
			code = lead;
		} else if ((lead & 0xE0) == 0xC0) {
			length = 2;
			code = lead & 0x1F;
		} else if ((lead & 0xF0) == 0xE0) {
			length = 3;
			code = lead & 0x0F;
		} else if ((lead & 0xF8) == 0xF0) {
			length = 4;
			code = lead & 0x07;
		} else {
			++index;
			continue;
		}

		if (index + length > text.size()) {
			break;
		}

		bool isValid = true;
		for (int offset = 1; offset < length; ++offset) {
			const uint8_t follow = static_cast<uint8_t>(text[index + offset]);
			if ((follow & 0xC0) != 0x80) {
				isValid = false;
				break;
			}
			code = (code << 6) | (follow & 0x3F);
		}

		if (isValid) {
			codes.push_back(code);
			index += length;
		} else {
			++index;
		}
	}
	return codes;
}

TextRenderer::TextRenderer(const FontData& fontData) {
	fontData_ = &fontData;
}

void TextRenderer::SubmitRender(IRenderQueue* renderQueue) {
	if (fontData_->fontSize <= 0.0f || text.empty()) {
		return;
	}

	const std::vector<uint32_t> codes = DecodeUtf8(text);
	const float scale = fontSize / fontData_->fontSize;
	const float lineHeight = fontData_->lineHeight * scale;
	const int lineCount = 1 + static_cast<int>(std::count(codes.begin(), codes.end(), kNewLine));

	// 文字の塊の左上を、positionからpivotの割合だけ戻した所に置く。
	const Vector2 blockSize = {MeasureWidth(), lineHeight * static_cast<float>(lineCount)};
	const Vector2 origin = {position.x - pivot.x * blockSize.x, position.y - pivot.y * blockSize.y};

	Vector2 pen = origin;
	for (uint32_t code : codes) {
		if (code == kNewLine) {
			pen.x = origin.x;
			pen.y += lineHeight;
			continue;
		}

		const Glyph* glyph = fontData_->FindGlyph(code);
		if (glyph == nullptr) {
			continue;
		}

		if (glyph->size.x > 0.0f && glyph->size.y > 0.0f) {
			SpriteData sprite;
			sprite.texture = fontData_->texture;
			sprite.anchor = anchor;
			sprite.pivot = {0.0f, 0.0f};
			sprite.position = pen;
			sprite.size = {glyph->size.x * scale, glyph->size.y * scale};
			sprite.rotation = 0.0f;
			sprite.color = color;
			sprite.uvTransform = MakeSpriteUVTransform(
			    {glyph->position.x / fontData_->atlasSize.x, glyph->position.y / fontData_->atlasSize.y},
			    {glyph->size.x / fontData_->atlasSize.x, glyph->size.y / fontData_->atlasSize.y}, 0.0f);
			sprite.sortingOrder = sortingOrder;
			renderQueue->SubmitSprite(sprite);
		}
		pen.x += glyph->advance * scale;
	}
}

float TextRenderer::MeasureWidth() const {
	if (fontData_->fontSize <= 0.0f) {
		return 0.0f;
	}

	const float scale = fontSize / fontData_->fontSize;
	float widest = 0.0f;
	float lineWidth = 0.0f;
	for (uint32_t code : DecodeUtf8(text)) {
		if (code == kNewLine) {
			widest = std::max(widest, lineWidth);
			lineWidth = 0.0f;
			continue;
		}

		const Glyph* glyph = fontData_->FindGlyph(code);
		if (glyph != nullptr) {
			lineWidth += glyph->advance * scale;
		}
	}
	return std::max(widest, lineWidth);
}

} // namespace KujataEngine
