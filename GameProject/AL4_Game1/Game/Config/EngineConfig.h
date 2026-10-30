#pragma once

#include <NemoEngine/Core/EngineSetting/EngineSetting.h>

inline NemoEngine::EngineSettings CreateEngineSettings() {
	return {
		.resolution = { 1280, 720 }, // ゲーム内の描画解像度
		.windowSize = { 1280, 720 }, // ウィンドウのクライアント領域のサイズ
		.isFullscreen = false,
		.windowTitle = L"LE2A_21_ネモト_コタロウ_Cube",
		.swapChainBufferCount = 2,
	};
}
