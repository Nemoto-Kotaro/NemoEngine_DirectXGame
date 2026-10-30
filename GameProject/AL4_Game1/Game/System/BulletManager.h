#pragma once
#include <NemoEngine/NemoEngine.h>
#include "../Object/PlayerBullet.h"
#include <memory>
#include <list>

class BulletManager {
public:
	void AddPlayerBullet(std::unique_ptr<PlayerBullet> bullet);

	void Update();
	void Draw();

private:
	std::list<std::unique_ptr<PlayerBullet>> playerBullets_;
public:
	const std::list<std::unique_ptr<PlayerBullet>>& GetPlayerBullets() const {return playerBullets_;}
};