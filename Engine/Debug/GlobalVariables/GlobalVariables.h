#pragma once
#include "Engine/Math/Math.h"
#include <map>
#include <string>
#include <variant>
#include <cassert>

namespace NemoEngine {

class GlobalVariables {
public:
	static GlobalVariables* GetInstance();
	void CreatGroup(const std::string& groupName);

	void Update();

	void SaveFile(const std::string& groupName);
	void LoadFiles();
	void LoadFile(const std::string& groupName);

private:

	GlobalVariables() = default;
	~GlobalVariables() = default;
	GlobalVariables(const GlobalVariables&) = delete;
	GlobalVariables& operator=(const GlobalVariables&) = delete;

	using Item = std::variant<int32_t, float, Vector3>;

	using Group = std::map<std::string, Item>;

	std::map<std::string, Group> datas_;

	const std::string kDirectoryPath = "resources/GlobalVariables/";

public:
	template<class T>
	void AddItem(const std::string& groupName, const std::string& key, const T& value) {
		Group& group = datas_[groupName];

		if (!group.contains(key)) {
			SetValue(groupName, key, value);
		}
	}


	template<class T>
	void SetValue(const std::string& groupName, const std::string& key, const T& value) {
		Group& group = datas_[groupName];
		group[key] = value;
	}


	template<class T>
	T GetValue(const std::string& groupName, const std::string& key) const {
		assert(datas_.contains(groupName));
		const Group& group = datas_.at(groupName);

		assert(group.contains(key));
		return std::get<T>(group.at(key));
	}


};


} // namespace NemoEngine