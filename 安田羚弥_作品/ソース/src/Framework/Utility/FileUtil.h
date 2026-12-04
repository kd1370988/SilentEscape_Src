#pragma once

// ==========================
// Includes
// ==========================
#include <Shlwapi.h>

// ==========================
// Linker
// ==========================
#pragma comment(lib,"Shlwapi.lib")

namespace Engine::Util
{
	bool SearchFilePathA(const char* filename, std::string& result);

	bool SearchFilePathW(const wchar_t* filename, std::wstring& result);

	std::string RemoveDirectoryPathA(const std::string& path);

	std::wstring RemoveDirectoryPathW(const std::wstring& path);

	std::string GetDirectoryPathA(const char* filePath);

	std::wstring GetDirectoryPathW(const wchar_t* filePath);

	std::string Normalize(const std::string& path);

	inline std::wstring ToWString(const std::string& str)
	{
		int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
		std::wstring result(size, 0);
		MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, result.data(), size);
		return result;
	}

	inline std::string ToString(const std::wstring& wstr)
	{
		int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
		std::string result(size, 0);
		WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, result.data(), size, nullptr, nullptr);
		return result;
	}

#if defined(UNICODE) || defined(_UNICODE)
	inline bool SearchFilePath(const wchar_t* filename, std::wstring& result)
	{
		return SearchFilePathW(filename, result);
	}

	inline std::wstring RemoveDirectoryPath(const std::wstring& path)
	{
		return RemoveDirectoryPathW(path);
	}

	inline std::wstring GetDirectoryPath(const wchar_t* filePath)
	{
		return GetDirectoryPathW(filePath);
	}
#else
	inline bool SearchFilePath(const char* filename, std::string& result)
	{
		return SearchFilePathA(filename, result);
	}

	inline std::string RemoveDirectoryPath(const std::string& path)
	{
		return RemoveDirectoryPathA(path);
	}

	inline std::string GetDirectoryPath(const char* filePath)
	{
		return GetDirectoryPathA(filePath);
	}
#endif
}