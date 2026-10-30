#pragma once
#include <NemoEngine/NemoEngine.h>
#include <string>

class SkyDome {
private:
	NemoEngine::Object3D object_;

public:
	void Initialize(bool enableLighting = true, bool useTransparency = false, const std::string& texturePath = "");
	void Draw();
	void SetScale(float scale);
	void SetOpacity(float opacity);

};
