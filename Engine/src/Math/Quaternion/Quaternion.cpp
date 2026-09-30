#include <NemoEngine/Math/Quaternion/Quaternion.h>
#include <cmath>
#include <algorithm>

namespace NemoEngine {

Quaternion Quaternion::operator*(const Quaternion& quaternion) const {
	return QuaternionMath::Multiply(*this,quaternion);
}


void Quaternion::operator*=(const Quaternion& quaternion) { *this = QuaternionMath::Multiply(*this, quaternion); }

namespace QuaternionMath {
	//初期値で生成する
	Quaternion Identity() {
		return { 0.0f,0.0f,0.0f,1.0f };
	}

	//軸＋角度から回転クォータニオンをつくる
	Quaternion AxisAngle(Vector3 axis, float angle) {
		float half = angle * 0.5f;
		float s = std::sin(half);

		Quaternion q;
		q.x = axis.x * s;
		q.y = axis.y * s;
		q.z = axis.z * s;
		q.w = std::cos(half);

		return q;
	}

	Quaternion RotateX(float angle) { return AxisAngle({ 1.0f,0.0f,0.0f }, angle); }

	Quaternion RotateY(float angle) { return AxisAngle({ 0.0f,1.0f,0.0f }, angle); }

	Quaternion RotateZ(float angle) { return AxisAngle({ 0.0f,0.0f,1.0f }, angle); }


	// クォータニオンの合成（回転の掛け算）
	// (注意)順番で結果が変わる
	Quaternion Multiply(const Quaternion& a, const Quaternion& b) {
		Quaternion q;

		q.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
		q.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
		q.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x;
		q.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w;

		return q;
	}


	// クォータニオンでベクトルを回転させる（forward生成用）
	// ※「この回転を適用した方向ベクトル」を返す
	Vector3 RotateVector(const Quaternion& q, const Vector3& v) {
		Vector3 qv = { q.x, q.y, q.z };

		Vector3 t = Vector3Math::Cross(qv, v) * 2.0f;
		Vector3 result = v + t * q.w + Vector3Math::Cross(qv, t);

		return result;
	}

	//長さ√つき
	float LengthSq(const Quaternion& q) {
		return q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
	}

	//長さ√無
	float Length(const Quaternion& q) {
		return std::sqrt(LengthSq(q));
	}

	//正規化
	Quaternion Normalize(const Quaternion& q) {
		float len = Length(q);
		if (len == 0.0f) {
			return { 0.0f, 0.0f, 0.0f, 1.0f };
		}

		float inv = 1.0f / len;
		return { q.x * inv, q.y * inv, q.z * inv, q.w * inv };
	}

	// 内積
	float Dot(const Quaternion& a, const Quaternion& b) {
		return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
	}

	//差分角度
	float Angle(const Quaternion& a, const Quaternion& b) {
		float dot = Dot(a, b);

		if (dot < 0.0f) {
			dot = -dot;
		}

		return 2.0f * std::acos(std::clamp(dot, -1.0f, 1.0f));
	}

	// 共役（逆回転のベース）
	Quaternion Conjugate(const Quaternion& q) {
		return { -q.x, -q.y, -q.z, q.w };
	}

	// 逆回転（任意の回転を打ち消す）
	Quaternion Inverse(const Quaternion& q) {
		float lenSq = LengthSq(q);
		if (lenSq == 0.0f) {
			return { 0,0,0,1 };
		}

		Quaternion c = Conjugate(q);
		float inv = 1.0f / lenSq;

		return { c.x * inv, c.y * inv, c.z * inv, c.w * inv };
	}

	//その方向を向く回転を作る
	Quaternion LookRotation(const Vector3& forward, const Vector3& up) {
		Vector3 f = forward;
		float fl = std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z);
		if (fl == 0.0f) return { 0,0,0,1 };
		f.x /= fl; f.y /= fl; f.z /= fl;

		Vector3 r = Vector3Math::Cross(up, f);
		float rl = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z);

