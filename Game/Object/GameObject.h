#pragma once

//一応処理をまとめられるクラス。
class GameObject {
public:
	virtual ~GameObject() = default;
	virtual void Update() = 0;
	virtual void Draw() {};
};

