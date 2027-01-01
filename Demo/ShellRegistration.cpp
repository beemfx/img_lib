// (c) Beem Media. All rights reserved.

#include "ShellRegistration.h"

#include <windows.h>
#include <shlobj.h>

#include <string>

// Everything is written under HKEY_CURRENT_USER, so no elevation is needed.
// Windows doesn't allow a program to make itself the default for a file type, so
// that is left to the user.

namespace
{
	constexpr const wchar_t* PROG_ID = L"ImgView.Image";
	const std::wstring CLASSES = L"Software\\Classes\\";

	std::wstring GetExePath()
	{
		wchar_t path[MAX_PATH] = {};
		GetModuleFileNameW(nullptr, path, MAX_PATH);
		return path;
	}

	std::wstring GetOpenCommand()
	{
		return L"\"" + GetExePath() + L"\" \"%1\"";
	}

	std::wstring ProgIdKey()
	{
		return CLASSES + PROG_ID;
	}

	std::wstring OpenWithKey(const wchar_t* extension)
	{
		return CLASSES + extension + L"\\OpenWithProgids";
	}

	std::wstring VerbKey(const wchar_t* extension)
	{
		return CLASSES + L"SystemFileAssociations\\" + extension + L"\\shell\\ImgView";
	}

	bool SetString(const std::wstring& key, const wchar_t* name, const std::wstring& value)
	{
		const DWORD size = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
		return RegSetKeyValueW(HKEY_CURRENT_USER, key.c_str(), name, REG_SZ, value.c_str(), size) == ERROR_SUCCESS;
	}

	// Removes a key, but only if nothing else is using it.
	void DeleteKeyIfEmpty(const std::wstring& key)
	{
		HKEY handle = nullptr;
		if (RegOpenKeyExW(HKEY_CURRENT_USER, key.c_str(), 0, KEY_QUERY_VALUE, &handle) != ERROR_SUCCESS)
			return;

		DWORD subKeys = 0, values = 0;
		const LSTATUS result = RegQueryInfoKeyW(handle, nullptr, nullptr, nullptr, &subKeys, nullptr, nullptr, &values, nullptr, nullptr, nullptr, nullptr);
		RegCloseKey(handle);

		if (result == ERROR_SUCCESS && subKeys == 0 && values == 0)
			RegDeleteKeyW(HKEY_CURRENT_USER, key.c_str());
	}
}

bool ShellRegistration::IsRegistered()
{
	wchar_t command[MAX_PATH + 16] = {};
	DWORD size = sizeof(command);
	const std::wstring key = ProgIdKey() + L"\\shell\\open\\command";
	if (RegGetValueW(HKEY_CURRENT_USER, key.c_str(), nullptr, RRF_RT_REG_SZ, nullptr, command, &size) != ERROR_SUCCESS)
		return false;

	return _wcsicmp(GetOpenCommand().c_str(), command) == 0;
}

bool ShellRegistration::Register()
{
	const std::wstring command = GetOpenCommand();

	bool ok = SetString(ProgIdKey(), nullptr, L"ImgView Image");
	ok &= SetString(ProgIdKey() + L"\\DefaultIcon", nullptr, GetExePath() + L",0");
	ok &= SetString(ProgIdKey() + L"\\shell\\open\\command", nullptr, command);

	for (const wchar_t* extension : EXTENSIONS)
	{
		ok &= RegSetKeyValueW(HKEY_CURRENT_USER, OpenWithKey(extension).c_str(), PROG_ID, REG_NONE, nullptr, 0) == ERROR_SUCCESS;
		ok &= SetString(VerbKey(extension), nullptr, L"Open with ImgView");
		ok &= SetString(VerbKey(extension), L"Icon", GetExePath());
		ok &= SetString(VerbKey(extension) + L"\\command", nullptr, command);
	}

	SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
	return ok;
}

void ShellRegistration::Unregister()
{
	RegDeleteTreeW(HKEY_CURRENT_USER, ProgIdKey().c_str());

	for (const wchar_t* extension : EXTENSIONS)
	{
		RegDeleteKeyValueW(HKEY_CURRENT_USER, OpenWithKey(extension).c_str(), PROG_ID);
		DeleteKeyIfEmpty(OpenWithKey(extension));
		DeleteKeyIfEmpty(CLASSES + extension);

		RegDeleteTreeW(HKEY_CURRENT_USER, VerbKey(extension).c_str());
		const std::wstring parent = CLASSES + L"SystemFileAssociations\\" + extension;
		DeleteKeyIfEmpty(parent + L"\\shell");
		DeleteKeyIfEmpty(parent);
	}

	SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
}
