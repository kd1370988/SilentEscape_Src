#pragma once

namespace Engine::Config
{
	static constexpr uint32_t FrameCount = 3;

	static constexpr uint32_t DefaultWidth = 1280;
	static constexpr uint32_t DefaultHeight = 720;

	namespace Filter
	{
		static constexpr const char* Scene = "JSON Files (*.json)\0*.json\0All Files (*.*)\0*.*\0";
		static constexpr const char* Model = "Model Files (*.gltf;*.glb;*.obj;*.fbx)\0*.gltf;*.glb;*.obj;*.fbx\0All Files (*.*)\0*.*\0";
		static constexpr const char* Texture = "Texture Files (*.png;*.jpg;*.tga;*.dds)\0*.png;*.jpg;*.tga;*.dds\0All Files (*.*)\0*.*\0";
		static constexpr const char* Audio = "Audio Files (*.wav;*.mp3;*.ogg)\0*.wav;*.mp3;*.ogg\0All Files (*.*)\0*.*\0";
		static constexpr const char* PNG = "PNG Files (*.png)\0*.png\0All Files (*.*)\0*.*\0";
	}

}