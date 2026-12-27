#include <ntddk.h>
#include <wdf.h>

#define KMDRIVER_DEVICE_NAME L"\\Device\\KmDriver"
#define KMDRIVER_SYMBOLIC_LINK L"\\DosDevices\\KmDriver"

// IOCTL code for the client to talk to the driver
// CTL_CODE(DeviceType, Function, Method, Access)
#define IOCTL_KMDRIVER_HELLO CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Response structure sent back to user mode
typedef struct _KMDRIVER_HELLO_RESPONSE {
    WCHAR Message[64];
    ULONG Status;
} KMDRIVER_HELLO_RESPONSE, *PKMDRIVER_HELLO_RESPONSE;

DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD KmDriverEvtDeviceAdd;
EVT_WDF_OBJECT_CONTEXT_CLEANUP KmDriverEvtDriverContextCleanup;
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL KmDriverEvtIoDeviceControl;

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
    WDF_IO_QUEUE_CONFIG queueConfig;
    WDFQUEUE queue;

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);

    status = WdfDeviceCreate(&DeviceInit, &attributes, &device);
    if (!NT_SUCCESS(status)) {
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL,
            "KmDriver: WdfDeviceCreate failed 0x%08X\n", status));
        return status;
    }

    // Configure a queue to handle IOCTLs
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&queueConfig, WdfIoQueueDispatchParallel);
    queueConfig.EvtIoDeviceControl = KmDriverEvtIoDeviceControl;

    status = WdfIoQueueCreate(device,
                              &queueConfig,
                              WDF_NO_OBJECT_ATTRIBUTES,
                              &queue);
    if (!NT_SUCCESS(status)) {
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL,
            "KmDriver: WdfIoQueueCreate failed 0x%08X\n", status));
        return status;
    }

    // Create symbolic link so user mode can open \\.\KmDriver
    status = WdfDeviceCreateSymbolicLink(device, KMDRIVER_SYMBOLIC_LINK);
    if (!NT_SUCCESS(status)) {
        KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_ERROR_LEVEL,
            "KmDriver: WdfDeviceCreateSymbolicLink failed 0x%08X\n", status));
        return status;
    }

    KdPrintEx((DPFLTR_IHVDRIVER_ID, DPFLTR_INFO_LEVEL,
        "KmDriver: Device created and symbolic link published\n"));

    return STATUS_SUCCESS;
}

_Use_decl_annotations_
VOID
KmDriverEvtIoDeviceControl(
    _In_ WDFQUEUE  Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t    OutputBufferLength,
    _In_ size_t    InputBufferLength,
    _In_ ULONG     IoControlCode
    )
{
    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(InputBufferLength);

    NTSTATUS status = STATUS_SUCCESS;

    switch (IoControlCode) {
    case IOCTL_KMDRIVER_HELLO: {
        KMDRIVER_HELLO_RESPONSE response;
        RtlZeroMemory(&response, sizeof(response));
        wcscpy_s(response.Message, L"Hello from KmDriver!");
        response.Status = STATUS_SUCCESS;

        status = WdfRequestRetrieveOutputBuffer(Request,
                                                OutputBufferLength,
                                                &response,
                                                NULL);
        if (!NT_SUCCESS(status)) {
            break;
        }

        RtlCopyMemory(WdfRequestWdmGetIrp(Request)->AssociatedIrp.SystemBuffer,
                      &response,
                      sizeof(response));

        WdfRequestSetInformation(Request, sizeof(response));
        break;
    }
    default:
        status = STATUS_INVALID_DEVICE_REQUEST;
        break;
    }

    WdfRequestComplete(Request, status);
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
