#pragma once
#include "../Character/BaseCharacter.h"

class Enemy : public BaseCharacter {
public:

	void Initialize(const std::map<std::string, Model*>& models) override;
	void Update() override;
	void PostUpdate() override;


	static void RegisterGlobalVariables();
	static void ApplyGlobalVariables();

public:

	void SetTranslate(const Vector3& translate) { localTransform_.translate = translate; };

private:

	void Move();
private:
	static const inline char* className = "Enemy";
	Transform localTransform_;


	static inline Vector3 kSize = { 0.8f,0.8f,0.8f };
	static Vector3 GetHalfSize() { return kSize / 2.0f; };


	const char* bodyName = "Body";
	Transform bodyLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	Vector3 bodyRotatedEdit_;
	Hierarchy bodyParent_;

	const char* arm_LName = "Arm_L";
	Transform arm_LLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	Vector3 arm_LBaseTranslate = { 0.0f,0.0f,0.0f };
	Vector3 arm_LRotatedEdit_;
	Hierarchy arm_LParent_;

	const char* arm_RName = "Arm_R";
	Transform arm_RLocalTransform_ = { {1.0f,1.0f,1.0f}, { 0.0f,0.0f,0.0f,1.0f} ,{0.0f,0.0f,0.0f} };
	Vector3 arm_RBaseTranslate = { 0.0f,0.0f,0.0f };
	Vector3 arm_RRotatedEdit_;
	Hierarchy  arm_RParent_;

	//========移動========

	static inline float kRotateSpeed = 0.5f;
	static inline float kMoveSpeed = 2.0f;

	static inline Vector3 kArmRotateOffset = { 0.0f,0.0f,0.05f };
	float armAngle = 0.0f;
	static inline float kArmAngleSpeed = 10.0f;
};

