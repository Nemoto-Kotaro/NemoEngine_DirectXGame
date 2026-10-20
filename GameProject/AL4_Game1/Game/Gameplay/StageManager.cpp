#include "StageManager.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <stdexcept>

void StageManager::SetCurrentStageIndex(int32_t index) {
	if (index < 0 || index >= static_cast<int32_t>(stageDatas_.size())) { throw std::out_of_range("Invalid stage index"); }
	currentStageIndex_ = index;
}

const StageData& StageManager::GetStageData(int32_t index) const {
	if (index < 0 || index >= static_cast<int32_t>(stageDatas_.size())) { throw std::out_of_range("Invalid stage index"); }
	return stageDatas_[index];
}

void StageManager::SetCurrentStageIndexByName(const std::string& name) {
	for (size_t i = 0; i < stageDatas_.size(); i++) {
		if (stageDatas_[i].name == name) {
			currentStageIndex_ = static_cast<int32_t>(i);
			return;
		}
	}

	throw std::runtime_error("Unknown stage: " + name);
}

void StageManager::StageLoadCSV() {
	const std::string filePath = "resources/stageDatas.csv";
	std::ifstream file;
	file.open(filePath);
	if (!file.is_open()) { throw std::runtime_error("Cannot open stage list: " + filePath); }
	stageDatas_.clear();

	std::stringstream stageCSV;
	stageCSV << file.rdbuf();
	file.close();

	std::string line;

	while (getline(stageCSV, line)) {
		if (line.empty()) { continue; }
		std::istringstream lineStream(line);

		StageData stageData;

		std::string word;
		std::getline(lineStream, word, ',');

		stageData.name = word;

		std::getline(lineStream, word, ',');
		stageData.timeLimit = std::stoi(word);

		stageDatas_.push_back(stageData);
	}
	if (stageDatas_.empty()) { throw std::runtime_error("Stage list is empty"); }
}