		//平行対策
		if (rl == 0.0f) {
			Vector3 alternativeUp = (std::abs(f.z) < 0.999f) ? Vector3{ 0,0,1 } : Vector3{ 1,0,0 };
			r = Vector3Math::Cross(alternativeUp, f);
			rl = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z);
		}
		r.x /= rl; r.y /= rl; r.z /= rl;

		Vector3 u = Vector3Math::Cross(f, r);

		// 行列の要素を分かりやすく定義
		float m00 = r.x, m01 = u.x, m02 = f.x;
		float m10 = r.y, m11 = u.y, m12 = f.y;
		float m20 = r.z, m21 = u.z, m22 = f.z;

		float t = m00 + m11 + m22;
		Quaternion q;

		// トレース(t)が0以下の場合は、行列の対角成分で一番大きい要素をベースに計算する（ゼロ除算回避）
		if (t > 0.0f) {
			float s = std::sqrt(t + 1.0f) * 2.0f; // s = 4 * q.w
			q.w = 0.25f * s;
			q.x = (m21 - m12) / s;
			q.y = (m02 - m20) / s;
			q.z = (m10 - m01) / s;
		} else if ((m00 > m11) && (m00 > m22)) {
			float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f; // s = 4 * q.x
			q.w = (m21 - m12) / s;
			q.x = 0.25f * s;
			q.y = (m01 + m10) / s;
			q.z = (m02 + m20) / s;
		} else if (m11 > m22) {
			float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f; // s = 4 * q.y
			q.w = (m02 - m20) / s;
			q.x = (m01 + m10) / s;
			q.y = 0.25f * s;
			q.z = (m12 + m21) / s;
		} else {
			float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f; // s = 4 * q.z
			q.w = (m10 - m01) / s;
			q.x = (m02 + m20) / s;
			q.y = (m12 + m21) / s;
			q.z = 0.25f * s;
		}

		return Normalize(q);
	}


	// 球面補間（回転を滑らかにつなぐ）
	Quaternion Slerp(const Quaternion& a, const Quaternion& b, float t) {
		float dot = Dot(a, b);

		Quaternion end = b;

		if (dot < 0.0f) {
			end = { -b.x, -b.y, -b.z, -b.w };
			dot = -dot;
		}

		if (dot > 0.9995f) {
			Quaternion result = {
				a.x + t * (end.x - a.x),
				a.y + t * (end.y - a.y),
				a.z + t * (end.z - a.z),
				a.w + t * (end.w - a.w)
			};
			return Normalize(result);
		}

		float theta = std::acos(dot);
		float sinTheta = std::sin(theta);

		float w1 = std::sin((1 - t) * theta) / sinTheta;
		float w2 = std::sin(t * theta) / sinTheta;

		return {
			a.x * w1 + end.x * w2,
			a.y * w1 + end.y * w2,
			a.z * w1 + end.z * w2,
			a.w * w1 + end.w * w2
		};
	}

	// 現在の回転から目標回転へ一定角速度で回転
	Quaternion RotateTowards(const Quaternion& current, const Quaternion& target, float maxAngle) {
		float angle = Angle(current, target);

		if (angle <= maxAngle) {
			return target;
		}

		float t = maxAngle / angle;

		return Slerp(current, target, t);
	}

	//オイラー角から作成する
	Quaternion FromEuler(const Vector3& e) {
		float cx = std::cos(e.x * 0.5f);
		float sx = std::sin(e.x * 0.5f);
		float cy = std::cos(e.y * 0.5f);
		float sy = std::sin(e.y * 0.5f);
		float cz = std::cos(e.z * 0.5f);
		float sz = std::sin(e.z * 0.5f);

		Quaternion q;
		q.x = sx * cy * cz + cx * sy * sz;
		q.y = cx * sy * cz - sx * cy * sz;
		q.z = cx * cy * sz - sx * sy * cz;
		q.w = cx * cy * cz + sx * sy * sz;
		return q;
	}

	//オイラー角に変換
	Vector3 ToEuler(const Quaternion& q) {
		Vector3 e;

		//先に X軸（Pitch）を計算
		float sinPitch = 2.0f * (q.w * q.x - q.y * q.z);

		// 【重要】クランプ処理：誤差で -1.0 ～ 1.0 を超えるのを防ぎ、NaNを出さない
		if (sinPitch > 1.0f) sinPitch = 1.0f;
		if (sinPitch < -1.0f) sinPitch = -1.0f;

		//ジンバルロックの判定（X軸が 90度 または -90度 付近の場合）
		if (std::abs(sinPitch) > 0.99999f) {
			// ジンバルロック時は Y と Z の区別がつかなくなるため、片方にまとめる
			e.x = std::asin(sinPitch);
			e.y = 2.0f * std::atan2(q.y, q.w);
			e.z = 0.0f;
		} else {
			e.x = std::asin(sinPitch);

			// Y軸 (Yaw)
			float sinYaw = 2.0f * (q.w * q.y + q.z * q.x);
			float cosYaw = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
			e.y = std::atan2(sinYaw, cosYaw);

			// Z軸 (Roll)
			float sinRoll = 2.0f * (q.w * q.z + q.x * q.y);
			float cosRoll = 1.0f - 2.0f * (q.x * q.x + q.z * q.z);
			e.z = std::atan2(sinRoll, cosRoll);
		}

		return e;
	}
}


} // namespace NemoEngine