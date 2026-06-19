#pragma once
class GameObject {
public:
	virtual ~GameObject() = default;
	virtual void Initialize() {};
	virtual void Update() = 0;
	virtual void Draw() {};
};

