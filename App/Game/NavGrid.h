#pragma once

#include "BahamutAI/Navigation/Grid.h"
#include "Core/Math/Vector3.h"

#include <vector>

/// <summary>
/// 原点を中心にした床を同じ大きさのマスに分けて壁のマスを覚え、BahamutAIのA*で壁を回り込む道順を求める。
/// </summary>
class NavGrid {
public:
	/// <summary>
	/// 一辺areaSizeの床を、一辺cellSizeのマスに分け直して、どのマスも通れるようにする。
	/// </summary>
	void Reset(float areaSize, float cellSize);

	/// <summary>
	/// 中心center、大きさsizeの箱を、marginだけ太らせた範囲に中心があるマスを通れなくする。
	/// marginは、歩く物が壁の角に引っかからないように、その横幅の半分にする。
	/// </summary>
	void Block(const KujataEngine::Vector3& center, const KujataEngine::Vector3& size, float margin);

	/// <summary>
	/// fromからtoまで、通れないマスを踏まずにまっすぐ行ければtrueを返す。
	/// </summary>
	bool IsStraightWalkable(const KujataEngine::Vector3& from, const KujataEngine::Vector3& to) const;

	/// <summary>
	/// fromからtoへの道順を、通るマスの中心の並びで返す。高さはfromと同じ。たどり着けなければ空を返す。
	/// 端が通れないマスにあるときは、近くの通れるマスを端にする。
	/// </summary>
	std::vector<KujataEngine::Vector3> FindPath(const KujataEngine::Vector3& from, const KujataEngine::Vector3& to) const;

private:
	// 通れるマスを探すときに、元のマスから離れてよいマスの数。
	static constexpr int kNearestSearchCells = 4;

	// まっすぐ行けるかを調べる点の間隔で、マスの大きさに掛ける割合。
	static constexpr float kSampleRatio = 0.25f;

	/// <summary>
	/// 世界の点があるマスを返し、床の外なら端のマスにする。
	/// </summary>
	BahamutAI::GridIndex ToIndex(const KujataEngine::Vector3& position) const;

	/// <summary>
	/// マスの中心の世界の位置を、高さheightで返す。
	/// </summary>
	KujataEngine::Vector3 ToWorld(const BahamutAI::GridIndex& index, float height) const;

	/// <summary>
	/// positionのマスが通れなければ、positionにいちばん近い通れるマスに置き換える。近くになければfalseを返す。
	/// </summary>
	bool FindWalkableIndex(const KujataEngine::Vector3& position, BahamutAI::GridIndex* index) const;

	// A*に渡すマス目で、xは世界のX、yは世界のZに当たる。
	BahamutAI::Grid grid_ = {};
	float areaSize_ = 0.0f;
	float cellSize_ = 1.0f;
};
