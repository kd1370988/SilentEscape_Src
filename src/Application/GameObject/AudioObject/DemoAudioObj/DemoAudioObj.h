#pragma once

#include "../AudioObjectBase/AudioObjectBase.h"

class DemoAudio : public AudioObjectBase
{
public:

	GENERATE_CLASS_TYPE(DemoAudio)

	DemoAudio();
	~DemoAudio();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

	void DrawImGui() override;
};