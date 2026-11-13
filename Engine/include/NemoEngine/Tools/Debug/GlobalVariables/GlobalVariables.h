#pragma once
#include <NemoEngine/Math/Math.h>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <cassert>
#include <optional>
#include <type_traits>

namespace NemoEngine {

class GlobalVariables {
public:
	static GlobalVariables* GetInstance();

	// 正式なグループ作成API。登録前に呼ぶ。
	void CreateGroup(const std::string& groupName);
	// 既存コードとの互換用。新規コードでは CreateGroup を使う。
	void CreatGroup(const std::string& groupName);

	void Update();

	void SaveFile(const std::string& groupName);
	void LoadFiles();
	void LoadFile(const std::string& groupName);
	void SetDirectoryPath(const std::string& directoryPath) { directoryPath_ = directoryPath; }

private:

	GlobalVariables() = default;
	~GlobalVariables() = default;
	GlobalVariables(const GlobalVariables&) = delete;
	GlobalVariables& operator=(const GlobalVariables&) = delete;

	using Item = std::variant<int32_t, float, Vector3>;

	using Group = std::map<std::string, Item>;

	std::map<std::string, Group> datas_;

	std::string directoryPath_ = "Resources/GlobalVariables/";

	template<class T>
	static constexpr bool IsSupportedItemType =
		std::is_same_v<T, int32_t> ||
		std::is_same_v<T, float> ||
		std::is_same_v<T, Vector3>;

public:
	template<class T>
	void AddItem(const std::string& groupName, const std::string& key, const T& value) {
		static_assert(IsSupportedItemType<T>, "GlobalVariables supports int32_t, float, and Vector3 only.");
		Group& group = datas_[groupName];

		if (!group.contains(key)) {
			group[key] = value;
			return;
		}

		// JSON の型がコードと違う場合、壊れた値を使わず既定値へ戻す。
		if (!std::holds_alternative<T>(group.at(key))) {
			group[key] = value;
		}
	}


	template<class T>
	void SetValue(const std::string& groupName, const std::string& key, const T& value) {
		static_assert(IsSupportedItemType<T>, "GlobalVariables supports int32_t, float, and Vector3 only.");
		Group& group = datas_[groupName];
		group[key] = value;
	}

	// 値が存在し、かつ期待した型のときだけ返す安全な取得API。
	template<class T>
	std::optional<T> TryGetValue(const std::string& groupName, const std::string& key) const {
		static_assert(IsSupportedItemType<T>, "GlobalVariables supports int32_t, float, and Vector3 only.");
		const auto groupIt = datas_.find(groupName);
		if (groupIt == datas_.end()) {
			return std::nullopt;
		}

		const auto itemIt = groupIt->second.find(key);
		if (itemIt == groupIt->second.end()) {
			return std::nullopt;
		}

		const T* value = std::get_if<T>(&itemIt->second);
		return value ? std::optional<T>(*value) : std::nullopt;
	}

	// RegisterGlobalVariables / ApplyGlobalVariables の Apply 側で使う。
	// 失敗時は target を変更しないため、コード側の既定値を安全に保てる。
	template<class T>
	bool ApplyValue(const std::string& groupName, const std::string& key, T& target) const {
		const std::optional<T> value = TryGetValue<T>(groupName, key);
		if (!value) {
			return false;
		}
		target = *value;
		return true;
	}

	template<class T>
	T GetValue(const std::string& groupName, const std::string& key) const {
		const std::optional<T> value = TryGetValue<T>(groupName, key);
		assert(value && "GlobalVariables key is missing or has a different type.");
		return value.value_or(T{});
	}


};


} // namespace NemoEngine
