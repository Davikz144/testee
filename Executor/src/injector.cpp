#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <iostream>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

static DWORD findProcessId(const std::wstring& exeName) {
    DWORD pid = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName.c_str()) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

static bool injectDll(DWORD pid, const std::wstring& dllPath, std::string& err) {
    HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                              PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
                              FALSE, pid);
    if (!proc) {
        err = "OpenProcess failed. Rode como Administrador.";
        return false;
    }

    const size_t bytes = (dllPath.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(proc, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        err = "VirtualAllocEx failed.";
        CloseHandle(proc);
        return false;
    }

    if (!WriteProcessMemory(proc, remote, dllPath.c_str(), bytes, nullptr)) {
        err = "WriteProcessMemory failed.";
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }

    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto loadLib = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(k32, "LoadLibraryW"));
    if (!loadLib) {
        err = "GetProcAddress(LoadLibraryW) failed.";
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }

    HANDLE thread = CreateRemoteThread(proc, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!thread) {
        err = "CreateRemoteThread failed.";
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return false;
    }

    WaitForSingleObject(thread, 8000);
    DWORD exitCode = 0;
    GetExitCodeThread(thread, &exitCode);

    CloseHandle(thread);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);

    if (exitCode == 0) {
        err = "LoadLibraryW retornou NULL no alvo (dll não carregou).";
        return false;
    }
    return true;
}

int main() {
    std::wcout << L"[RBXExecutor] injector\n";

    const std::wstring target = L"RobloxPlayerBeta.exe";
    DWORD pid = findProcessId(target);
    if (!pid) {
        std::wcerr << L"[!] RobloxPlayerBeta.exe nao encontrado. Abra o jogo primeiro.\n";
        std::wcerr << L"Pressione Enter para sair...\n";
        std::cin.get();
        return 1;
    }
    std::wcout << L"[+] PID: " << pid << L"\n";

    wchar_t selfPath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, selfPath, MAX_PATH);
    fs::path dll = fs::path(selfPath).parent_path() / L"rbx_executor.dll";
    if (!fs::exists(dll)) {
        std::wcerr << L"[!] DLL nao encontrada: " << dll.wstring() << L"\n";
        std::wcerr << L"    Coloque rbx_executor.dll na mesma pasta do exe.\n";
        std::wcerr << L"Pressione Enter para sair...\n";
        std::cin.get();
        return 1;
    }

    std::wcout << L"[+] DLL: " << dll.wstring() << L"\n";
    std::string err;
    if (!injectDll(pid, dll.wstring(), err)) {
        std::cerr << "[!] Inject falhou: " << err << "\n";
        std::wcerr << L"Pressione Enter para sair...\n";
        std::cin.get();
        return 1;
    }

    std::wcout << L"[+] Injetado com sucesso. INSERT = overlay, F1 = ESP, END = unload.\n";
    std::wcout << L"Pressione Enter para sair...\n";
    std::cin.get();
    return 0;
}
