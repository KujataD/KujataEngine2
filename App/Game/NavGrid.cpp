#include "NavGrid.h"

#include "BahamutAI/Navigation/Pathfinding/AStar.h"

#include <algorithm>
#include <cmath>
#include <limits>

using namespace KujataEngine;

void NavGrid::Reset(float areaSize, float cellSize) {
	areaSize_ = areaSize;
	cellSize_ = cellSize;
	const uint32_t count = static_cast<uint32_t>(std::ceil(areaSize / cellSize));

	// 前の壁が残らないように、一度空にする。
	grid_.cells.clear();
	grid_.ResizeGridCells(count, count);
}

void NavGrid::Block(const Vector3& center, const Vector3& size, float margin) {
	const float halfX = size.x * 0.5f + margin;
	const float halfZ = size.z * 0.5f + margin;
	for (uint32_t y = 0; y < grid_.height; y++) {
		for (uint32_t x = 0; x < grid_.width; x++) {
			const Vector3 cell = ToWorld({x, y}, 0.0f);
			if (std::abs(cell.x - center.x) <= halfX && std::abs(cell.z - center.z) <= halfZ) {
				grid_.cells[y][x].walkable = false;
			}
		}
	}
}

bool NavGrid::IsStraightWalkable(const Vector3& from, const Vector3& to) const {
	Vector3 offset = to - from;
	offset.y = 0.0f;
	const int sampleCount = std::max(1, static_cast<int>(std::ceil(Length(offset) / (cellSize_ * kSampleRatio))));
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
	const auto toCell = [this](float value, uint32_t count) {
		const int cell = static_cast<int>(std::floor((value + areaSize_ * 0.5f) / cellSize_));
		return static_cast<uint32_t>(std::clamp(cell, 0, static_cast<int>(count) - 1));
	};
	return {toCell(position.x, grid_.width), toCell(position.z, grid_.height)};
}

Vector3 NavGrid::ToWorld(const BahamutAI::GridIndex& index, float height) const {
	const float origin = -areaSize_ * 0.5f;
	return {origin + (static_cast<float>(index.x) + 0.5f) * cellSize_, height, origin + (static_cast<float>(index.y) + 0.5f) * cellSize_};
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
