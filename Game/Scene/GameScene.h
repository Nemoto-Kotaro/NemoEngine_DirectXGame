#pragma once
#include "Engine/Core/Scene/BaseScene/BaseScene.h"
#include "Engine/NemoEngine.h"
#include "../World/SkyDome.h"
#include "../World/Ground.h"

// Enemyを抜いた戦闘用GameScene。Player、Camera、World、Bossをここで管理する。
class GameScene : public NemoEngine::BaseScene {
public:

private:
	//=============シーン処理=============

	void Initialize() override;
	void Update() override;
	void PostUpdate() override;
	void Draw() override;

};
