# Windows PE ARM64 on the Vince-derived QEMU firmware

This build is for QEMU only. Never use the binary or its disk layout on the phone. See vince-next.md for the physical memory conflicts.

The partitioned FAT32 disk got past EFI_INVALID_PARAMETER. The firmware now imports QEMU's ACPI tables via fw_cfg, preserves the XSDT pointer, and registers the RSDP with EFI. The 0xc0000225 screen disappeared. With QEMU virtualization enabled, the loader completed ExitBootServices and Windows reached user space. The new GOP exposes a separate 1080 × 2160 BGRA framebuffer at 0x91000000. These tables and graphics settings describe a virtual machine.

## Reproduce in this WSL installation

Run from the Windows project directory under WSL. The script uses QEMU 10.2.1 with no network or host disks attached. It scans a temporary 1020 MiB guest snapshot in /dev/shm and writes logs, process evidence and two framebuffers to the existing D: staging directory, replacing earlier captures with the same names.

    export POS=$PWD
    cd /var/tmp/vince-peq
    source ../env-vince
    make vince_efi_defconfig
    make -j8
    bash "$POS/outputs/run-winpe.sh"
    cd "$STAGE"
    cat evidence.txt

For a fresh build, apply winpe-qemu.patch to clean U-Boot e50b1e8715011def8aff1588081a2649a2c6cd47 and copy outputs/mbr.bin into the build directory. The existing /var/tmp/vince-peq already includes the patch. To use the supplied binary instead, copy winpe-qemu.bin as u-boot.bin alongside mbr.bin in a separate directory and run the script from there.

## Media

The test ISO was Windows 10 IoT Enterprise LTSC 2021 ARM64. Its verified SHA-256 is D265DF49B30A1477D010C79185A7BC88591A1BE4B3EB690C994BED828EA17C00. The signature check covered Boot Manager only. The existing pe640.fat was created in the staging directory from prepare-winpe.py output using the following commands on a new file.

    truncate -s 640M pe640.fat
    mformat -F -i pe640.fat -v VINCEPE ::
    mcopy -i pe640.fat -s media/* ::

The first memory check in pe-evidence.txt came from the console-only build. The scan infers process records from matching kernel structures and does not test input. A missing RNG protocol warning remains.

The final run reached Windows Setup language selection. See windows-qemu.png, setup-evidence.txt and setup-serial.log. No interaction or installation was tested.
