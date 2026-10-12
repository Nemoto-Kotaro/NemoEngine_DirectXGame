#pragma once
#include <memory>
#include <string>


namespace NemoEngine {
	class BaseScene;

	class AbstractSceneFactory {
	public:
		virtual ~AbstractSceneFactory() = default;

		virtual std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) = 0;
	};
}