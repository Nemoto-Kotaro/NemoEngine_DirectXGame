#pragma once
#include "BattleResult.h"
#include "Engine/Core/Scene/BaseScene/BaseScene.h"

class ResultScene : public NemoEngine::BaseScene {
public:
	explicit ResultScene(BattleResult result) : result_(result) {}

private:
	void Initialize() override;
	void Update() override;
	void Draw() override;

	BattleResult result_;
};
