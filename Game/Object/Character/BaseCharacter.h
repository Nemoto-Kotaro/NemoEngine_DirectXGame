#pragma once
#include "../GameObject.h"
#include "Engine/NemoEngine.h"
#include <vector>
#include <map>

class BaseCharacter :public GameObject {
public:
	virtual void Initialize(const std::map<std::string, Model*>& models) {};
	virtual void Update() override = 0;
	virtual void Draw() override;

protected:
	std::map<std::string,Model*> models_;
	std::map<std::string,Transform> modelTransforms_;
};

