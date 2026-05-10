
// DepedencyWalkDlg.cpp : implementation file
//

#include "pch.h"
#include "framework.h"
#include "DepedencyWalk.h"
#include "DepedencyWalkDlg.h"
#include "afxdialogex.h"
#include <windows.h>
#include <stdio.h>
#include <set>
#include <string.h>
#include <afxrich.h>   // CRichEditCtrl
#include <richedit.h>  // Windows Rich Edit definitions
#include <richedit.h>

#ifndef LOAD_LIBRARY_SEARCH_DEFAULT_DIRS
#define LOAD_LIBRARY_SEARCH_DEFAULT_DIRS 0x00001000
#endif

#ifndef LOAD_LIBRARY_SEARCH_USER_DIRS
#define LOAD_LIBRARY_SEARCH_USER_DIRS 0x400
#endif

/*
#ifndef tagCHANGEFILTERSTRUCT   // Check if the struct is already defined
typedef struct tagCHANGEFILTERSTRUCT
{
	DWORD cbSize;      // Size of the structure
	DWORD ExtStatus;   // Some status field
} CHANGEFILTERSTRUCT, *PCHANGEFILTERSTRUCT;

#endif  // End of the guard for struct definition
*/

#ifndef MSGFLT_ALLOW
#define MSGFLT_ALLOW 1
#endif

#ifndef MSGFLT_ADD
#define MSGFLT_ADD 1
#endif

#ifndef MSGFLT_REMOVE
#define MSGFLT_REMOVE 2
#endif

typedef BOOL(WINAPI* ChangeWindowMessageFilter_t)(UINT message, DWORD dwFlag);
typedef BOOL(WINAPI* ChangeWindowMessageFilterEx_t)(HWND hwnd, UINT message, DWORD action, CHANGEFILTERSTRUCT* pChangeFilterStruct);

void EnableDragElevate(HWND handle)
{
	ChangeWindowMessageFilterEx_t ChangeWindowMessageFilterEx = (ChangeWindowMessageFilterEx_t)GetProcAddress(GetModuleHandle("user32"), "ChangeWindowMessageFilterEx");
	if (ChangeWindowMessageFilterEx != NULL)
	{
		bool glob_ret_msgdrop = ChangeWindowMessageFilterEx(handle, WM_DROPFILES, MSGFLT_ALLOW, 0) != 0;
		bool glob_ret_cpydata = ChangeWindowMessageFilterEx(handle, WM_COPYDATA, MSGFLT_ALLOW, 0) != 0;
		bool glob_ret_49 = ChangeWindowMessageFilterEx(handle, 0x49, MSGFLT_ALLOW, 0) != 0;
	}
	else
	{
		ChangeWindowMessageFilter_t ChangeWindowMessageFilter = (ChangeWindowMessageFilter_t)GetProcAddress(GetModuleHandle("user32"), "ChangeWindowMessageFilter");
		if (ChangeWindowMessageFilter != NULL)
		{
			// Enable Drag and Drop for an Elevated MFC application on Windows
			ChangeWindowMessageFilter(0x0049, MSGFLT_ADD);
			ChangeWindowMessageFilter(WM_DROPFILES, MSGFLT_ADD);
		}
	}

}

typedef BOOL(WINAPI *LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);
bool FailedDetectProcessType = false;

bool IsWowProcess64Bit()
{
	BOOL bIsWow64 = FALSE;

	// Dynamically load IsWow64Process
	LPFN_ISWOW64PROCESS fnIsWow64Process = (LPFN_ISWOW64PROCESS)
		GetProcAddress(GetModuleHandle("kernel32"), "IsWow64Process");
	// The function is only available for Windows XP SP2 or newer
	if (fnIsWow64Process == NULL)
	{
		FailedDetectProcessType = true;
		return false;
	}
	else
	{
		if (!fnIsWow64Process(GetCurrentProcess(), &bIsWow64))
			return false;	// Error calling function
	}

	return bIsWow64;
}

//#define MSFTEDIT_CLASS _T("RichEdit50W")

//#pragma comment(lib,"msftedit.dll")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CDepedencyWalkDlg dialog


CDepedencyWalkDlg::CDepedencyWalkDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_DEPEDENCYWALK_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CDepedencyWalkDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CDepedencyWalkDlg, CDialogEx)
	ON_WM_DROPFILES()        // For handling file drops
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON1, &CDepedencyWalkDlg::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON2, &CDepedencyWalkDlg::OnBnClickedButton2)
	ON_WM_SIZE()
END_MESSAGE_MAP()

HWND hwndEdit;

