# GPU acceleration on Vince: could freedreno help?

Short answer: **not for Windows, and not as a drop-in for this U-Boot port.** freedreno is a
Linux kernel DRM/KMS driver plus a Mesa userspace driver for Qualcomm Adreno GPUs. Neither
piece runs inside U-Boot, and neither piece gives Windows a graphics driver. This note records
what the hardware and the current tree actually offer, and the realistic paths in order of
effort.

## What freedreno is

- **Kernel side:** `drivers/gpu/drm/msm` in Linux (`msm` DRM/KMS driver), with Adreno support
  for a2xx through a6xx (the GPU command processor, ringbuffers, IOMMU/SMMU, power domains,
  firmware loading via `qcom_mdt_loader`). It is a Linux device-model driver: it needs the
  Linux DRM core, `clk`/`regulator`/`pm` frameworks, `iommu`, `rpmsg`/`smem` for some
  generations, and the GPU microcode (`a5xx_*.mbn`) loaded from the filesystem.
- **Userspace side:** the `freedreno` Gallium driver in Mesa (plus `freedreno_ir3` for a5xx
  and newer), used by Linux graphics stacks (Weston, X11, etc.).
- **Not present here:** U-Boot is a bootloader with its own driver model, no DRM core, no
  IOMMU framework for MSM, no GPU microcode loader, and no user space. Porting `msm` would
  mean re-implementing a large fraction of the Linux DRM/PM/IOMMU stack, not "porting a
  driver".

## What the current tree has

- U-Boot v2025.10 has **no `drivers/gpu` directory** and **no MSM/Adreno entry in
  `drivers/video/`** (checked the `drivers/` and `drivers/video/` listings at tag v2025.10:
  the tree has `simplefb.c`, `efi.c`, panel/DSI bridge drivers and SoC-specific display
  drivers for other vendors, but nothing for MSM DRM or Adreno).
- What works on Vince today is the **linear framebuffer**: the inherited bootloader display
  stays in packed BGR888 at `0x90001000`, stride 3240, and v19+ switches RGB0 to XRGB8888 at
  `0x90800000`, stride 4320, which Windows consumes through the GOP memory device path.
  There is no GPU command submission, no blitter, no hardware cursor and no 2D/3D engine use.
- For the Windows side, U-Boot is gone after `ExitBootServices`. Anything a GPU driver does
  in U-Boot is only visible to firmware diagnostics, never to Windows Setup.

## Realistic paths, in order of effort

1. **Keep the linear framebuffer, improve only the display path (days).** No GPU. Possible
   work: verify the XRGB8888 mode against the panel's actual timing, measure refresh and
   memory bandwidth, and see whether any 2D copy in U-Boot is even needed. This is the only
   path that fits the current port's scope.
2. **Use the Adreno only inside U-Boot for diagnostics (weeks, high risk).** There is no
   existing U-Boot Adreno driver to enable. A minimal "does the GPU answer" probe (clock and
   power rail already inherited, read the GPU ID registers at the Adreno base, check the SMMU
   state) is feasible as a diagnostic; a full command-processor ringbuffer is a research
   project. It would not accelerate Windows.
3. **GPU acceleration inside Windows (months, different project).** Windows does not use
   freedreno. It needs a **WDDM display miniport (KMD) + user-mode driver (UMD)** for Adreno
   506 on MSM8953, matching the Windows 10 ARM64 build and the PE environment. Qualcomm ships
   such drivers for SoCs it supports on Windows on ARM; community WOA efforts have brought up
   some Adreno generations on other phones, but I have not verified that any MSM8953/Adreno
   506 Windows driver exists or is redistributable. Without that, Windows falls back to the
   basic framebuffer (which is what Setup already uses), and desktop composition will stay on
   the CPU.

## First experiment (cheap, pass/fail)

Before any GPU work, confirm the display baseline is solid and capture the facts a later
driver would need:

- **Probe (U-Boot diagnostic):** read the Adreno 506 identity/status registers and the GPU
  clock/regulator state inherited from the bootloader; print them next to the existing GOP
  diagnostics. *Pass:* plausible ID and non-zero clock; *fail:* bus fault/hang, in which case
  stop. This is safe only if the inherited power state is already on, as with the touch
  controller; do not touch PMIC rails.
- **Display measurement:** record the actual scanout format, stride and refresh the panel is
  running at under Windows PE, so any future KMD has a known-good mode.
- **Risks to respect:** SMMU/IOMMU programming (a wrong stream mapping can fault the whole
  bus), GPU microcode licensing (cannot be shipped in this repository), power collapse
  during Setup, and the fact that any change here touches memory reservations already
  documented in `outputs/vince-next.md`.

## Sources

- U-Boot v2025.10 tree listings: <https://github.com/u-boot/u-boot/tree/v2025.10/drivers>
  and <https://github.com/u-boot/u-boot/tree/v2025.10/drivers/video> (no `gpu` directory,
  no MSM/Adreno video driver; `simplefb.c` and `efi.c` are the generic framebuffer paths).
- freedreno project pages: <https://gitlab.freedesktop.org/mesa/mesa/-/tree/main/src/gallium/drivers/freedreno>
  and the Linux `msm` DRM driver: <https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/gpu/drm/msm>.
- MSM8953 display notes in this repository: `outputs/vince-next.md`, `outputs/vince-hardware.md`.
- Working GPU experiments next to this repository in `work/vince-gpu`: an ARM64 WinPE
  adapter inventory (`probe.c`, mock-tested in `test.c`), an offline A5xx PM4 packet
  inspector, a DTB GPU profile extractor and an import checker. See its own README.

Marked uncertain: whether any redistributable Windows 10 ARM64 Adreno 506 driver exists for
MSM8953, and the exact GPU register map for the Adreno 506 in this handset's bootloader state.
