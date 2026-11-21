#include "bdefs.h"
#include "dedit.h"
#include "FileUtils.h"
#include <io.h>
#include <direct.h>


namespace
{
	// Resolve existing components with Windows handles. For a new destination,
	// resolve its nearest existing ancestor and append the missing components.
	bool ResolveWritePath(const CString& path, CString& result)
	{
		HANDLE handle = CreateFileA(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
		if (handle != INVALID_HANDLE_VALUE)
		{
			char finalPath[MAX_PATH + 8];
			DWORD length = GetFinalPathNameByHandleA(handle, finalPath, _countof(finalPath), FILE_NAME_NORMALIZED);
			CloseHandle(handle);
			if (!length || length >= _countof(finalPath))
				return false;
			result = finalPath;
			result.TrimRight('\\');
			return true;
		}

		DWORD error = GetLastError();
		if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
			return false;

		// An existing but dangling reparse point must not be treated as a new file.
		if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES || path.GetLength() <= 3)
			return false;

		int slash = path.ReverseFind('\\');
		CString parent = path.Left(slash == 2 ? 3 : slash);
		if (!ResolveWritePath(parent, result))
			return false;
		result += path.Mid(slash);
		return true;
	}

	bool GetAbsoluteWritePath(const char* path, CString& absolute)
	{
		char fullPath[MAX_PATH];
		if (!path || !*path)
			return false;
		DWORD length = GetFullPathNameA(path, _countof(fullPath), fullPath, NULL);
		if (!length || length >= _countof(fullPath) || length < 3 ||
			fullPath[1] != ':' || fullPath[2] != '\\')
			return false;

		absolute = fullPath;
		if (absolute.FindOneOf("*?") >= 0 || absolute.Find(':', 2) >= 0)
			return false;
		while (absolute.GetLength() > 3 && absolute.Right(1) == "\\")
			absolute.Truncate(absolute.GetLength() - 1);
		return true;
	}

	bool IsUnderWriteRoot(const CString& path, const CString& root)
	{
		int length = root.GetLength();
		return path.Left(length).CompareNoCase(root) == 0 &&
			(path.GetLength() == length || path[length] == '\\');
	}

	bool CheckWriteRoot(const char* root, const CString& path, const CString& parent)
	{
		CString absolute, resolved;
		return GetAbsoluteWritePath(root, absolute) && ResolveWritePath(absolute, resolved) &&
			!IsUnderWriteRoot(path, resolved) && !IsUnderWriteRoot(parent, resolved);
	}
}

bool CFileUtils::CanWrite(const char* path, bool showMessage, const char* extraProtectedRoot)
{
	static const char* const names[] = {
		"ProtectedSamplesRoot", "ProtectedSdkRoot", "ProtectedAssetsRoot",
		"ProtectedFomrWorldsRoot", "ProtectedSdkWorldsRoot"
	};
	static const char* const defaults[] = {
		"C:\\FoM-RE\\fomr\\samples",
		"C:\\FoM-RE\\fom_tools_sdk",
		"C:\\FoM-RE\\fomr\\lithedit\\run\\assets",
		"C:\\FoM-RE\\fomr\\lithedit\\dedit_project\\Worlds\\fomr",
		"C:\\FoM-RE\\fomr\\lithedit\\dedit_project\\Worlds\\sdk"
	};
	static const char registryKey[] = "Software\\LithTech Inc.\\Jupiter\\DEdit";

	CString absolute, resolved, parent;
	bool allowed = GetAbsoluteWritePath(path, absolute) && ResolveWritePath(absolute, resolved);
	if (allowed)
	{
		int slash = absolute.ReverseFind('\\');
		allowed = ResolveWritePath(absolute.Left(slash == 2 ? 3 : slash), parent);
	}

	for (size_t i = 0; allowed && i < _countof(names); ++i)
	{
		char configured[MAX_PATH];
		unsigned long size = sizeof(configured);
		LSTATUS status = RegGetValueA(HKEY_CURRENT_USER, registryKey, names[i],
			RRF_RT_REG_SZ, NULL, configured, &size);
		allowed = CheckWriteRoot(defaults[i], resolved, parent) &&
			(status == ERROR_FILE_NOT_FOUND ||
				(status == ERROR_SUCCESS && CheckWriteRoot(configured, resolved, parent)));
	}

	if (allowed && extraProtectedRoot)
		allowed = CheckWriteRoot(extraProtectedRoot, resolved, parent);

	if (!allowed && showMessage)
	{
		CString message;
		message.Format("DEdit blocked a write to a protected or unresolved path:\n%s", path ? path : "");
		AfxMessageBox(message, MB_OK | MB_ICONWARNING);
	}
	return allowed;
}

