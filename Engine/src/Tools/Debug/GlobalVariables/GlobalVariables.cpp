#include <NemoEngine/Tools/Debug/GlobalVariables/GlobalVariables.h>
#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <json.hpp>
#include <sstream>
#include <format>
#include <imgui.h>
#include <NemoEngine/Core/Logger/Logger.h>

namespace NemoEngine {

using json = nlohmann::json;

GlobalVariables* GlobalVariables::GetInstance() {
	static GlobalVariables instance;
	return &instance;
}

void GlobalVariables::Update() {
#ifdef  USE_IMGUI


	if (!ImGui::Begin("Global Variables", nullptr, ImGuiWindowFlags_MenuBar)) {
		ImGui::End();
		return;
	}

	if (!ImGui::BeginMenuBar()) {
		ImGui::End();
		return;
	}

	for (std::map<std::string, Group>::iterator itGroup = datas_.begin(); itGroup != datas_.end(); ++itGroup) {
		const std::string& groupName = itGroup->first;
		Group& group = itGroup->second;

		if (!ImGui::BeginMenu(groupName.c_str())) {
			continue;
		}

		for (std::map<std::string, Item>::iterator itItem = group.begin(); itItem != group.end(); ++itItem) {
			const std::string& itemName = itItem->first;
			Item& item = itItem->second;

			if (std::holds_alternative<int32_t>(item)) {
				int32_t* ptr = std::get_if<int32_t>(&item);
				ImGui::DragInt(itemName.c_str(), ptr, 1.0f);
			}

			if (std::holds_alternative<float>(item)) {
				float* ptr = std::get_if<float>(&item);
				ImGui::DragFloat(itemName.c_str(), ptr, 0.01f);
			}

			if (std::holds_alternative<Vector3>(item)) {
				Vector3* ptr = std::get_if<Vector3>(&item);
				ImGui::DragFloat3(itemName.c_str(), reinterpret_cast<float*>(ptr), 0.01f);
			}
		}

		ImGui::Text("\n");

		if (ImGui::Button("Save")) {
			SaveFile(groupName);
			std::string message = std::format("{}.json saved.", groupName);
			MessageBoxA(nullptr, message.c_str(), "GlobalVariables", 0);
		}

		ImGui::EndMenu();
	}

	ImGui::EndMenuBar();
	ImGui::End();

#endif //  USE_IMGUI
}

void GlobalVariables::CreateGroup(const std::string& groupName) { datas_[groupName]; }

void GlobalVariables::CreatGroup(const std::string& groupName) { CreateGroup(groupName); }

void GlobalVariables::SaveFile(const std::string& groupName) {
	const std::map<std::string, Group>::iterator itGroup = datas_.find(groupName);
	if (itGroup == datas_.end()) {
		Logger::Log(std::format("GlobalVariables: group '{}' was not registered. Save skipped.\n", groupName));
		return;
	}

	json root;
	root = json::object();
	root[groupName] = json::object();
	for (std::map<std::string, Item>::const_iterator itItem = itGroup->second.begin(); itItem != itGroup->second.end(); ++itItem) {
		const std::string& itemName = itItem->first;
		const Item& item = itItem->second;

		if (std::holds_alternative<int32_t>(item)) {
			root[groupName][itemName] = std::get<int32_t>(item);
		} else if (std::holds_alternative<float>(item)) {
			root[groupName][itemName] = std::get<float>(item);
		} else if (std::holds_alternative<Vector3>(item)) {
			Vector3 value = std::get<Vector3>(item);
			root[groupName][itemName] = json::array({ value.x, value.y, value.z });
		}

	}

	std::error_code error;
	std::filesystem::create_directories(kDirectoryPath, error);
	if (error) {
		Logger::Log(std::format("GlobalVariables: failed to create '{}': {}\n", kDirectoryPath, error.message()));
		return;
	}

	const std::string filePath = kDirectoryPath + groupName + ".json";
	std::ofstream ofs(filePath);
	if (!ofs) {
		Logger::Log(std::format("GlobalVariables: failed to open '{}' for writing.\n", filePath));
		return;
	}

	ofs << std::setw(4) << root << std::endl;
}

void GlobalVariables::LoadFiles() {
	const std::filesystem::path dir(kDirectoryPath);
	std::error_code error;
	if (!std::filesystem::exists(dir, error) || error) {
		return;
	}

	std::filesystem::directory_iterator dirIt(dir, error);
	for (const std::filesystem::directory_entry& entry : dirIt) {
		if (error) {
			Logger::Log(std::format("GlobalVariables: failed while reading '{}': {}\n", kDirectoryPath, error.message()));
			return;
		}
		const std::filesystem::path& filePath = entry.path();

		std::string extension = filePath.extension().string();
		if (extension.compare(".json") != 0) {
			continue;
		}

		LoadFile(filePath.stem().string());
	}
}

void GlobalVariables::LoadFile(const std::string& groupName) {
	std::string filePath = kDirectoryPath + groupName + ".json";
	std::ifstream ifs(filePath);
	if (!ifs) {
		Logger::Log(std::format("GlobalVariables: failed to open '{}' for reading.\n", filePath));
		return;
	}

	const json root = json::parse(ifs, nullptr, false);
	if (root.is_discarded() || !root.is_object()) {
		Logger::Log(std::format("GlobalVariables: '{}' is not valid JSON. Defaults will be used.\n", filePath));
		return;
	}

	const json::const_iterator itGroup = root.find(groupName);
	if (itGroup == root.end() || !itGroup->is_object()) {
		Logger::Log(std::format("GlobalVariables: group '{}' is missing in '{}'. Defaults will be used.\n", groupName, filePath));
		return;
	}

	for (json::const_iterator itItem = itGroup->begin(); itItem != itGroup->end(); ++itItem) {
		const std::string& itemName = itItem.key();
		if (itItem->is_number_integer() && itItem->is_number()) {
			int32_t value = itItem->get<int32_t>();
			SetValue(groupName, itemName, value);
		} else if (itItem->is_number_float()) {
			float value = itItem->get<float>();
			SetValue(groupName, itemName, value);
		} else if (itItem->is_array() && itItem->size() == 3 &&
			itItem->at(0).is_number() && itItem->at(1).is_number() && itItem->at(2).is_number()) {
			Vector3 value = { itItem->at(0).get<float>(), itItem->at(1).get<float>(), itItem->at(2).get<float>() };
			SetValue(groupName, itemName, value);
		} else {
			Logger::Log(std::format("GlobalVariables: ignored unsupported value '{}.{}'.\n", groupName, itemName));
		}
	}
}



} // namespace NemoEngine
