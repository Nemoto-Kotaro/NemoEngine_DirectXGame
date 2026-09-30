#pragma once
#include <NemoEngine/NemoEngine.h>
#include <string>

class SkyDome {
private:
	NemoEngine::Transform transform_;
	NemoEngine::Model model_;

public:
	void Initialize(const std::string& texturePath = "", bool useTransparency = false, bool enableLighting = true);
	void Draw();
	void SetScale(float scale);
	void SetOpacity(float opacity);

};