//determines if the specified file exists, returns true if it does
bool CFileUtils::DoesFileExist(const char* pszFile)
{
	//see if we can open it
	CFile TestOpen;
	if(TestOpen.Open(pszFile, CFile::modeRead))
	{
		TestOpen.Close();
		return true;
	}

	return false;
}


//gets the extension of a file (without the .)
CString CFileUtils::GetExtension(const char* pszFile)
{
	CString sDir(pszFile);

	int nPos = sDir.ReverseFind('.');

	if(nPos != -1)
	{
		//found a match
		return sDir.Mid(nPos + 1);
	}

	//no match
	sDir = "";
	return sDir;
}

//ensures that the filename is valid (handles slash conversion, etc)
void CFileUtils::EnsureValidFileName(CString& sFile)
{
	sFile.Replace('/', '\\');
}

//This function will recurse through all subdirectories of the specified directory
//and build a list of all level files (files that are LT* with a DirTypeWorld in
//the directory). It will add them onto the specified array
void CFileUtils::GetAllWorldFiles(const char* pszStartDir, CMoArray<CString>& LevelList)
{
	//setup the root directory string
	CString sRootDir(pszStartDir);
	EnsureValidFileName(sRootDir);
	sRootDir.TrimRight("\\");
	sRootDir += '\\';

	//keep track of the number of levels modified
	uint32 nNumModified = 0;

	//see if this directory contains files we want to update
	bool bCheckFiles =	DoesFileExist(sRootDir + "DirTypeWorlds") ||
						DoesFileExist(sRootDir + "DirTypePrefabs");

	CString sSearch = sRootDir + "*";

	//get the file list
	_finddata_t FileData;

	long SearchHandle = _findfirst(sSearch, &FileData);

	if(SearchHandle != -1)
	{
		do
		{
			//see if this file is a directory
			if(FileData.attrib & _A_SUBDIR)
			{
				//make sure that this isn't the . or .. directories
				if( (strcmp(FileData.name, ".") != 0) &&
					(strcmp(FileData.name, "..") != 0))
				{
					//we need to recurse
					GetAllWorldFiles(sRootDir + FileData.name, LevelList);
				}
			}
			else if(bCheckFiles)
			{
				//see if this file is a level
				CString sFile(FileData.name);
				CString sExtension = GetExtension(sFile);

				if(	(sExtension.CompareNoCase("lta") == 0) ||
					(sExtension.CompareNoCase("ltc") == 0) ||
					(sExtension.CompareNoCase("tbw") == 0))
				{
					LevelList.Add(sRootDir + sFile);
				}
			}
		}
		while(_findnext(SearchHandle, &FileData) != -1);
	}
}

//This function will recurse through all subdirectories of the specified directory
//and build a list of all texture files (files that are DTX). It will add them onto 
//the specified array
void CFileUtils::GetAllTextureFiles(const char* pszStartDir, CMoArray<CString>& TextureList)
{
	//setup the root directory string
	CString sRootDir(pszStartDir);
	EnsureValidFileName(sRootDir);
	sRootDir.TrimRight("\\");
	sRootDir += '\\';

	//keep track of the number of levels modified
	uint32 nNumModified = 0;

	CString sSearch = sRootDir + "*";

	//get the file list
	_finddata_t FileData;

	long SearchHandle = _findfirst(sSearch, &FileData);

	if(SearchHandle != -1)
	{
		do
		{
			//see if this file is a directory
			if(FileData.attrib & _A_SUBDIR)
			{
				//make sure that this isn't the . or .. directories
				if( (strcmp(FileData.name, ".") != 0) &&
					(strcmp(FileData.name, "..") != 0))
				{
					//we need to recurse
					GetAllTextureFiles(sRootDir + FileData.name, TextureList);
				}
			}
			else
			{
				//see if this file is a level
				CString sFile(FileData.name);
				CString sExtension = GetExtension(sFile);

				if(	sExtension.CompareNoCase("dtx") == 0)
				{
					TextureList.Add(sRootDir + sFile);
				}
			}
		}
		while(_findnext(SearchHandle, &FileData) != -1);
	}
}


