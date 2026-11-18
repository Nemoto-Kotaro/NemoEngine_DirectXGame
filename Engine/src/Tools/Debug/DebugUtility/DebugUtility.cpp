#include <NemoEngine/Tools/Debug/DebugUtility/DebugUtility.h>
#include <cassert>
#include <string>
#include <strsafe.h>
#pragma comment(lib, "Dbghelp.lib")

#include <NemoEngine/Core/Logger/Logger.h>
#include <NemoEngine/NemoEngine.h>
#include <cmath>
#include <numbers>



namespace NemoEngine {

void DrawWireCircle(const Transform& transform, float radius, const Vector4& color) {
	constexpr int segments = 32;
	const auto point = [&](int segment) {
		const float angle = 2.0f * std::numbers::pi_v<float> * segment / segments;
		const Vector3 local{ radius * std::cos(angle), 0, radius * std::sin(angle) };
		return transform.translate + QuaternionMath::RotateVector(transform.rotation, transform.scale * local);
	};
	for (int i = 0; i < segments; ++i) {
		DrawLine(point(i), point(i + 1), color);
	}
}

void DrawWireCone(const Transform& transform, float radius, float height, const Vector4& color) {
	Transform base = transform;
	base.translate += QuaternionMath::RotateVector(transform.rotation, transform.scale * Vector3{ 0, height, 0 });
	DrawWireCircle(base, radius, color);
	for (const Vector3& point : {Vector3{ radius, 0, 0 }, Vector3{ -radius, 0, 0 },
		Vector3{ 0, 0, radius }, Vector3{ 0, 0, -radius }}) {
		DrawLine(transform.translate, base.translate + QuaternionMath::RotateVector(base.rotation, base.scale * point), color);
	}
}

void DrawWireSphere(const Transform& transform, float radius, const Vector4& color) {
	for (const Vector3& euler : { Vector3{}, Vector3{ std::numbers::pi_v<float> / 2, 0, 0 },
		Vector3{ 0, 0, std::numbers::pi_v<float> / 2 } }) {
		Transform ring = transform;
		ring.rotation = transform.rotation * QuaternionMath::FromEuler(euler);
		DrawWireCircle(ring, radius, color);
	}
}

LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception) {
	SYSTEMTIME time;
	GetLocalTime(&time);
	wchar_t filePath[MAX_PATH] = { 0 };
	CreateDirectory(L"./Dumps", nullptr);
	StringCchPrintfW(filePath, MAX_PATH, L"./Dumps/%04d-%02d%02d-%02d%02d.dmp", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
	HANDLE dumpFileHandle = CreateFile(filePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);

	DWORD processId = GetCurrentProcessId();
	DWORD threadId = GetCurrentThreadId();

	MINIDUMP_EXCEPTION_INFORMATION minidumpInformation{ 0 };
	minidumpInformation.ThreadId = threadId;
	minidumpInformation.ExceptionPointers = exception;
	minidumpInformation.ClientPointers = TRUE;
	MiniDumpWriteDump(GetCurrentProcess(), processId, dumpFileHandle, MiniDumpNormal, &minidumpInformation, nullptr, nullptr);
	CloseHandle(dumpFileHandle);

	return EXCEPTION_EXECUTE_HANDLER;
}

} // namespace NemoEngine
