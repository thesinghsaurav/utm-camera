#include "common.h"
#include <sddl.h>
#include <stdio.h>
#include <winsock2.h>
#include <ws2tcpip.h>
struct VCam : IMFAttributes {
  virtual HRESULT unused1() = 0;
  virtual HRESULT unused2() = 0;
  virtual HRESULT unused3() = 0;
  virtual HRESULT Start(IMFAsyncCallback *) = 0;
  virtual HRESULT Stop() = 0;
  virtual HRESULT Remove() = 0;
};
typedef HRESULT(WINAPI *CreateCamera)(int, int, int, LPCWSTR, LPCWSTR,
                                      const GUID *, ULONG, VCam **);
int main(int argc, char **argv) {
  setbuf(stdout, NULL);
  bool test = argc > 1 && !strcmp(argv[1], "test");
  DWORD session = GetCurrentProcessId();
  CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  MFStartup(MF_VERSION);
  auto create =
      (CreateCamera)GetProcAddress(LoadLibraryExW(L"mfsensorgroup.dll", nullptr,
                                                  LOAD_LIBRARY_SEARCH_SYSTEM32),
                                   "MFCreateVirtualCamera");
  if (!create)
    return 2;
  SECURITY_ATTRIBUTES sa = {sizeof(sa), nullptr, FALSE};
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
          L"D:P(A;;GA;;;SY)(A;;GR;;;LS)(A;;GR;;;NS)", SDDL_REVISION_1,
          &sa.lpSecurityDescriptor, nullptr))
    return 3;
  auto m = CreateFileMappingW(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE, 0,
                              sizeof(Shared), mapname);
  if (!m || GetLastError() == ERROR_ALREADY_EXISTS) {
    printf("Map %lu\n", GetLastError());
    return 4;
  }
  auto mem = (Shared *)MapViewOfFile(m, FILE_MAP_WRITE, 0, 0, sizeof(Shared));
  if (!mem)
    return 5;
  SOCKET s = INVALID_SOCKET;
  if (!test) {
    BYTE key[32];
    FILE *f = _wfopen(L"C:\\Program Files\\UTMCamera\\session", L"rb");
    if (!f || fread(key, 1, 32, f) != 32)
      return 6;
    fclose(f);
    WSADATA ws;
    WSAStartup(MAKEWORD(2, 2), &ws);
    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(45765);
    inet_pton(AF_INET, "192.168.64.1", &a.sin_addr);
    DWORD t = 15000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&t, sizeof(t));
    if (connect(s, (sockaddr *)&a, sizeof(a)) ||
        send(s, (char *)key, 32, 0) != 32) {
      printf("Connect %d\n", WSAGetLastError());
      return 7;
    }
  }
  VCam *cam = nullptr;
  HRESULT hr = create(0, 0, 1, L"MacBook Camera", cls, nullptr, 0, &cam);
  printf("Create %08lx\n", hr);
  if (FAILED(hr))
    return 8;
  hr = cam->Start(nullptr);
  printf("Start %08lx\n", hr);
  if (FAILED(hr))
    return 9;
  for (int i = 1; !test || i <= 7200; i++) {
    auto p = mem->frames[i & 1];
    if (test) {
      if (GetFileAttributesW(L"C:\\Program Files\\UTMCamera\\endtest") !=
          INVALID_FILE_ATTRIBUTES)
        break;
      for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
          p[y * W + x] = 32 + ((x / 160 + y / 90 + i / 20) % 8) * 28;
      for (int k = W * H; k < N; k += 2) {
        p[k] = 85;
        p[k + 1] = 175;
      }
      Sleep(50);
    } else {
      int pos = 0;
      while (pos < N) {
        int r = recv(s, (char *)p + pos, N - pos, 0);
        if (r <= 0)
          break;
        pos += r;
      }
      if (pos < N)
        break;
    }
    mem->tick = GetTickCount64();
    InterlockedExchange(&mem->index, i);
  }
  mem->tick = 0;
  SecureZeroMemory(mem->frames, sizeof(mem->frames));
  cam->Stop();
  cam->Release();
  UnmapViewOfFile(mem);
  CloseHandle(m);
  MFShutdown();
  CoUninitialize();
  return 0;
}
