#include "InitializeGame.h"
#include "Engine/NemoEngine.h"
#include <unordered_map>

using namespace NemoEngine;

namespace {

std::unordered_map<std::string, Model> modelCache;
std::unordered_map<std::string, Sound> soundCache;

}

void InitializeGame() {
	GetGlobalVariables()->LoadFiles();
}

const Model& LoadGameModel(const std::string& filePath) {
	const auto found = modelCache.find(filePath);
	if (found != modelCache.end()) {
		return found->second;
	}

	return modelCache.emplace(filePath, ModelLoad(filePath)).first->second;
}

const Sound& LoadGameSound(const std::string& filePath) {
	const auto found = soundCache.find(filePath);
	if (found != soundCache.end()) {
		return found->second;
	}

	return soundCache.emplace(filePath, SoundLoad(filePath)).first->second;
}