HWND CreateRichEdit(HWND hwndOwner,        // Dialog box handle.
	int x, int y,          // Location.
	int width, int height, // Dimensions.
	HINSTANCE hinst)       // Application or DLL instance.
{
	LoadLibrary(TEXT("Msftedit.dll"));
	
	hwndEdit = CreateWindowExW(0, MSFTEDIT_CLASS, L"",
		ES_MULTILINE | ES_WANTRETURN | WS_VISIBLE | WS_CHILD | WS_BORDER | WS_TABSTOP |
		ES_AUTOVSCROLL | WS_VSCROLL | ES_AUTOVSCROLL,
		x, y, width, height,
		hwndOwner, NULL, hinst, NULL);

	// Disable word wrap for horizontal scroll
	::SendMessage(hwndEdit, EM_SETTARGETDEVICE, (WPARAM)NULL, (LPARAM)0);
	
	return hwndEdit;
}
bool Is64BitProcess = false;
// CDepedencyWalkDlg message handlers
BOOL CDepedencyWalkDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	CWnd *editbox1 = GetDlgItem(IDC_EDIT1);
	HWND handle1 = editbox1->m_hWnd;
	::DragAcceptFiles(handle1, false);   //tell it to accept files
	EnableDragElevate(handle1);

	Is64BitProcess = IsWowProcess64Bit();

	// Get the current window caption
	CString currentCaption;
	GetWindowText(currentCaption);  // This retrieves the current caption text

	if (Is64BitProcess)
		currentCaption += _T(" - 32 bits");	// Append your desired text
	else
		currentCaption += _T(" - 64 bits");	// Append your desired text

	// Set the updated caption back to the window
	SetWindowText(currentCaption);

	CreateRichEdit(this->m_hWnd, 100, 100, 400, 300, 0);

	// Increase the limit to 1 million characters
	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CDepedencyWalkDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}


void CDepedencyWalkDlg::OnDropFiles(HDROP hDropInfo)
{
	/*UINT fileCount = DragQueryFile(hDropInfo, 0xFFFFFFFF, NULL, 0); // Get number of files dropped
	for (UINT i = 0; i < fileCount; i++) {
		TCHAR filePath[MAX_PATH];
		DragQueryFile(hDropInfo, i, filePath, MAX_PATH);  // Get the path of each file
	//	m_editBox.SetWindowText(filePath);  // Place the file path in the text box
	}
	DragFinish(hDropInfo);  // Finish the drop operation
	*/

	// TODO: Add your message handler code here and/or call default
	UINT uFdx = 0;
	const UINT uFiles = DragQueryFile(hDropInfo, 0xFFFFFFFF, NULL, 0);
	TCHAR szFilePath[MAX_PATH + 2] = _T("");
	const UINT uFLen = DragQueryFile(hDropInfo, uFdx, szFilePath, MAX_PATH);
	CString temp;
	temp = szFilePath;
	temp.MakeLower();

	if (temp.Find(".exe", 0) != -1 || temp.Find(".dll", 0) != -1)
		GetDlgItem(IDC_EDIT1)->SetWindowText(szFilePath);

	SetForegroundWindow();

	// MUST be called for dialogs (not for main frames...) 
	DragFinish(hDropInfo);

	CDialog::OnDropFiles(hDropInfo);
}

//void CDepedencyWalkDlg::OnDragOver(UINT nFlags, CPoint point)
//{
	// We don't need any special action here, but you can customize it further if desired.
//	CDialogEx::OnMouseMove(nFlags, point);  // Call the base class to handle standard behavior
//}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CDepedencyWalkDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

std::set<std::string> VeryFatalErrorDlls;

bool hasBeenVeryFatalError(const std::string& dllName)
{
	return VeryFatalErrorDlls.find(dllName) != VeryFatalErrorDlls.end();
}

void markAsVeryFatalError(const std::string& dllName)
{
	VeryFatalErrorDlls.insert(dllName);
}

std::set<std::string> processedDlls;

bool hasBeenProcessed(const std::string& dllName)
{
	return processedDlls.find(dllName) != processedDlls.end();
}

void markAsProcessed(const std::string& dllName)
{
	processedDlls.insert(dllName);
}

DWORD RvaToOffset(DWORD rva, PIMAGE_NT_HEADERS64 nt)
{
	PIMAGE_SECTION_HEADER section = IMAGE_FIRST_SECTION(nt);

	for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, section++)
	{
		DWORD size = section->Misc.VirtualSize;
		if (rva >= section->VirtualAddress &&
			rva < section->VirtualAddress + size)
		{
			return rva - section->VirtualAddress + section->PointerToRawData;
		}
	}
	return 0;
}


DWORD RvaToOffset(DWORD rva, PIMAGE_NT_HEADERS32 nt)
{
	PIMAGE_SECTION_HEADER section = IMAGE_FIRST_SECTION(nt);

	for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, section++)
	{
		DWORD size = section->Misc.VirtualSize;
		if (rva >= section->VirtualAddress &&
			rva < section->VirtualAddress + size)
		{
			return rva - section->VirtualAddress + section->PointerToRawData;
		}
	}
	return 0;
}

std::string combinePaths(const std::string& dir, const std::string& filename)
{
	// Ensure there's a separator between the directory and file
	if (dir.back() == '\\' || dir.back() == '/') {
		return dir + filename;
	}
	else {
		return dir + "\\" + filename;  // Or use "/" for Unix-like systems
	}
}

