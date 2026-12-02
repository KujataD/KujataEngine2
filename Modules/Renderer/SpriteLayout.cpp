#include "SpriteLayout.h"

namespace KujataEngine {

Matrix4x4 MakeSpriteMatrix(const SpriteData& sprite, const Vector2& screenSize) {
	const Vector2 pivotPoint = {
	    sprite.anchor.x * screenSize.x + sprite.position.x,
	    sprite.anchor.y * screenSize.y + sprite.position.y,
	};

	// 行ベクトルに右から掛けるので、大きさ、pivotを原点へ、回転、置く位置の順に掛ける。
	Matrix4x4 matrix = MakeScaleMatrix({sprite.size.x, sprite.size.y, 1.0f});
	matrix = matrix * MakeTranslateMatrix({-sprite.pivot.x * sprite.size.x, -sprite.pivot.y * sprite.size.y, 0.0f});
	matrix = matrix * MakeRotateZMatrix(sprite.rotation);
	matrix = matrix * MakeTranslateMatrix({pivotPoint.x, pivotPoint.y, 0.0f});
	return matrix;
}

Matrix4x4 MakeSpriteUVTransform(const Vector2& offset, const Vector2& scale, float rotation) {
	Matrix4x4 uvTransform = MakeScaleMatrix({scale.x, scale.y, 1.0f});
	uvTransform = uvTransform * MakeRotateZMatrix(rotation);
	uvTransform = uvTransform * MakeTranslateMatrix({offset.x, offset.y, 0.0f});
	return uvTransform;
}

} // namespace KujataEngine
