#include <NemoEngine/Particle/ParticleEffect.h>
#include <NemoEngine/NemoEngine.h>
#include <json.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <numbers>

namespace NemoEngine {

static void to_json(nlohmann::json& json, const Vector2& value) {
	json = {
		{ "x", value.x },
		{ "y", value.y }
	};
}

static void from_json(const nlohmann::json& json, Vector2& value) {
	json.at("x").get_to(value.x);
	json.at("y").get_to(value.y);
}

static void to_json(nlohmann::json& json, const Vector3& value) {
	json = {
		{ "x", value.x },
		{ "y", value.y },
		{ "z", value.z }
	};
}

static void from_json(const nlohmann::json& json, Vector3& value) {
	json.at("x").get_to(value.x);
	json.at("y").get_to(value.y);
	json.at("z").get_to(value.z);
}

static void to_json(nlohmann::json& json, const FloatParameter& value) {
	json = {
		{ "isRandom", value.isRandom },
		{ "fixed", value.fixed },
		{ "min", value.min },
		{ "max", value.max }
	};
}

static void from_json(const nlohmann::json& json, FloatParameter& value) {
	json.at("isRandom").get_to(value.isRandom);
	json.at("fixed").get_to(value.fixed);
	json.at("min").get_to(value.min);
	json.at("max").get_to(value.max);
}

static void to_json(nlohmann::json& json, const Vector3Parameter& value) {
	json = {
		{ "x", value.x },
		{ "y", value.y },
		{ "z", value.z }
	};
}

static void from_json(const nlohmann::json& json, Vector3Parameter& value) {
	json.at("x").get_to(value.x);
	json.at("y").get_to(value.y);
	json.at("z").get_to(value.z);
}

static void to_json(nlohmann::json& json, const Vector4Parameter& value) {
	json = {
		{ "x", value.x },
		{ "y", value.y },
		{ "z", value.z },
		{ "w", value.w }
	};
}

static void from_json(const nlohmann::json& json, Vector4Parameter& value) {
	json.at("x").get_to(value.x);
	json.at("y").get_to(value.y);
	json.at("z").get_to(value.z);
	json.at("w").get_to(value.w);
}

static void to_json(nlohmann::json& json, const ParticleSpawnSettings& value) {
	json = {
		{ "localOffset", value.localOffset },
		{ "velocity", value.velocity },
		{ "startScale", value.startScale },
		{ "endScale", value.endScale },
		{ "rotationEuler", value.rotationEuler },
		{ "angularVelocity", value.angularVelocity },
		{ "startColor", value.startColor },
		{ "endColor", value.endColor },
		{ "lifetime", value.lifetime }
	};
}

static void from_json(const nlohmann::json& json, ParticleSpawnSettings& value) {
	json.at("localOffset").get_to(value.localOffset);
	json.at("velocity").get_to(value.velocity);
	json.at("startScale").get_to(value.startScale);
	json.at("endScale").get_to(value.endScale);
	json.at("rotationEuler").get_to(value.rotationEuler);
	json.at("angularVelocity").get_to(value.angularVelocity);
	json.at("startColor").get_to(value.startColor);
	json.at("endColor").get_to(value.endColor);
	json.at("lifetime").get_to(value.lifetime);
}

static void to_json(nlohmann::json& json, const ParticleEmission& value) {
	json = {
		{ "shape", value.shape },
		{ "isSurfaceOnly", value.isSurfaceOnly },
		{ "halfSize", value.halfSize },
		{ "radius", value.radius },
		{ "height", value.height },
		{ "direction", value.direction },
		{ "axis", value.axis },
		{ "spread", value.spread },
		{ "speed", value.speed }
	};
}

static void from_json(const nlohmann::json& json, ParticleEmission& value) {
	json.at("shape").get_to(value.shape);
	json.at("isSurfaceOnly").get_to(value.isSurfaceOnly);
	json.at("halfSize").get_to(value.halfSize);
	json.at("radius").get_to(value.radius);
	json.at("height").get_to(value.height);
	json.at("direction").get_to(value.direction);
	json.at("axis").get_to(value.axis);
	json.at("spread").get_to(value.spread);
	json.at("speed").get_to(value.speed);
}

static void to_json(nlohmann::json& json, const ParticleColorKey& value) {
	json = {
		{ "time", value.time },
		{ "color", value.color }
	};
}

static void from_json(const nlohmann::json& json, ParticleColorKey& value) {
	json.at("time").get_to(value.time);
	json.at("color").get_to(value.color);
}

static void to_json(nlohmann::json& json, const ParticleMotion& value) {
	json = {
		{ "acceleration", value.acceleration },
		{ "drag", value.drag },
		{ "convergeOrbitSpeed", value.convergeOrbitSpeed },
		{ "isConverging", value.isConverging },
		{ "isFacingCenter", value.isFacingCenter },
		{ "size", value.size },
		{ "alpha", value.alpha },
		{ "speed", value.speed },
		{ "tint", value.tint }
	};
}

static void from_json(const nlohmann::json& json, ParticleMotion& value) {
	json.at("acceleration").get_to(value.acceleration);
	json.at("drag").get_to(value.drag);
	value.convergeOrbitSpeed = json.value("convergeOrbitSpeed", 0.0f);
	value.isConverging = json.value("isConverging", false);
	value.isFacingCenter = json.value("isFacingCenter", false);
	json.at("size").get_to(value.size);
	json.at("alpha").get_to(value.alpha);
	json.at("speed").get_to(value.speed);
	json.at("tint").get_to(value.tint);
}

static void to_json(nlohmann::json& json, const ParticleField& value) {
	json = {
		{ "center", value.center },
		{ "radius", value.radius },
		{ "isKillEnabled", value.isKillEnabled },
		{ "isWindEnabled", value.isWindEnabled },
		{ "windAcceleration", value.windAcceleration }
	};
}

static void from_json(const nlohmann::json& json, ParticleField& value) {
	json.at("center").get_to(value.center);
	json.at("radius").get_to(value.radius);
	json.at("isKillEnabled").get_to(value.isKillEnabled);
	json.at("isWindEnabled").get_to(value.isWindEnabled);
	json.at("windAcceleration").get_to(value.windAcceleration);
}

static void to_json(nlohmann::json& json, const ParticleEmitterPreset& value) {
	json = {
		{ "name", value.name },
		{ "modelPath", value.modelPath },
		{ "texturePath", value.texturePath },
		{ "offset", value.offset },
		{ "rotation", value.rotation },
		{ "spawn", value.spawn },
		{ "emission", value.emission },
		{ "motion", value.motion },
		{ "isBillboard", value.isBillboard },
		{ "isAdditive", value.isAdditive },
		{ "count", value.count },
		{ "capacity", value.capacity },
		{ "delay", value.delay },
		{ "isRepeating", value.isRepeating },
		{ "interval", value.interval },
		{ "duration", value.duration }
	};
}

static void from_json(const nlohmann::json& json, ParticleEmitterPreset& value) {
	json.at("name").get_to(value.name);
	json.at("modelPath").get_to(value.modelPath);
	json.at("texturePath").get_to(value.texturePath);
	json.at("offset").get_to(value.offset);
	json.at("rotation").get_to(value.rotation);
	json.at("spawn").get_to(value.spawn);
	json.at("emission").get_to(value.emission);
	json.at("motion").get_to(value.motion);
	json.at("isBillboard").get_to(value.isBillboard);
	json.at("isAdditive").get_to(value.isAdditive);
	json.at("count").get_to(value.count);
	json.at("capacity").get_to(value.capacity);
	json.at("delay").get_to(value.delay);
	json.at("isRepeating").get_to(value.isRepeating);
	json.at("interval").get_to(value.interval);
	json.at("duration").get_to(value.duration);
}

static void to_json(nlohmann::json& json, const ParticleEffectPreset& value) {
	json = {
		{ "emitters", value.emitters },
		{ "fields", value.fields },
		{ "isBillboard", value.isBillboard }
	};
}

static void from_json(const nlohmann::json& json, ParticleEffectPreset& value) {
	json.at("emitters").get_to(value.emitters);
	json.at("fields").get_to(value.fields);
	value.isBillboard = json.value("isBillboard", false);
}

bool ParticleEffectPreset::operator==(const ParticleEffectPreset& other) const {
	return nlohmann::json(*this) == nlohmann::json(other);
}

bool ParticleEffectPreset::IsValid() const {
	const auto within = [](float value, float min, float max) { return value >= min && value <= max; };
	const auto vector = [&](const Vector3& value) {
		return within(value.x, -100000.0f, 100000.0f) && within(value.y, -100000.0f, 100000.0f) &&
			within(value.z, -100000.0f, 100000.0f);
	};
	const auto curve = [&](const std::vector<Vector2>& keys, float max) {
		float previous = -1.0f;
		for (const Vector2& key : keys) {
			if (!within(key.x, 0.0f, 1.0f) || key.x <= previous || !within(key.y, 0.0f, max)) {
				return false;
			}

			previous = key.x;
		}

		return keys.size() <= 64;
	};
	if (emitters.empty() || emitters.size() > 32 || fields.size() > 32) {
		return false;
	}

	for (const ParticleEmitterPreset& emitterPreset : emitters) {
		const ParticleEmission& shape = emitterPreset.emission;
		if (!emitterPreset.spawn.IsValid() || !vector(emitterPreset.offset) || !vector(emitterPreset.rotation) ||
			emitterPreset.count < 1 || emitterPreset.count > 4096 || emitterPreset.capacity < 1 || emitterPreset.capacity > 4096 ||
			!within(emitterPreset.delay, 0.0f, 600.0f) || !within(emitterPreset.interval, 0.01f, 600.0f) ||
			(emitterPreset.duration != -1.0f && !within(emitterPreset.duration, 0.0f, 600.0f)) ||
			shape.shape < ParticleShape::Point || shape.shape > ParticleShape::Cone ||
			shape.direction < ParticleDirection::InitialVelocity || shape.direction > ParticleDirection::Spread ||
			!vector(shape.halfSize) || shape.halfSize.x < 0 || shape.halfSize.y < 0 || shape.halfSize.z < 0 ||
			!within(shape.radius, 0, 100000) || !within(shape.height, 0, 100000) ||
			!vector(shape.axis) || !within(shape.spread, 0, std::numbers::pi_v<float>) || !shape.speed.IsValid() ||
			!vector(emitterPreset.motion.acceleration) || !within(emitterPreset.motion.drag, 0, 1000) ||
			!within(emitterPreset.motion.convergeOrbitSpeed, -100, 100) ||
			!curve(emitterPreset.motion.size, 100) || !curve(emitterPreset.motion.alpha, 1) || !curve(emitterPreset.motion.speed, 100) ||
			emitterPreset.motion.tint.size() > 64) {
			return false;
		}

		float previous = -1.0f;
		for (const ParticleColorKey& key : emitterPreset.motion.tint) {
			if (!within(key.time, 0, 1) || key.time <= previous || !within(key.color.x, 0, 1) ||
				!within(key.color.y, 0, 1) || !within(key.color.z, 0, 1)) { return false; }
			previous = key.time;
		}
	}

	for (const ParticleField& field : fields) {
		if (!vector(field.center) || !within(field.radius, 0, 100000) || !vector(field.windAcceleration)) {
			return false;
		}
	}

	return true;
}

bool ParticleEffectPreset::Load(const std::filesystem::path& path) {
	std::ifstream input(path);
	if (!input) {
		return false;
	}

	try {
		const nlohmann::json document = nlohmann::json::parse(input, nullptr, false);
		if (document.is_discarded()) {
			return false;
		}

		ParticleEffectPreset loadedPreset = document.get<ParticleEffectPreset>();
		if (!loadedPreset.IsValid()) {
			return false;
		}

		*this = std::move(loadedPreset);
		return true;
	} catch (const nlohmann::json::exception&) {
		return false;
	}
}

bool ParticleEffectPreset::Save(const std::filesystem::path& path) const {
	if (path.empty() || !IsValid()) {
		return false;
	}

	std::error_code error;
	if (path.has_parent_path()) {
		std::filesystem::create_directories(path.parent_path(), error);
		if (error) {
			return false;
		}
	}

	std::filesystem::path temporary = path;
	temporary += ".tmp";
	if (std::filesystem::exists(temporary, error) || error) {
		return false;
	}

	const std::string content = nlohmann::json(*this).dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
	std::ofstream output(temporary, std::ios::binary);
	output << content << '\n';
	output.close();
	if (output) {
		std::filesystem::rename(temporary, path, error);
		if (!error) {
			return true;
		}
	}

	std::filesystem::remove(temporary, error);
	return false;
}

bool ParticleEffect::Play(const ParticleEffectPreset& preset, const Vector3& position, int onlyEmitterIndex) {
	if (!preset.IsValid() || onlyEmitterIndex < -1 || onlyEmitterIndex >= static_cast<int>(preset.emitters.size())) {
		return false;
	}

	std::vector<Track> tracks;
	for (int i = 0; i < static_cast<int>(preset.emitters.size()); ++i) {
		if (onlyEmitterIndex >= 0 && onlyEmitterIndex != i) {
			continue;
		}

		const ParticleEmitterPreset& emitterPreset = preset.emitters[i];
		std::error_code error;
		if (!emitterPreset.modelPath.empty() && (!std::filesystem::is_regular_file(emitterPreset.modelPath, error) ||
			std::filesystem::path(emitterPreset.modelPath).extension() != ".obj")) { return false; }
		if (!emitterPreset.texturePath.empty() && !std::filesystem::is_regular_file(emitterPreset.texturePath, error)) {
			return false;
		}

		Model model = emitterPreset.modelPath.empty() ? CreatePrimitiveModel(PrimitiveType::Quad) : ModelLoad(emitterPreset.modelPath);
		if (!model.HasVisual()) {
			return false;
		}

		Track track{ ParticleEmitter(static_cast<size_t>(emitterPreset.capacity)) };
		track.emitter.SetModel(model);
		if (!emitterPreset.texturePath.empty()) {
			const Texture texture = TextureLoad(emitterPreset.texturePath);
			if (texture.handle.ptr == 0) {
				return false;
			}

			track.emitter.SetTextureForAllSubMeshes(texture);
		}

		track.emitter.GetTransform().translate = position + emitterPreset.offset;
		track.emitter.GetTransform().rotation = QuaternionMath::FromEuler(emitterPreset.rotation);
		track.emitter.GetSpawnSettings() = emitterPreset.spawn;
		track.emitter.emission = emitterPreset.emission;
		track.emitter.motion = emitterPreset.motion;
		track.emitter.SetIsBillboard(emitterPreset.isBillboard);
		track.emitter.blendMode = emitterPreset.isAdditive ? BlendMode::kAdd : BlendMode::kNormal;
		track.delay = emitterPreset.delay;
		track.interval = emitterPreset.isRepeating ? emitterPreset.interval : 0;
		track.duration = emitterPreset.duration;
		track.count = emitterPreset.count;
		tracks.push_back(std::move(track));
	}

	tracks_ = std::move(tracks);
	fields_ = preset.fields;
	position_ = position;
	isBillboard_ = preset.isBillboard;
	for (ParticleField& field : fields_) {
		field.center += position;
	}

	effectTimer_ = 0.0;
	Update(0.0f);
	return true;
}

void ParticleEffect::Update(float deltaTime) {
	if (!std::isfinite(deltaTime) || deltaTime < 0.0f) {
		return;
	}

	const double endTime = effectTimer_ + deltaTime;
	for (Track& track : tracks_) {
		double currentTime = effectTimer_;
		while (track.interval > 0.0 || track.emittedBatches == 0) {
			const double offset = track.interval * track.emittedBatches;
			const double eventTime = track.delay + offset;
			if (eventTime > endTime || (track.duration >= 0.0 && track.emittedBatches > 0 && offset > track.duration)) {
				break;
			}

			track.emitter.Update(static_cast<float>(eventTime - currentTime), fields_);
			track.emitter.Emit(track.count);
			currentTime = eventTime;
			++track.emittedBatches;
		}

		track.emitter.Update(static_cast<float>(endTime - currentTime), fields_);
	}

	effectTimer_ = endTime;
}

void ParticleEffect::Draw() {
	for (Track& track : tracks_) {
		if (!track.emitter.GetParticles().empty()) {
			if (isBillboard_) {
				DrawParticleEmitter(track.emitter, position_);
			} else {
				DrawParticleEmitter(track.emitter);
			}
		}
	}
}

void ParticleEffect::Stop() {
	tracks_.clear();
	fields_.clear();
}

bool ParticleEffect::IsFinished() const {
	for (const Track& track : tracks_) {
		if (!track.emitter.GetParticles().empty() || track.emittedBatches == 0) {
			return false;
		}

		if (track.interval > 0.0 &&
			(track.duration < 0.0 || track.interval * track.emittedBatches <= track.duration)) {
			return false;
		}
	}

	return true;
}

size_t ParticleEffect::GetParticleCount() const {
	size_t count = 0;
	for (const Track& track : tracks_) {
		count += track.emitter.GetParticles().size();
	}

	return count;
}

} // namespace NemoEngine
