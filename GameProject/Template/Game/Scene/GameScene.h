#pragma once
#include <NemoEngine/Scene/BaseScene/BaseScene.h>
#include <NemoEngine/NemoEngine.h>


class GameScene : public NemoEngine::BaseScene {
public:
private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void PostUpdate() override;
	void Draw() override;
};
