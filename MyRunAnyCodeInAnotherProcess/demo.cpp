#include<Windows.h>
#include<string>
#include<iostream>
using namespace std;
static bool AddDll(HANDLE hProcess, wstring dll) {
	bool ok = 0;
	PVOID mem = VirtualAllocEx(hProcess, 0, dll.size() * 2 + 2, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (mem) {
		SIZE_T tmp = 0, sz = (dll.size() + 1) * sizeof(decltype(dll)::value_type);
		if (WriteProcessMemory(hProcess, mem, dll.c_str(), sz, &tmp) && tmp == sz) {
			auto hThread = CreateRemoteThread(hProcess, 0, 0, (LPTHREAD_START_ROUTINE)&LoadLibraryW, mem, 0, 0);
			if (hThread) {
				WaitForSingleObject(hThread, INFINITE);
				CloseHandle(hThread);
				ok = 1;
			}
		}
		VirtualFreeEx(hProcess, mem, 0, MEM_RELEASE);
	}
	return ok;
}
int wmain(int argc, wchar_t** argv) {
	if (argc > 3 || (argc > 2 && argv[2] != L"/test"s)) {
		cerr << "Too many arguments\n";
		return 87;
	}
	wstring targ;
	if (argc > 1 && (argv[1] == L"/?"s || argv[1] == L"-h"s || argv[1] == L"--help"s)) {
		cout << "usage:\n"
			"\tdemo\t\t\tOpen winver.exe\n"
			"\tdemo </?|-h|--help>\tPrint help\n"
			"\tdemo <src>\t\tLet <src> open winver.exe\n"
			"\tdemo [<src>] /test\t\tCreate suspended for test\n"
			"to prevent abuse we can only start winver.exe\n";
		return 0;
	}
	else if (argc > 1 && argv[1] != L"/test"s) {
		targ = argv[1];
	}
	else {
		WCHAR s32[64]{}; GetSystemDirectoryW(s32, 64);
		targ = s32 + L"/ShellAppRuntime.exe"s;
	}
	STARTUPINFOW si{}; PROCESS_INFORMATION pi{};
	if (!CreateProcessW(targ.c_str(), NULL, 0, 0, 0, 4, 0, 0, &si, &pi)) return GetLastError();
	if (!(AddDll(pi.hProcess, L"kernel32.dll"))) return -1;
	LPCWSTR _MyCommand = L"winver.exe";
	PVOID Base = VirtualAllocEx(pi.hProcess, 0, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (!Base) {
		TerminateProcess(pi.hProcess, 0);
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
		return 1;
	}
	SIZE_T _MyTemp = 0;
	PVOID _MyCommandOffset = (PVOID)(((LPBYTE)Base) + 0xF00);
	if (!WriteProcessMemory(pi.hProcess, _MyCommandOffset, _MyCommand, wcslen(_MyCommand) * 2, &_MyTemp)) {
		TerminateProcess(pi.hProcess, 0);
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
		return 2;
	}
	uint8_t _MyCode[] = {
		0x55, 0x48, 0x89, 0xE5, 0x48, 0x81, 0xEC, 0xD0,
		0x02, 0x00, 0x00, 0x4C, 0x8D, 0x54, 0x24, 0x50,
		0x31, 0xC0, 0xB9, 0x40, 0x00, 0x00, 0x00, 0x49,
		0x89, 0x02, 0x49, 0x83, 0xC2, 0x08, 0xFF, 0xC9,
		0x75, 0xF5, 0xC7, 0x84, 0x24, 0x50, 0x02, 0x00,
		0x00, 0x68, 0x00, 0x00, 0x00, 0x49, 0xBA, 0xDD,
		0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0xDD, 0x45,
		0x31, 0xDB, 0x41, 0x0F, 0xB7, 0x02, 0x66, 0x85,
		0xC0, 0x74, 0x0F, 0x66, 0x42, 0x89, 0x44, 0x5C,
		0x50, 0x49, 0x83, 0xC2, 0x02, 0x49, 0xFF, 0xC3,
		0xEB, 0xE8, 0xC7, 0x44, 0x24, 0x20, 0x00, 0x00,
		0x00, 0x00, 0xC7, 0x44, 0x24, 0x28, 0x00, 0x00,
		0x00, 0x00, 0x48, 0xC7, 0x44, 0x24, 0x30, 0x00,
		0x00, 0x00, 0x00, 0x48, 0xC7, 0x44, 0x24, 0x38,
		0x00, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x84, 0x24,
		0x50, 0x02, 0x00, 0x00, 0x48, 0x89, 0x44, 0x24,
		0x40, 0x48, 0x8D, 0x84, 0x24, 0xB8, 0x02, 0x00,
		0x00, 0x48, 0x89, 0x44, 0x24, 0x48, 0x31, 0xC9,
		0x48, 0x8D, 0x54, 0x24, 0x50, 0x45, 0x31, 0xC0,
		0x45, 0x31, 0xC9, 0x48, 0xB8, 0xCC, 0xCC, 0xCC,
		0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xFF, 0xD0, 0x48,
		0x81, 0xC4, 0xD0, 0x02, 0x00, 0x00, 0x5D, 0xC3
	};
	*(uint64_t*)(_MyCode + 0x2F) = (uint64_t)_MyCommandOffset;
	*(uint64_t*)(_MyCode + 0x9D) = (uint64_t) & CreateProcessW;
	if (!WriteProcessMemory(pi.hProcess, Base, &_MyCode, sizeof(_MyCode), &_MyTemp)) {
		TerminateProcess(pi.hProcess, 0);
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
		return 3;
	}
	uint8_t _ShimCode[] = {
		0x48, 0x83, 0xEC, 0x28, 0x48, 0xB8, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC,
		0xFF, 0xD0, 0x31, 0xC9, 0x48, 0xB8, 0xFD, 0xFD, 0xFD, 0xFD, 0xFD, 0xFD, 0xFD, 0xFD, 0xFF, 0xD0, 0x0F, 0x0B
	};
	*(uint64_t*)(_ShimCode + 6) = (uint64_t)Base;
	*(uint64_t*)(_ShimCode + 20) = (uint64_t)&ExitProcess;
	LPVOID _ShimAddr = (LPVOID)(((LPBYTE)Base) + 0x500);
	if (!WriteProcessMemory(pi.hProcess, _ShimAddr, &_ShimCode, sizeof(_ShimCode), &_MyTemp)) {
		TerminateProcess(pi.hProcess, 0);
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
		return 4;
	}
	DWORD _MyTemp2 = 0;
	VirtualProtectEx(pi.hProcess, Base, 0x1000, PAGE_EXECUTE_READ, &_MyTemp2);
	auto hThread = CreateRemoteThread(pi.hProcess, 0, 0, (LPTHREAD_START_ROUTINE)_ShimAddr, 0, 4, 0);
#pragma warning(push)
#pragma warning(disable:6258)
	TerminateThread(pi.hThread,0);
#pragma warning(pop)
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	cout << "Base=" << Base << "\nPsID=" << pi.dwProcessId << endl;
	if (hThread) {
		if (!((argc > 1 && argv[1] == L"/test"s) || (argc > 2 && argv[2] == L"/test"s)))ResumeThread(hThread);
		CloseHandle(hThread);
	}
}