bool CDepedencyWalkDlg::ContainsExportTable64(HMODULE hModule, int ordinal, char* fname)
{
	if (!hModule)
		return false;
	
	// DOS header
	PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
	if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
	{
		FreeLibrary(hModule);
		return false;
	}

	// NT headers (64-bit)
	PIMAGE_NT_HEADERS64 ntHeaders = (PIMAGE_NT_HEADERS64)((BYTE*)hModule + dosHeader->e_lfanew);
	if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
	{
		FreeLibrary(hModule);
		return false;
	}

	if (ntHeaders->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC)  // if PE32
		return ContainsExportTable32(hModule, ordinal, fname);

	// Export directory
	IMAGE_DATA_DIRECTORY exportDirData = ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
	if (exportDirData.Size == 0)
	{
		FreeLibrary(hModule);
		return false;
	}

	PIMAGE_EXPORT_DIRECTORY exportDir = (PIMAGE_EXPORT_DIRECTORY)((BYTE*)hModule + exportDirData.VirtualAddress);
	if (ordinal != -1)  // by ordinal
	{
		DWORD index = ordinal - exportDir->Base;
		if (index >= exportDir->NumberOfFunctions)
			return false; // Out of range
		else
			return true;
	}
	DWORD* nameRVAs = (DWORD*)((BYTE*)hModule + exportDir->AddressOfNames);
	//WORD* ordinals = (WORD*)((BYTE*)hModule + exportDir->AddressOfNameOrdinals);
	//DWORD* functions = (DWORD*)((BYTE*)hModule + exportDir->AddressOfFunctions);

//	char undecorated[1024]; // for demangled names

	for (DWORD i = 0; i < exportDir->NumberOfNames; i++)
	{
		char* lfuncName = (char*)hModule + nameRVAs[i];
		
		if (fname!=0&& fname[0]!=0&&_stricmp(fname, lfuncName) == 0) // case-insensitive match
			return true;

		//DWORD ordinal = (DWORD)ordinals[i] + exportDir->Base;
		//DWORD funcRVA = functions[ordinals[i]];

		// Try to demangle Visual C++ names
		//if (UnDecorateSymbolName(funcName, undecorated, sizeof(undecorated), UNDNAME_COMPLETE)) {
		//	std::cout << ordinal << "\t0x" << std::hex << funcRVA << "\t" << undecorated << "\n";
		//}
		//else {
		//	std::cout << ordinal << "\t0x" << std::hex << funcRVA << "\t" << funcName << "\n";
		//}
	}

	return false;
}

bool CDepedencyWalkDlg::ContainsExportTable32(HMODULE hModule, int ordinal, char* fname)
{	

	if (!hModule)
		return false;

	// DOS header
	PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
	if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
		return false;
	
	// NT headers (32-bit)
	PIMAGE_NT_HEADERS32 ntHeaders = (PIMAGE_NT_HEADERS32)((BYTE*)hModule + dosHeader->e_lfanew);
	if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
		return false;

	if (ntHeaders->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC)  // if PE64
		return ContainsExportTable64(hModule, ordinal, fname);
	
	// Export directory
	IMAGE_DATA_DIRECTORY exportDirData = ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
	if (exportDirData.Size == 0)
		return false;
	
	PIMAGE_EXPORT_DIRECTORY exportDir = (PIMAGE_EXPORT_DIRECTORY)((BYTE*)hModule + exportDirData.VirtualAddress);
	if (ordinal != -1)  // by ordinal
	{
		DWORD index = ordinal - exportDir->Base;
		if (index >= exportDir->NumberOfFunctions)
			return false; // Out of range
		else
			return true;
	}
	DWORD* nameRVAs = (DWORD*)((BYTE*)hModule + exportDir->AddressOfNames);
	//WORD* ordinals = (WORD*)((BYTE*)hModule + exportDir->AddressOfNameOrdinals);
	//DWORD* functions = (DWORD*)((BYTE*)hModule + exportDir->AddressOfFunctions);

	//	char undecorated[1024]; // for demangled names

	for (DWORD i = 0; i < exportDir->NumberOfNames; i++)
	{
		char* lfuncName = (char*)hModule + nameRVAs[i];

		if (fname != 0 && fname[0] != 0 && _stricmp(fname, lfuncName) == 0) // case-insensitive match
			return true;

		//DWORD ordinal = (DWORD)ordinals[i] + exportDir->Base;
		//DWORD funcRVA = functions[ordinals[i]];

		// Try to demangle Visual C++ names
		//if (UnDecorateSymbolName(funcName, undecorated, sizeof(undecorated), UNDNAME_COMPLETE)) {
		//	std::cout << ordinal << "\t0x" << std::hex << funcRVA << "\t" << undecorated << "\n";
		//}
		//else {
		//	std::cout << ordinal << "\t0x" << std::hex << funcRVA << "\t" << funcName << "\n";
		//}
	}

	return false;
}

struct ManualMappedDLL
{
	HMODULE baseAddress;
	bool IsPE64;
	PIMAGE_NT_HEADERS64 ntHeaders64;
	PIMAGE_NT_HEADERS ntHeaders32;
};

