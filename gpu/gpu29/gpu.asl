// SPDX-License-Identifier: MIT
// Diagnostic device only. No power methods or automatic driver binding.
Device (GPU0)
{
    Name (_HID, "VNC0506")
    Name (_UID, Zero)
    Name (_STR, Unicode ("Vince Adreno 506 diagnostic"))
    Name (_CRS, ResourceTemplate ()
    {
        Memory32Fixed (ReadWrite, 0x01C00000, 0x00040000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 65 }
    })
}
