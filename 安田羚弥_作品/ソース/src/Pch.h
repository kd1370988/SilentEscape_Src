#pragma once

// ==========================
// 基本インクルード
// ==========================
#pragma comment(lib,"winmm.lib")

#define NOMINMAX
#include <windows.h>
#include <iostream>
#include <cassert>
#include "Framework/Core/ComPtr.h" // ComPtrクラス
#include <d3d12.h>

// ==========================
// STL
// ==========================
#include <vector>
#include <string>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <array>
#include <stack>
#include <list>
#include <iterator>
#include <queue>
#include <algorithm>
#include <memory>
#include <random>
#include <fstream>
#include <sstream>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>
#include <future>
#include <filesystem>
#include <chrono>
#include <cstdint>
#include <dxgi1_6.h>
#include <SimpleMath.h>

#define _USE_MATH_DEFINES
#include <math.h>

// ==============================
// ファイルインクルード
// ==============================

// コンフィグ
#include "Framework/Core/EngineConfig.h"

// JSON
#include "Framework/Utility/JsonUtil.h"

// GUID
#include "Framework/Utility/Guid.h"

#include "Framework/GameObject/GameObject.h"
#include "Framework/App.h"

// 描画アイテム
#include "Framework/Core/RenderItem.h"
#include "Framework/Renderer/RenderConstants/RenderConstants.h"

// パイプラインステート
#include "Framework/Renderer/Pipeline/PipelineState.h"

// リソース関係
#include "Framework/ResourceManager/Model/Model.h"
#include "Framework/ResourceManager/Model/ModelManager.h"
#include "Framework/ResourceManager/Texture/Texture.h"
#include "Framework/ResourceManager/Texture/TextureManager.h"
#include "Framework/ResourceManager/Shader/ShaderManager.h"
#include "Framework/ResourceManager/Sound/Sound.h"
#include "Framework/ResourceManager/Sound/SoundManager.h"
#include "Framework/ResourceManager/Effect/Effect.h"
#include "Framework/ResourceManager/Effect/EffectManager.h"
#include "Framework/ResourceManager/ResourceCollector.h"

// サウンド
#include "Framework/Audio/AudioSource/AudioSource.h"

//ImGui
#define IMGUI_DEFINE_MATH_OPERATORS
#include "Framework/imgui/imgui.h"
#include "Framework/imgui/Guizmo/ImGuizmo.h"
#include "Framework/Core/DebugUIManager.h"

// Random
#include "Framework/Core/Random.h"

// Collision
#include "Framework/Core/Collision/CollisionManager.h"

// Factory
#include "Framework/Core/ObjectFactory.h"

// Input
#include "Framework/Core/InputManager.h"

// Time
#include "Framework/Core/Time.h"

// HearingSound
#include "Framework/Core/HearingSound.h"

// Animation
#include "Framework/Animation/Animator.h"

// Observer
#include "Framework/Core/EventManager.h"

// シーン
#include "Framework/Scene/BaseScene/BaseScene.h"