// Helper: Read entire file into memory
BYTE* ReadFileToMemory(const char* path, DWORD& fileSize)
{
	HANDLE hFile = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) return nullptr;

	fileSize = GetFileSize(hFile, nullptr);
	BYTE* buffer = new BYTE[fileSize];
	DWORD read = 0;
	if (!ReadFile(hFile, buffer, fileSize, &read, nullptr) || read != fileSize)
	{
		CloseHandle(hFile);
		delete[] buffer;
		return nullptr;
	}

	CloseHandle(hFile);
	return buffer;
}

// Manual map DLL into memory (no PEB registration)
ManualMappedDLL* ManualLoadDLL(const char* path)
{
	DWORD fileSize = 0;
	BYTE* fileData = ReadFileToMemory(path, fileSize);
	if (!fileData)
		//std::cerr << "Failed to read DLL file.\n";
		return nullptr;
	
	PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)fileData;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE)
	{
		//std::cerr << "Invalid DOS signature.\n";
		delete[] fileData;
		return nullptr;
	}

		PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)(fileData + dos->e_lfanew);
		if (nt->Signature != IMAGE_NT_SIGNATURE)
		{
			//std::cerr << "Invalid NT signature.\n";
			delete[] fileData;
			return nullptr;
		}

		PIMAGE_NT_HEADERS64 nt64 = NULL;
		if (nt->OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR64_MAGIC)  // if PE64
		nt64 = (PIMAGE_NT_HEADERS64)(fileData + dos->e_lfanew);

	// Allocate memory for the image
		BYTE* imageBase = 0;
		
		if (nt64 == NULL)
		imageBase = (BYTE*)VirtualAlloc(nullptr, nt->OptionalHeader.SizeOfImage,
		MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
		else
		imageBase = (BYTE*)VirtualAlloc(nullptr, nt64->OptionalHeader.SizeOfImage,
				MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

	if (!imageBase)
	{
		//std::cerr << "Failed to allocate memory.\n";
		delete[] fileData;
		return nullptr;
	}
	
	if (nt64 == NULL)
	{
		// Copy headers
		memcpy(imageBase, fileData, nt->OptionalHeader.SizeOfHeaders);

		// Copy sections
		PIMAGE_SECTION_HEADER section = IMAGE_FIRST_SECTION(nt);
		for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
		{
			BYTE* dest = imageBase + section[i].VirtualAddress;
			BYTE* src = fileData + section[i].PointerToRawData;
			DWORD size = section[i].SizeOfRawData;
			memcpy(dest, src, size);
		}
	}
	else
	{  // 32 bits
		// Copy headers
		memcpy(imageBase, fileData, nt64->OptionalHeader.SizeOfHeaders);

		// Copy sections
		PIMAGE_SECTION_HEADER section = IMAGE_FIRST_SECTION(nt64);
		for (int i = 0; i < nt64->FileHeader.NumberOfSections; i++)
		{
			BYTE* dest = imageBase + section[i].VirtualAddress;
			BYTE* src = fileData + section[i].PointerToRawData;
			DWORD size = section[i].SizeOfRawData;
			memcpy(dest, src, size);
		}
	}

	delete[] fileData; // we no longer need the file buffer

	ManualMappedDLL* dll = new ManualMappedDLL();

	dll->baseAddress = (HMODULE)imageBase;
	dll->IsPE64 = false;
	if (nt)
		dll->ntHeaders32 = nt;

	if (nt64)
	{
		dll->ntHeaders64 = nt64;
		dll->IsPE64 = true;
	}
	return dll;
}

// Free manually mapped DLL
void ManualFreeDLL(ManualMappedDLL* dll)
{
	if (dll)
	{
		VirtualFree(dll->baseAddress, 0, MEM_RELEASE);
		delete dll;
	}
}

std::string dir;
std::string parentdir;
HMODULE LoadLibraryOriginal(char* shortFileName)
{
	HMODULE hModule = LoadLibraryExA(shortFileName, NULL, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_USER_DIRS);

	std::string isfn(shortFileName);
	std::string fpath = combinePaths(dir, isfn);

	if (hModule == NULL)
		hModule = LoadLibraryExA(fpath.c_str(), NULL, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_USER_DIRS);
	
	if (hModule == NULL && !parentdir.empty())
	{
		std::string fpath2 = combinePaths(parentdir, isfn);
		hModule = LoadLibraryExA(fpath2.c_str(), NULL, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_USER_DIRS);
	}
		

	if (hModule == NULL)
	{

		char sysDir[MAX_PATH] = { 0 };
		UINT len = GetSystemDirectoryA(sysDir, MAX_PATH);
		std::string isfn2(sysDir);
		std::string fpath2 = combinePaths(sysDir, shortFileName);

		hModule = LoadLibraryA(fpath2.c_str());
	}
	


	return hModule;
}

HANDLE hFileGlob;
char GoodFileName[MAX_PATH];
char* GetGoodFileName(char* shortFileName, char* fulldllName)
{
	GoodFileName[0] = 0;
	hFileGlob = INVALID_HANDLE_VALUE;
	if (shortFileName!=0&& shortFileName[0]!=0)
	hFileGlob = CreateFile(shortFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFileGlob == INVALID_HANDLE_VALUE&&fulldllName!=0&&fulldllName[0]!=0)
		hFileGlob = CreateFile(fulldllName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	else
		strcpy_s(GoodFileName, shortFileName);

	std::string fpath = "";
	if (hFileGlob == INVALID_HANDLE_VALUE)
	{
		std::string isfn(shortFileName);
		fpath = combinePaths(dir, isfn);
		hFileGlob = CreateFile(fpath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	}
	else
		strcpy_s(GoodFileName, shortFileName);

	if (hFileGlob != INVALID_HANDLE_VALUE)
	{
		strcpy_s(GoodFileName, fpath.c_str());
		CloseHandle(hFileGlob);
	}
	else
		GoodFileName[0] = 0;

	if (hFileGlob == INVALID_HANDLE_VALUE&&!parentdir.empty())
	{
		std::string isfn(shortFileName);
		fpath = combinePaths(parentdir, isfn);
		hFileGlob = CreateFile(fpath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
		if (hFileGlob != INVALID_HANDLE_VALUE)
		{
			strcpy_s(GoodFileName, fpath.c_str());
			CloseHandle(hFileGlob);
		}
	}
	return GoodFileName;

}

void CDepedencyWalkDlg::walkImports(char* fulldllName, int currentDepth)
{
	if (fulldllName == NULL || fulldllName[0] == 0)
		return;

	char shortFileName[MAX_PATH];
	char buffer[600];  // Ensure the buffer is large enough

	if (strlen(fulldllName) > 3 && fulldllName[1] == ':'&& fulldllName[2] == '\\')
	// Get the short path name
		strcpy_s(shortFileName, PathFindFileNameA(fulldllName));
	else
		strcpy_s(shortFileName, fulldllName);
	
	// Prevent circular dependencies
	if (hasBeenProcessed(shortFileName))
		return;

	// Mark as processed to avoid recursion
	markAsProcessed(shortFileName);

	//if (strcmp(shortFileName, "api-ms-win-crt-math-l1-1-0.dll") == 0)
	//{
	//	strcpy_s(shortFileName, shortFileName);
	//}
	
	HMODULE hModule = LoadLibraryOriginal(shortFileName);

	DWORD error = GetLastError();
	if (hModule != NULL)
	{
		if (IsDlgButtonChecked(IDC_CHECK1) == 1)
		{
			// Format the string with snprintf
			snprintf(buffer, sizeof(buffer), "%d Loaded ok : %s\r\n", currentDepth, shortFileName);
			::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);
		}

	}
	else
	{

		if (IsDlgButtonChecked(IDC_CHECK2) == 0)
		{
			// Format the string with snprintf
			snprintf(buffer, sizeof(buffer), "%d Fails to load %s error %d\r\n", currentDepth, shortFileName, error);
			::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);
		}


	}
	BYTE* base = NULL;
	if (hModule == NULL)
	{
		DWORD fileSize = 0;
		char* FileName = GetGoodFileName(shortFileName, fulldllName);
		if (FileName != 0 && FileName[0] != 0)
			base = (BYTE*)ReadFileToMemory(FileName, fileSize);
		else
		{
			DWORD fileSize = 0;
			base = (BYTE*)ReadFileToMemory(fulldllName, fileSize);
		}
	}

	if (hModule != 0)
		base = (BYTE*)hModule;
	
	if (base == 0)
	{

		if (!hasBeenVeryFatalError(shortFileName))
		{
			//::SendMessage(hwndEdit, EM_SETSEL, 0, -1);
			CHARFORMAT2 cf;
			cf.cbSize = sizeof(cf);
			cf.dwMask = CFM_COLOR;
			cf.crTextColor = RGB(255, 0, 0); // red text
			// change format
			::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

			snprintf(buffer, sizeof(buffer), "%d Fatal error %s missing\r\n", currentDepth, shortFileName);
			::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);

			// change color back:
			cf.cbSize = sizeof(cf);
			cf.dwMask = CFM_COLOR;
			cf.dwEffects = CFE_AUTOCOLOR; // use default text color
			::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

			markAsVeryFatalError(shortFileName);
		}

		// This should not continue no matter what
		return;  // return
	}

	// DOS header
	PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)base;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;

	// NT headers (64-bit)
	PIMAGE_NT_HEADERS32 nt = (PIMAGE_NT_HEADERS32)(base + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE) return;

	PIMAGE_NT_HEADERS64 nt64 = NULL;
	if (nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC)
		nt64 = (PIMAGE_NT_HEADERS64)(base + dos->e_lfanew);
	
	IMAGE_DATA_DIRECTORY importDir;
	if (nt64 != NULL)
		importDir = nt64->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	else
		importDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

	DWORD importOffset = importDir.VirtualAddress;
	if (hModule == 0 || base != (BYTE*)hModule)   // if we have Mapped file we need file offset
	{
		if (nt64 != NULL)
			importOffset = RvaToOffset(importDir.VirtualAddress, nt64);
		else
			importOffset = RvaToOffset(importDir.VirtualAddress, nt);
	}
	if (!importOffset) return;

	PIMAGE_IMPORT_DESCRIPTOR imp =
		(PIMAGE_IMPORT_DESCRIPTOR)(base + importOffset);

	while (imp->Name)
	{
		DWORD nameOffset = imp->Name;
		if (base != (BYTE*)hModule)   // if we have Mapped file we need file offset
		{
			if (nt64 != NULL)
				nameOffset = RvaToOffset(imp->Name, nt64);
			else
				nameOffset = RvaToOffset(imp->Name, nt);
		}
		char* importedDllName = (char*)(base + nameOffset);
		char impDllNoExtension[MAX_PATH];
		strcpy_s(impDllNoExtension, importedDllName);
		PathRemoveExtensionA(impDllNoExtension);

		ManualMappedDLL* mmdll = NULL;
		HMODULE hModule2 = LoadLibraryOriginal(importedDllName);
		if (hModule2 == NULL)
		{
			char* FullFileName = GetGoodFileName(importedDllName, 0);

			if (FullFileName != 0 && FullFileName[0] != 0)
			{
				hModule2 = LoadLibraryOriginal(FullFileName);

				if (hModule2 == NULL)
				{
					mmdll = ManualLoadDLL(FullFileName);
					if (mmdll != NULL && mmdll->baseAddress != 0)
						hModule2 = mmdll->baseAddress;

				}
			}
		}

		if (hModule2 == NULL)
		{
			if (!hasBeenVeryFatalError(importedDllName))
			{

				//::SendMessage(hwndEdit, EM_SETSEL, 0, -1);
				CHARFORMAT2 cf;
				cf.cbSize = sizeof(cf);
				cf.dwMask = CFM_COLOR;
				cf.crTextColor = RGB(255, 0, 0); // red text
				// change format
				::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

				snprintf(buffer, sizeof(buffer), "%d Fatal error %s missing\r\n", currentDepth, importedDllName);
				::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);

				// change color back:
				// Restore default color so next inserts are normal
				cf.dwEffects = CFE_AUTOCOLOR;
				::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

				markAsVeryFatalError(importedDllName);
			}
		}



		// Walk functions (OriginalFirstThunk)
		DWORD thunkOffset = imp->OriginalFirstThunk;
		if (hModule == 0)
		{
			thunkOffset = 0;
		}
		if (hModule == 0 || base != (BYTE*)hModule)  // if we have Mapped file we need file offset
		{
			if (nt64 != NULL)
				imp->OriginalFirstThunk = RvaToOffset(imp->OriginalFirstThunk, nt64);
			else
				imp->OriginalFirstThunk = RvaToOffset(imp->OriginalFirstThunk, nt);
			//imp->OriginalFirstThunk = RvaToOffset(imp->OriginalFirstThunk, nt);
		}
		if (!thunkOffset)
		{
			thunkOffset = imp->FirstThunk;
			if (hModule == 0 || base != (BYTE*)hModule)  // if we have Mapped file we need file offset
			{
				if (nt64 != NULL)
					thunkOffset = RvaToOffset(imp->FirstThunk, nt64);
				else
					thunkOffset = RvaToOffset(imp->FirstThunk, nt);
				//thunkOffset = RvaToOffset(imp->FirstThunk, nt);
			}
		}

		if (nt64 != NULL)  // 64 bits
		{
			PIMAGE_THUNK_DATA64 thunk =
				(PIMAGE_THUNK_DATA64)(base + thunkOffset);

			while (thunk->u1.AddressOfData)
			{
				if (thunk->u1.Ordinal & IMAGE_ORDINAL_FLAG64)
				{
					if (hModule2 != NULL&&!ContainsExportTable64(hModule2, thunk->u1.Ordinal & 0xFFFF, NULL))
					{

						//::SendMessage(hwndEdit, EM_SETSEL, 0, -1);
						CHARFORMAT2 cf;
						cf.cbSize = sizeof(cf);
						cf.dwMask = CFM_COLOR;
						cf.crTextColor = RGB(255, 0, 0); // red text
						// change format
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

						snprintf(buffer, sizeof(buffer), "%d %s no ordinal %s.%d\r\n", currentDepth, shortFileName, impDllNoExtension,(int)(thunk->u1.Ordinal & 0xFFFF));
						::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);

						// change color back:
						// Restore default color so next inserts are normal
						cf.dwEffects = CFE_AUTOCOLOR;
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);


					}
				}
				else
				{
					DWORD nameOff = (DWORD)thunk->u1.AddressOfData;
					if (hModule == 0 || base != (BYTE*)hModule)  // if we have Mapped file we need file offset
						nameOff = RvaToOffset((DWORD)thunk->u1.AddressOfData, nt);

					PIMAGE_IMPORT_BY_NAME ibn =
						(PIMAGE_IMPORT_BY_NAME)(base + nameOff);

					//printf("  Function: %s\n", ibn->Name);

					if (hModule2 != NULL && !ContainsExportTable64(hModule2, -1, (char*)ibn->Name))
					{

						//::SendMessage(hwndEdit, EM_SETSEL, 0, -1);
						CHARFORMAT2 cf;
						cf.cbSize = sizeof(cf);
						cf.dwMask = CFM_COLOR;
						cf.crTextColor = RGB(255, 0, 0); // red text
						// change format
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

						snprintf(buffer, sizeof(buffer), "%d %s no function %s.%s\r\n", currentDepth, shortFileName, impDllNoExtension, ibn->Name);
						::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);

						// change color back:
						// Restore default color so next inserts are normal
						cf.dwEffects = CFE_AUTOCOLOR;
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
					}
				}
				thunk++;
			}
		}
		else  // 32 bits
		{
			PIMAGE_THUNK_DATA32 thunk =
				(PIMAGE_THUNK_DATA32)(base + thunkOffset);

			while (thunk->u1.AddressOfData)
			{
				if (thunk->u1.Ordinal & IMAGE_ORDINAL_FLAG32)
				{
					if (hModule2 != NULL && !ContainsExportTable32(hModule2, thunk->u1.Ordinal & 0xFFFF, NULL))
					{

						//::SendMessage(hwndEdit, EM_SETSEL, 0, -1);
						CHARFORMAT2 cf;
						cf.cbSize = sizeof(cf);
						cf.dwMask = CFM_COLOR;
						cf.crTextColor = RGB(255, 0, 0); // red text
						// change format
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

						snprintf(buffer, sizeof(buffer), "%d %s no ordinal %s.%d\r\n", currentDepth, shortFileName, impDllNoExtension, (int)(thunk->u1.Ordinal & 0xFFFF));
						::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);

						// change color back:
						// Restore default color so next inserts are normal
						cf.dwEffects = CFE_AUTOCOLOR;
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
					}
				}
				else
				{
					DWORD nameOff = (DWORD)thunk->u1.AddressOfData;
					if (hModule == 0 || base != (BYTE*)hModule)  // if we have Mapped file we need file offset
						nameOff = RvaToOffset((DWORD)thunk->u1.AddressOfData, nt);

					PIMAGE_IMPORT_BY_NAME ibn =
						(PIMAGE_IMPORT_BY_NAME)(base + nameOff);

					//printf("  Function: %s\n", ibn->Name);

					if (hModule2 != NULL && !ContainsExportTable32(hModule2, -1, (char*)ibn->Name))
					{

						// Select all text
						//::SendMessage(hwndEdit, EM_SETSEL, 0, -1);
						CHARFORMAT2 cf;
						cf.cbSize = sizeof(cf);
						cf.dwMask = CFM_COLOR;
						cf.crTextColor = RGB(255, 0, 0); // red text
						// change format
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);

						snprintf(buffer, sizeof(buffer), "%d %s no function %s.%s\r\n", currentDepth, shortFileName, impDllNoExtension, ibn->Name);
						::SendMessage(hwndEdit, EM_REPLACESEL, 0, (LPARAM)buffer);

						// change color back:
						// Restore default color so next inserts are normal
						cf.dwEffects = CFE_AUTOCOLOR;
						::SendMessage(hwndEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
					}
				}
				thunk++;
			}
		}
		
		if (strcmp(importedDllName, "Skinz.dll") == 0)
		{
			//walkImports(importedDllName, currentDepth + 1);
		}

		// Recursively walk imports for each imported DLL
		walkImports(importedDllName, currentDepth+1);

		if (mmdll == 0 && hModule2 != NULL)
			FreeLibrary(hModule2);
		else if (mmdll != 0)
			ManualFreeDLL(mmdll);

		imp++;
	}

}

