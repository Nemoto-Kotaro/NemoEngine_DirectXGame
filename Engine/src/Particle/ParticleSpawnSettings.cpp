#include <NemoEngine/Particle/ParticleSpawnSettings.h>

#include <NemoEngine/NemoEngine.h>
#include <cmath>

namespace NemoEngine {

	FloatParameter FloatParameter::Fixed(float value) { return { false, value, 0.0f, 0.0f }; }
	FloatParameter FloatParameter::Range(float minimum, float maximum) { return { true, 0.0f, minimum, maximum }; }

	bool FloatParameter::IsValid() const {
		if (isRandom) {
			return std::isfinite(min) && std::isfinite(max) && min <= max;
		}

		return  std::isfinite(fixed);
	}

	float FloatParameter::Sample() const {
		if (isRandom) {
			return NemoEngine::Random(min, max);
		}

		return fixed;
	}

	Vector3Parameter Vector3Parameter::Fixed(const Vector3& value) {
		return { FloatParameter::Fixed(value.x), FloatParameter::Fixed(value.y), FloatParameter::Fixed(value.z) };
	}

	Vector3Parameter Vector3Parameter::Range(const Vector3& minimum, const Vector3& maximum) {
		return { FloatParameter::Range(minimum.x, maximum.x), FloatParameter::Range(minimum.y, maximum.y), FloatParameter::Range(minimum.z, maximum.z) };
	}

	bool Vector3Parameter::IsValid() const { return x.IsValid() && y.IsValid() && z.IsValid(); }

	Vector3 Vector3Parameter::Sample() const { return { x.Sample(), y.Sample(), z.Sample() }; }

	Vector4Parameter Vector4Parameter::Fixed(const Vector4& value) {
		return { FloatParameter::Fixed(value.x), FloatParameter::Fixed(value.y), FloatParameter::Fixed(value.z), FloatParameter::Fixed(value.w) };
	}

	Vector4Parameter Vector4Parameter::Range(const Vector4& minimum, const Vector4& maximum) {
		return { FloatParameter::Range(minimum.x, maximum.x), FloatParameter::Range(minimum.y, maximum.y),
			FloatParameter::Range(minimum.z, maximum.z), FloatParameter::Range(minimum.w, maximum.w) };
	}

	bool Vector4Parameter::IsValid() const { return x.IsValid() && y.IsValid() && z.IsValid() && w.IsValid(); }

	Vector4 Vector4Parameter::Sample() const { return { x.Sample(), y.Sample(), z.Sample(), w.Sample() }; }

	bool ParticleSpawnSettings::IsValid() const {
		if (!lifetime.IsValid()) {
			return false;
		}

		if (lifetime.isRandom) {
			if (lifetime.min <= 0.0f) {
				return  false;
			}
		} else if (lifetime.fixed <= 0.0f) {
			return  false;
		}

		return localOffset.IsValid()
			&& velocity.IsValid()
			&& startScale.IsValid()
			&& endScale.IsValid()
			&& rotationEuler.IsValid()
			&& angularVelocity.IsValid()
			&& startColor.IsValid()
			&& endColor.IsValid();
	}

} // namespace NemoEngine
