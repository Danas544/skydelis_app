# for main.cpp and display.c, beside the SDK's spec/coredll.spec
@dll COREDLL.dll
void GetLocalTime(void *t);
void GetSystemTime(void *t);
BOOL MoveFileW(LPCWSTR from, LPCWSTR to);
BOOL DeviceIoControl(HANDLE h, DWORD code, void *in, DWORD in_n, void *out, DWORD out_n, DWORD *got, void *ovl);
