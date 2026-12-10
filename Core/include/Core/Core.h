#pragma once

// ゲームの処理でよく使う、数学と形と検査をまとめて読む。
// JSONとCSVと、エンジンを組み立てる仕組みは、使う所が限られるので入れない。

#include "Core/Assert.h"

#include "Core/Math/Angle.h"
#include "Core/Math/Easing.h"
#include "Core/Math/Interpolation.h"
#include "Core/Math/Matrix3x3.h"
#include "Core/Math/Matrix4x4.h"
#include "Core/Math/Noise.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Random.h"
#include "Core/Math/Vector2.h"
#include "Core/Math/Vector3.h"
#include "Core/Math/Vector4.h"

#include "Core/Geometry/AABB.h"
#include "Core/Geometry/Intersection.h"
#include "Core/Geometry/Segment.h"
#include "Core/Geometry/Shapes.h"
