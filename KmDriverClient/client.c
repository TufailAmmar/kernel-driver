#include <windows.h>
#include <stdio.h>

#define IOCTL_KMDRIVER_HELLO CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct _KMDRIVER_HELLO_RESPONSE {
    WCHAR Message[64];
    ULONG Status;
} KMDRIVER_HELLO_RESPONSE;

int wmain(void)
{
    HANDLE hDevice;
    DWORD bytesReturned;
    KMDRIVER_HELLO_RESPONSE response;
    BOOL success;

    wprintf(L"KmDriverClient: Opening \\\\.\\KmDriver\n");

    hDevice = CreateFileW(
        L"\\\\.\\KmDriver",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        wprintf(L"KmDriverClient: CreateFile failed with error %lu\n", GetLastError());
        wprintf(L"KmDriverClient: Make sure the driver is loaded and started.\n");
        return 1;
    }

    wprintf(L"KmDriverClient: Device opened, sending IOCTL...\n");

    success = DeviceIoControl(
        hDevice,
        IOCTL_KMDRIVER_HELLO,
        NULL,
        0,
        &response,
        sizeof(response),
        &bytesReturned,
        NULL);

    if (!success) {
        wprintf(L"KmDriverClient: DeviceIoControl failed with error %lu\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    wprintf(L"KmDriverClient: Driver replied: %s\n", response.Message);
    wprintf(L"KmDriverClient: Status: 0x%08X\n", response.Status);

    CloseHandle(hDevice);
    return 0;
}
