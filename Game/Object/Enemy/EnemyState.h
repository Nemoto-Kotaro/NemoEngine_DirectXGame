#pragma once
#include "Engine/NemoEngine.h"
class Enemy;


class BaseEnemyState {
public:
	virtual void Update() = 0;
	
	virtual void Initialize(Enemy* enemy);

protected:

	Enemy* enemy_;
};


class EnemyStateApproach :public BaseEnemyState {
public:
	void Update() override;
	void Initialize(Enemy* enemy)override;
private:
	//Approach
	static inline Vector3 approachVelocity_ = { 0.0f,0.0f,-3.0f };
	static inline float kLeaveLineZ_ = 11.0f;
};

class EnemyStateLeave :public BaseEnemyState {
public:
	void Update() override;
	void Initialize(Enemy* enemy)override;
private:
	//Leave
	static inline Vector3 leaveVelocity_ = { -3.0f,5.0f, 1.0f };


};
