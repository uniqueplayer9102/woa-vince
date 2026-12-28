# Windows PE media for Vince

Run this from the workspace root with Python 3.10 or newer. The script uses only the standard library on Windows and Linux. It accepts a finished Microsoft UDF image or a directory containing the extracted media. It opens files read-only and never mounts the ISO or communicates with the phone.

```powershell
$iso = Join-Path $HOME 'Downloads\en-us_windows_10_iot_enterprise_ltsc_2021_arm64_dvd_e8d4fc46.iso'
Get-FileHash -Algorithm SHA256 -LiteralPath $iso
python outputs/prepare-winpe.py $iso
python outputs/prepare-winpe.py $iso --out ./stage
```

Compare the ISO hash with a trusted publisher reference before booting any third-party copy. The manifest contains local file hashes and cannot establish authenticity.

With WSL, use `python3` and the corresponding `/mnt/c/Users/<user>/Downloads/...` and `${STAGE:?Set STAGE to an absolute staging directory}` paths. The first invocation checks the media and reports the size. The second requires a new directory and at least the estimated size plus 64 MiB of free host storage.

## What gets checked

- ARM64 PE32+ EFI application headers, including `EFI/Boot/bootaa64.efi`.
- The UEFI BCD hive header and UTF-16 references to `sources/boot.wim` and `boot/boot.sdi`.
- SDI magic, WIM resource bounds, image count and boot index.

The UDF reader handles 2048-byte blocks, a single physical partition and ordinary file extents. For other layouts use the extracted directory. The checks do not parse the full BCD object graph or decompress the WIM to validate its contents or architecture.

## Output and remaining work

The new directory contains `manifest.json` and a lowercase `media/` tree for a case-insensitive FAT filesystem. It includes the ARM64 fallback loader, Microsoft EFI boot files, fonts and resources, SDI and boot WIM. It skips the installation image. Keep the manifest outside the boot volume.

This is a staging tree. A RAM boot still needs a FAT volume exposed to EFI, enough addressable RAM for that volume and the expanded Windows PE image, and firmware interfaces Windows can use. The 512 MiB diagnostic memory window is not a Windows PE memory plan. Never flash this tree or a raw ISO to the phone.
