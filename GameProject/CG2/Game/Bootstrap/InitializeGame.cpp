#include "InitializeGame.h"
#include <NemoEngine/NemoEngine.h>
#include <unordered_map>

using namespace NemoEngine;

namespace {
std::unordered_map<std::string, Sound> soundCache;

}

void InitializeGame() {
	GetGlobalVariables()->LoadFiles();
}


const Sound& LoadGameSound(const std::string& filePath) {
	const auto found = soundCache.find(filePath);
	if (found != soundCache.end()) {
		return found->second;
	}

	return soundCache.emplace(filePath, SoundLoad(filePath)).first->second;
}
