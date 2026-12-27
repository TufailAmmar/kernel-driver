#include <ntddk.h>
#include <wdf.h>

#define KMDRIVER_DEVICE_NAME L"\\Device\\KmDriver"
#define KMDRIVER_SYMBOLIC_LINK L"\\DosDevices\\KmDriver"

DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD KmDriverEvtDeviceAdd;
EVT_WDF_OBJECT_CONTEXT_CLEANUP KmDriverEvtDriverContextCleanup;

_Use_decl_annotations_
NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
    )
{
    NTSTATUS status;
    WDF_DRIVER_CONFIG config;

    KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
        "KmDriver: DriverEntry loading\n"));

    WDF_DRIVER_CONFIG_INIT(&config, KmDriverEvtDeviceAdd);
    config.EvtDriverContextCleanup = KmDriverEvtDriverContextCleanup;

    status = WdfDriverCreate(DriverObject,
                             RegistryPath,
                             WDF_NO_OBJECT_ATTRIBUTES,
                             &config,
                             WDF_NO_HANDLE);

    if (!NT_SUCCESS(status)) {
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL,
            "KmDriver: WdfDriverCreate failed 0x%08X\n", status));
        return status;
    }

    KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
        "KmDriver: DriverEntry loaded successfully\n"));
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
NTSTATUS
KmDriverEvtDeviceAdd(
    _In_    WDFDRIVER       Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
    )
{
    UNREFERENCED_PARAMETER(Driver);

    NTSTATUS status;
    WDFDEVICE device;
    WDF_OBJECT_ATTRIBUTES attributes;

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);

    status = WdfDeviceCreate(&DeviceInit, &attributes, &device);
    if (!NT_SUCCESS(status)) {
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL,
            "KmDriver: WdfDeviceCreate failed 0x%08X\n", status));
        return status;
    }

    KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
        "KmDriver: Device created\n"));

    return STATUS_SUCCESS;
}

_Use_decl_annotations_
VOID
KmDriverEvtDriverContextCleanup(
    _In_ WDFOBJECT DriverObject
    )
{
    UNREFERENCED_PARAMETER(DriverObject);

    KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
        "KmDriver: Driver unloading\n"));
}