std::string getDirectory(const std::string& fullPath)
{
	size_t pos = fullPath.find_last_of("\\/");
	if (pos != std::string::npos) {
		return fullPath.substr(0, pos); // Return everything before the last separator
	}
	return ""; // No directory (if the path is just a file name)
}

typedef BOOL(WINAPI* SetDefaultDllDirectories_t)(DWORD DirectoryFlags);
typedef void*(WINAPI* AddDllDirectory_t)(PCWSTR NewDirectory);

void CDepedencyWalkDlg::OnBnClickedButton1()
{
	// TODO: Add your control notification handler code here
	if (processedDlls.size() > 0)
		processedDlls.clear();

	if (VeryFatalErrorDlls.size() > 0)
		VeryFatalErrorDlls.clear();

	char filename[MAX_PATH];
	filename[0] = 0;
	GetDlgItemText(IDC_EDIT1, filename, MAX_PATH);
	if (filename[0] != 0)
	{
		// Convert char array to std::string
		std::string istr(filename);
		dir = getDirectory(istr);

		// Convert ANSI to wide string
		wchar_t widePath[MAX_PATH];
		int charsConverted = MultiByteToWideChar(CP_ACP, 0, dir.c_str(), -1, widePath, MAX_PATH);
		if (charsConverted == 0)
		{
			DWORD err = GetLastError();
			return;
		}

		void* cookie = NULL;
		HMODULE kernel32 = LoadLibraryA("kernel32.dll");
		AddDllDirectory_t AddDllDirectory_Func = NULL;

		if (kernel32 != NULL)
		AddDllDirectory_Func = (AddDllDirectory_t)GetProcAddress(kernel32, "AddDllDirectory");;

		if (kernel32 != NULL)
		{
		
		SetDefaultDllDirectories_t SetDefaultDllDirectoriesFunc = (SetDefaultDllDirectories_t)GetProcAddress(kernel32, "SetDefaultDllDirectories");;
		if (SetDefaultDllDirectoriesFunc != NULL)
			SetDefaultDllDirectoriesFunc(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_USER_DIRS);

		// Step 2: Add a custom directory
		// Replace "C:\\MyDlls" with your DLL folder
		if (AddDllDirectory_Func!=NULL)
		cookie = AddDllDirectory_Func(widePath);

		if (cookie == NULL)
		{
			DWORD err = GetLastError();
			return;
		}
		}
		parentdir = "";
		char ParentDir[MAX_PATH];
		char CSearchPath[MAX_PATH];
		strcpy_s(ParentDir, (char*)dir.c_str());
		if (PathRemoveFileSpecA(ParentDir))  // removes last component
		{
			DWORD attributes = GetFileAttributesA(ParentDir);
			if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY))
			{
				strcpy_s(CSearchPath, ParentDir);
				if (CSearchPath[strlen(CSearchPath)] != '\\')
					strcat_s(CSearchPath, "\\");

				strcat_s(CSearchPath, "*.dll");
				WIN32_FIND_DATAA findFileData;
				HANDLE hFind = FindFirstFileA(CSearchPath, &findFileData);

				if (hFind != INVALID_HANDLE_VALUE)
					parentdir = ParentDir;
				
			}
		}

		if (!parentdir.empty())
		{
			int charsConverted = MultiByteToWideChar(CP_ACP, 0, parentdir.c_str(), -1, widePath, MAX_PATH);
			if (charsConverted == 0)
			{
				DWORD err = GetLastError();
				return;
			}

			if (AddDllDirectory_Func != NULL)
				cookie = AddDllDirectory_Func(widePath);
		}

		walkImports(filename,1); // Start walking the imports for the main DLL
	}
}


