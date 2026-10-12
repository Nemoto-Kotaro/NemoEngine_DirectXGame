#pragma once
#include <string>
#include <unordered_map>
#include <NemoEngine/Core/Logger/Logger.h>
#include <any>
#include <cassert>

namespace NemoEngine {

class Blackboard {
public:
	// 要素をセット
	template<typename T>
	void SetValue(const std::string& key, const T& value) {
		data_[key] = value;
	}

	// 要素を取得
	template<typename T>
	T GetValue(const std::string& key) const {
		auto it = data_.find(key);
		if (it != data_.end()) {
			return std::any_cast<T>(it->second);
		}

		Logger::Log("Blackboard key not found");
		return T{};
	}

	// キーがあるかチェック
	bool HasKey(const std::string& key) const {
		return data_.find(key) != data_.end();
	}

private:
	std::unordered_map<std::string, std::any> data_;

};

} // namespace NemoEngine