#pragma once

// モジュールの窓口をまとめて読む。IGpuはDirectX 12のヘッダーを読むので入れない。

#include "Interface/AssetData.h"
#include "Interface/AssetHandle.h"
#include "Interface/IAssetLibrary.h"
#include "Interface/IAudio.h"
#include "Interface/ICollisionListener.h"
#include "Interface/IConsoleCommands.h"
#include "Interface/IEffects.h"
#include "Interface/IInputActions.h"
#include "Interface/ILineRenderer.h"
#include "Interface/IParticleRenderer.h"
#include "Interface/IPhysicsQuery.h"
#include "Interface/IRenderQueue.h"
#include "Interface/IRenderable.h"
#include "Interface/ISceneSwitcher.h"
#include "Interface/ITime.h"
#include "Interface/IWindow.h"
#include "Interface/InputCodes.h"
#include "Interface/LineShapes.h"
#include "Interface/ParticleData.h"
