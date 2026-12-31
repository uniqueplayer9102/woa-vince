# GPU30 resource diagnostic

This ARM64 KMDF scaffold targets only the project ACPI ID `ACPI\VNC0506`. It is a System device and leaves the Microsoft Basic display path alone. It has no register mapping, interrupt connection, power sequences, user interface, rendering or WDDM implementation.

On every PnP prepare, the driver expects exactly one 256 KiB memory range at 0x01C00000 and one exclusive level interrupt with raw vector 65. It compares the raw and translated lists by index and permits the HAL to translate the interrupt vector. Mismatches return STATUS_DEVICE_CONFIGURATION_ERROR. No resources are acquired by the callback. GPU29 only established boot resources. The actual assigned descriptors may differ. Investigate these differences before changing the checks.

## Verification

Run from this directory in Linux or WSL.

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic test.c -o test-host && ./test-host
```

The host suite exercises the same resource policy with structural mocks. It passed on WSL. The WDK and MSBuild were unavailable locally, so the driver and INF are uncompiled and unverified. For a Windows build use a Visual Studio developer prompt with ARM64 C++ support, the SDK and a matching WDK supporting KMDF 1.31.

```powershell
msbuild VinceGpu30.vcxproj /p:Configuration=Release /p:Platform=ARM64
InfVerif.exe /u VinceGpu30.inf
```

Before a guest test, verify the resulting KMDF version, package signature and target WinPE framework support. GPU29 QEMU uses deliberately different mock resources and should fail this policy. Use a test-only fixture matching the guest resources for a positive QEMU test. Never substitute the phone MMIO address into QEMU where it overlaps flash.

After a future authorized test, inspect the PnP service name, device problem and allocated descriptors. Successful start verifies only the resource contract. It cannot establish that the GPU responds.