void CDepedencyWalkDlg::OnBnClickedButton2()
{
	// TODO: Add your control notification handler code here
	CFileDialog dlg(TRUE);
	//dlg.m_ofn.nMaxFile = 511;
	dlg.m_ofn.lpstrFilter = "PE Files (*.exe; *.dll)\0*.exe;*.dll\0\0\0";
	dlg.m_ofn.lpstrTitle = "Select target PE file:";

	if (dlg.DoModal() == IDOK)
	{
		CString filename = dlg.GetPathName();
		GetDlgItem(IDC_EDIT1)->SetWindowText(filename);
	}

}

void CDepedencyWalkDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

	// TODO: Add your message handler code here
	CWnd *m_editBox = GetDlgItem(IDC_EDIT1);
	// Assuming m_wndEdit is your CEdit control variable
	if (m_editBox!=NULL&&m_editBox->GetSafeHwnd() != NULL)
	{
		// Get the current position/size to maintain top/height
		CRect rect;
		m_editBox->GetWindowRect(&rect);
		ScreenToClient(&rect);

		// Resize horizontally: new width is cx minus original margins
		// Keeping height (rect.Height()) and vertical position (rect.top)
		m_editBox->SetWindowPos(NULL,
			0, 0,                // Ignore X, Y (using SWP_NOMOVE)
			cx - rect.left - 10, // New width (with 10px margin)
			rect.Height(),       // Keep current height
			SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	}
	// https://snipplr.com/view/14659/mfc-resize-control-in-cdialog-app
	if (hwndEdit != NULL)
	{
		CWnd* cWnd = CWnd::FromHandle(hwndEdit);
		// Resize the edit box to match the new window size
		if (cWnd != NULL && cWnd->GetSafeHwnd())  // Ensure the edit box is created
		{
			CRect rectCtl;                 // Allocate CRect for control's position.
			cWnd->GetWindowRect(&rectCtl); // Get control's position.
			ScreenToClient(&rectCtl);      // Convert from absolute screen coordinates to dialog-relative coordinates.

			// Now resize the control dynamically by calling MoveWindow
			// rectCtl.left is assumed to be the left, bottom and right margin for the control. 
			cWnd->MoveWindow(
				rectCtl.left,                         // x. remains unchanged
				rectCtl.top,                          // y. remains unchanged
				cx - 2 * rectCtl.left+80, // w. Grow to fill horizontally   rectCtl.left/2
				cy - rectCtl.top - rectCtl.left + 80, // h. Grow to fill vertically rectCtl.left/2
				TRUE)
				;
		}
	}
}
