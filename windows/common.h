#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <windows.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;
constexpr int W = 1280, H = 720, N = W * H * 3 / 2;
const wchar_t *mapname = L"Global\\UTM-Video-4119A7E2-AE9A";
const wchar_t *cls = L"{03EF30B2-FC14-474D-989B-C2735AD051FD}";
struct Shared {
  volatile LONG index;
  LONG pad;
  ULONGLONG tick;
  BYTE frames[2][N];
};
#define OK(x)                                                                  \
  do {                                                                         \
    HRESULT hr_ = (x);                                                         \
    if (FAILED(hr_))                                                           \
      return hr_;                                                              \
  } while (0)
