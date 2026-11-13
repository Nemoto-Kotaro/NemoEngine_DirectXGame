#pragma once

#include <NemoEngine/Math/Vector/Vector.h>

namespace NemoEngine {

//パーティクル生成の設定
//基本的に全て範囲を指定できる

struct FloatParameter {
	bool isRandom = false;
	float fixed = 0.0f;
	float min = 0.0f;
	float max = 0.0f;

	static FloatParameter Fixed(float value);
	static FloatParameter Range(float minimum, float maximum);
	bool IsValid() const;
	float Sample() const;
};

struct Vector3Parameter {
	FloatParameter x, y, z;
	static Vector3Parameter Fixed(const Vector3& value);
	static Vector3Parameter Range(const Vector3& minimum, const Vector3& maximum);
	bool IsValid() const;
	Vector3 Sample() const;
};

struct Vector4Parameter {
	FloatParameter x, y, z, w;
	static Vector4Parameter Fixed(const Vector4& value);
	static Vector4Parameter Range(const Vector4& minimum, const Vector4& maximum);
	bool IsValid() const;
	Vector4 Sample() const;
};

struct ParticleSpawnSettings {
	Vector3Parameter localOffset = Vector3Parameter::Fixed({});
	Vector3Parameter velocity = Vector3Parameter::Fixed({}); // ワールド空間の速度
	Vector3Parameter startScale = Vector3Parameter::Fixed({ 1.0f, 1.0f, 1.0f });
	Vector3Parameter endScale = Vector3Parameter::Fixed({ 1.0f, 1.0f, 1.0f });
	Vector3Parameter rotationEuler = Vector3Parameter::Fixed({}); // ラジアン
	Vector3Parameter angularVelocity = Vector3Parameter::Fixed({}); // 粒子のローカル軸まわり、ラジアン/秒
	Vector4Parameter startColor = Vector4Parameter::Fixed({ 1.0f, 1.0f, 1.0f, 1.0f });
	Vector4Parameter endColor = Vector4Parameter::Fixed({ 1.0f, 1.0f, 1.0f, 0.0f });
	FloatParameter lifetime = FloatParameter::Fixed(1.0f);

	bool IsValid() const;
};

} // namespace NemoEngine
