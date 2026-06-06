#pragma once
#include <cstdint>

//長期的には破綻するかもだが、一旦enumで管理
enum class PSOType : uint32_t {
	Opaque,
	Transparent,
	Line,
	SpiralTunnel,
	//カウント用,用途外の使用禁止
	Count
};