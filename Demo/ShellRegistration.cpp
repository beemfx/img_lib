// ShellRegistration.cpp - Adds TexView3 to Explorer for the current user.
//
// Everything is written under HKEY_CURRENT_USER, so no elevation is needed.
// Windows doesn't allow a program to make itself the default for a file type,
// so that is left to the user.
#include "stdafx.h"
#include <shlobj.h>
#include "ShellRegistration.h"

namespace
{
	const LPCTSTR EXTENSIONS[] = { _T(".tga"), _T(".bmp"), _T(".jpg"), _T(".png"), _T(".gif") };
	const LPCTSTR PROG_ID = _T("TexView3.Image");
	const LPCTSTR CLASSES = _T("Software\\Classes\\");

	CString GetExePath()
	{
		TCHAR szPath[MAX_PATH] = { 0 };
		GetModuleFileName(NULL, szPath, MAX_PATH);
		return szPath;
	}

	CString GetOpenCommand()
	{
		CString Command;
		Command.Format(_T("\"%s\" \"%%1\""), (LPCTSTR)GetExePath());
		return Command;
	}

	CString ProgIdKey()
	{
		return CString(CLASSES) + PROG_ID;
	}

	CString OpenWithKey(LPCTSTR szExt)
	{
		return CString(CLASSES) + szExt + _T("\\OpenWithProgids");
	}

	CString VerbKey(LPCTSTR szExt)
	{
		return CString(CLASSES) + _T("SystemFileAssociations\\") + szExt + _T("\\shell\\TexView3");
	}

	bool SetString(const CString& Key, LPCTSTR szValueName, const CString& Value)
	{
		const DWORD nSize = (Value.GetLength() + 1) * sizeof(TCHAR);
		return RegSetKeyValue(HKEY_CURRENT_USER, Key, szValueName, REG_SZ, (LPCTSTR)Value, nSize) == ERROR_SUCCESS;
	}

	// Removes a key, but only if nothing else is using it.
	void DeleteKeyIfEmpty(const CString& Key)
	{
		HKEY hKey = NULL;
		if (RegOpenKeyEx(HKEY_CURRENT_USER, Key, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS)
			return;

		DWORD nSubKeys = 0, nValues = 0;
		const LSTATUS Result = RegQueryInfoKey(hKey, NULL, NULL, NULL, &nSubKeys, NULL, NULL, &nValues, NULL, NULL, NULL, NULL);
		RegCloseKey(hKey);

		if (Result == ERROR_SUCCESS && nSubKeys == 0 && nValues == 0)
			RegDeleteKey(HKEY_CURRENT_USER, Key);
	}
}

bool ShellRegistration::IsRegistered()
{
	TCHAR szCommand[MAX_PATH + 16] = { 0 };
	DWORD nSize = sizeof(szCommand);
	const CString Key = ProgIdKey() + _T("\\shell\\open\\command");
	if (RegGetValue(HKEY_CURRENT_USER, Key, NULL, RRF_RT_REG_SZ, NULL, szCommand, &nSize) != ERROR_SUCCESS)
		return false;

	return GetOpenCommand().CompareNoCase(szCommand) == 0;
}

bool ShellRegistration::Register()
{
	const CString Command = GetOpenCommand();

	bool bOk = SetString(ProgIdKey(), NULL, _T("TexView3 Image"));
	bOk &= SetString(ProgIdKey() + _T("\\DefaultIcon"), NULL, GetExePath() + _T(",1"));
	bOk &= SetString(ProgIdKey() + _T("\\shell\\open\\command"), NULL, Command);

	for (LPCTSTR szExt : EXTENSIONS)
	{
		bOk &= RegSetKeyValue(HKEY_CURRENT_USER, OpenWithKey(szExt), PROG_ID, REG_NONE, NULL, 0) == ERROR_SUCCESS;
		bOk &= SetString(VerbKey(szExt), NULL, _T("Open with TexView3"));
		bOk &= SetString(VerbKey(szExt), _T("Icon"), GetExePath());
		bOk &= SetString(VerbKey(szExt) + _T("\\command"), NULL, Command);
	}

	SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
	return bOk;
}

void ShellRegistration::Unregister()
{
	RegDeleteTree(HKEY_CURRENT_USER, ProgIdKey());

	for (LPCTSTR szExt : EXTENSIONS)
	{
		RegDeleteKeyValue(HKEY_CURRENT_USER, OpenWithKey(szExt), PROG_ID);
		DeleteKeyIfEmpty(OpenWithKey(szExt));
		DeleteKeyIfEmpty(CString(CLASSES) + szExt);

		RegDeleteTree(HKEY_CURRENT_USER, VerbKey(szExt));
		const CString Parent = CString(CLASSES) + _T("SystemFileAssociations\\") + szExt;
		DeleteKeyIfEmpty(Parent + _T("\\shell"));
		DeleteKeyIfEmpty(Parent);
	}

	SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
}
