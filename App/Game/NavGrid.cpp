#include "NavGrid.h"

#include "BahamutAI/Navigation/Pathfinding/AStar.h"

#include <algorithm>
#include <cmath>
#include <limits>

using namespace KujataEngine;

void NavGrid::Reset(const StageData& stage, float agentRadius) {
	agentRadius_ = agentRadius;

	// 前の壁が残らないように、一度空にする。
	grid_.cells.clear();
	grid_.ResizeGridCells(static_cast<uint32_t>(stage.width), static_cast<uint32_t>(stage.depth));
	for (int row = 0; row < stage.depth; row++) {
		for (int column = 0; column < stage.width; column++) {
			if (stage.GetTile(column, row) != Tile::Floor) {
				// 表は上の行ほど奥なので、行を裏返す。
				grid_.cells[stage.depth - 1 - row][column].walkable = false;
			}
		}
	}
}

bool NavGrid::IsStraightWalkable(const Vector3& from, const Vector3& to) const {
	Vector3 offset = to - from;
	offset.y = 0.0f;
	const float length = Length(offset);
	if (length <= 0.0f) {
		return IsLineWalkable(from, to);
	}

	// 体の左右の端も通れるかを調べて、角に引っかからないようにする。
	const Vector3 side = Vector3{offset.z, 0.0f, -offset.x} * (agentRadius_ / length);
	return IsLineWalkable(from, to) && IsLineWalkable(from + side, to + side) && IsLineWalkable(from - side, to - side);
}

bool NavGrid::IsLineWalkable(const Vector3& from, const Vector3& to) const {
	Vector3 offset = to - from;
	offset.y = 0.0f;
	const int sampleCount = std::max(1, static_cast<int>(std::ceil(Length(offset) / (StageData::kTileSize * kSampleRatio))));
	for (int i = 0; i <= sampleCount; i++) {
		const BahamutAI::GridIndex index = ToIndex(from + offset * (static_cast<float>(i) / static_cast<float>(sampleCount)));
		if (!grid_.IsWalkable(index.x, index.y)) {
			return false;
		}
	}
	return true;
}

std::vector<Vector3> NavGrid::FindPath(const Vector3& from, const Vector3& to) const {
	BahamutAI::GridIndex start;
	BahamutAI::GridIndex goal;
	if (!FindWalkableIndex(from, &start) || !FindWalkableIndex(to, &goal)) {
		return {};
	}

	BahamutAI::AStar astar;
	astar.Init(&grid_);

	std::vector<Vector3> path;
	for (const BahamutAI::GridIndex& index : astar.FindPath(start, goal)) {
		path.push_back(ToWorld(index, from.y));
	}
	return path;
}

BahamutAI::GridIndex NavGrid::ToIndex(const Vector3& position) const {
	const auto toCell = [](float value, uint32_t count) {
		const int cell = static_cast<int>(std::floor(value / StageData::kTileSize + static_cast<float>(count) * 0.5f));
		return static_cast<uint32_t>(std::clamp(cell, 0, static_cast<int>(count) - 1));
	};
	return {toCell(position.x, grid_.width), toCell(position.z, grid_.height)};
}

Vector3 NavGrid::ToWorld(const BahamutAI::GridIndex& index, float height) const {
	const auto toPosition = [](uint32_t cell, uint32_t count) {
		return (static_cast<float>(cell) + 0.5f - static_cast<float>(count) * 0.5f) * StageData::kTileSize;
	};
	return {toPosition(index.x, grid_.width), height, toPosition(index.y, grid_.height)};
}

bool NavGrid::FindWalkableIndex(const Vector3& position, BahamutAI::GridIndex* index) const {
	const BahamutAI::GridIndex center = ToIndex(position);
	if (grid_.IsWalkable(center.x, center.y)) {
		*index = center;
		return true;
	}

	float nearestDistance = std::numeric_limits<float>::max();
	for (int dy = -kNearestSearchCells; dy <= kNearestSearchCells; dy++) {
		for (int dx = -kNearestSearchCells; dx <= kNearestSearchCells; dx++) {
			// 床の外を指す番号は、符号なしに直すと大きな値になり、通れないと判定される。
			const BahamutAI::GridIndex candidate = {center.x + static_cast<uint32_t>(dx), center.y + static_cast<uint32_t>(dy)};
			if (!grid_.IsWalkable(candidate.x, candidate.y)) {
				continue;
			}
			Vector3 offset = ToWorld(candidate, position.y) - position;
			const float distance = Length(offset);
			if (distance < nearestDistance) {
				nearestDistance = distance;
				*index = candidate;
			}
		}
	}
	return nearestDistance < std::numeric_limits<float>::max();
}
