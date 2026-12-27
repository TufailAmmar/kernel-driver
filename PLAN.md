# Kernel Driver Learning Plan — Windows Focus

**Goal:** Understand how Windows kernel drivers work, how to create them, and how to load/utilise them safely.

**Platform:** Windows 10/11 (driver development happens on Windows; this repo stores the plan, notes, and sample code).

**Safety rule:** Kernel drivers run with full system privileges. A buggy driver can BSOD or brick a machine. All experiments must run in a **virtual machine** — never on your host.

---

## Phase 1 — Foundations (before touching a driver)

1. **OS fundamentals**
   - User mode vs. kernel mode (rings, CPL 3 vs CPL 0)
   - Virtual memory, page tables, process address space vs. system space
   - Interrupts, IRQL, DPCs, APCs
   - System calls and how they transition to the kernel
   - Windows Internals (Part 1 & 2) — recommended reading

2. **Driver concepts**
   - What a kernel driver is (`.sys` file), vs. a regular `.exe`/`.dll`
   - Driver types: WDM, KMDF, UMDF, file-system, filter, miniport
   - Driver object, device object, IRPs (I/O Request Packets)
   - Dispatch routines, `DriverEntry`, `DriverUnload`
   - Signed drivers: why Windows requires driver signature enforcement (DSE)

3. **Tooling to install (on a Windows machine)**
   - Windows Driver Kit (WDK)
   - Visual Studio with "Driver development" workload
   - Windows SDK
   - Debugging Tools for Windows (WinDbg, KD)
   - OSR Driver Loader / `sc.exe` / `devcon` for loading drivers
   - Driver Signature Enforcement must be disabled in the test VM (test signing)

## Phase 2 — Your first driver (Hello World)

4. **Create a bare-minimum KMDF driver**
   - `DriverEntry`: create driver object, register `EvtDriverDeviceAdd`, `EvtDriverUnload`
   - `EvtDriverDeviceAdd`: create a device object, assign callbacks, publish symbolic link
   - `EvtDriverUnload`: clean up and print a debug message
   - Use `KdPrint` / `DbgPrintEx` to send messages to WinDbg

5. **Build and deploy (Windows host → VM)**
   - Compile with the WDK (`msbuild` or Visual Studio) for x64
   - Outputs: `KmDriver\bin\x64\Debug\KmDriver.sys` and `KmDriverClient\bin\x64\Debug\KmDriverClient.exe`
   - Copy both to the test VM

6. **Load the driver in the VM (test signing required)**
   - On the VM, enable test signing and disable Driver Signature Enforcement (DSE):
     ```
     bcdedit /set testsigning on
     bcdedit /set nointegritychecks on
     ```
     Then reboot the VM.
   - Load via OSR Driver Loader, or via `sc.exe`:
     ```
     sc create KmDriver type= kernel binPath= C:\Drivers\KmDriver.sys
     sc start KmDriver
     ```
   - Observe debug output in WinDbg (kernel debugging over VM serial/pipe)
   - Verify the symbolic link exists with Sysinternals `WinObj` (`\DosDevices\KmDriver`)

7. **Run the client**
   - From an Administrator command prompt in the VM:
     ```
     KmDriverClient.exe
     ```
   - Expected output: `Hello from KmDriver!`

8. **Unload cleanly**
   - Stop and remove the service:
     ```
     sc stop KmDriver
     sc delete KmDriver
     ```
   - Verify `DriverUnload` ran in WinDbg output

## Phase 3 — Talking to the driver

7. **User-mode ↔ kernel communication**
   - Create a symbolic link (`\DosDevices\MyDriver`) so an app can open it
   - `IRP_MJ_CREATE` / `IRP_MJ_CLOSE` / `IRP_MJ_DEVICE_CONTROL`
   - `DeviceIoControl` from a C# / C++ user-mode app using IOCTL codes (`CTL_CODE`)
   - Buffered vs. direct vs. neither I/O methods

8. **Build a small user-mode client**
   - Send a custom IOCTL, receive a response from the driver
   - Handle errors and timeouts

## Phase 4 — Kernel techniques (careful here)

9. **Common driver patterns**
   - Reading/writing memory (probe, `MmGetSystemAddressForMdlSafe`)
   - Timers, work items, DPCs
   - Locking: spin mutexes, fast mutexes, pushlocks (IRQL matters!)
   - Process/thread notifications (`PsSetCreateProcessNotifyRoutine`)
   - Registry callbacks (`CmRegisterCallback`)
   - File-system minifilter basics (optional, advanced)

10. **A small useful driver**
    - Example: a driver that hides a process, protects a file, or logs process creation
    - Pick ONE, build it, test it in the VM only

## Phase 5 — Reverse engineering & utilising existing drivers

11. **Inspecting drivers you didn't write**
    - `dumpbin /exports`, `strings`, PE parsing of a `.sys`
    - Load a third-party driver in the VM, observe its device objects with WinObj
    - Send IOCTLs to an existing driver to see how it responds (careful: can crash the VM)

12. **Driver signing & deployment**
    - Self-sign for test signing
    - Enable TESTSIGNING in the VM (`bcdedit /set testsigning on`)
    - Understand WHQL/WHQL submission for real distribution (out of scope for learning)

## Phase 6 — Capstone

13. **Final project**
    - Build one complete driver + user-mode client that does something real (e.g., a simple file monitor or a device controller)
    - Document the IOCTL interface, build steps, install steps, and how to uninstall
    - Push all code to this repo

---

## Phase checklist (tick as you go)

- [ ] Phase 1: Read OS/driver foundations, install WDK + VS on Windows
- [ ] Phase 2: Build, deploy, and unload a Hello World KMDF driver in a VM
- [ ] Phase 3: Add a symbolic link and talk to it via DeviceIoControl
- [ ] Phase 4: Implement one kernel technique (timer/DPC/callback)
- [ ] Phase 5: Inspect an existing driver's IOCTLs in the VM
- [ ] Phase 6: Capstone driver + client, fully documented

## Safety reminders

- Always snapshot the VM before loading a new driver.
- If the VM BSODs, revert to the snapshot — do not debug on the host.
- Never sign or distribute an untested driver.
- Kernel code has no exceptions and limited error handling; write defensively.

---

Next step: get a Windows machine set up with WDK and Visual Studio, then start Phase 2. Let me know when you're ready and I'll help you write the first `DriverEntry` code.