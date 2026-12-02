#pragma once

// ==========================
// PatrolPoint Class
// ==========================
class PatrolPoint : public GameObject
{
public:

	PatrolPoint() = default;
	~PatrolPoint() override = default;

	void Init() override;
	void Update() override;
};