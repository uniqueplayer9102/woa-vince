# Vince touchscreen hardware

## Tested handset

OrangeFox recovery identified **Synaptics DSX at 7-bit I2C address 0x20**. The bound client was `3-0020`, input device `synaptics_dsx` on `event1`, with ten slots and inclusive X/Y maxima 1079 and 2159. The panel was identified as Tianma. The live boot arguments selected `mdss_dsi_td4310_fhdplus_video_e7`. Input event numbers can change on reboot. Use the bound client and input name for identification.

## Wiring

| Resource | Evidence |
|---|---|
| Controller | BLSP1 QUP3, I2C v2.2.1, base 0x078b7000, span 0x600, GIC SPI 97 (INTID 129). |
| Bus | TLMM GPIO10 and GPIO11 on blsp_i2c3. The recovery DT requests 19.2 MHz input and 400 kHz output. The GCC clocks are BLSP1_QUP3_I2C_APPS and BLSP1_AHB. |
| IRQ | TLMM GPIO65. Recovery reports a level interrupt. DSX irq-on-state is 0 and irq-gpio flags are 0x2008. The generic DT interrupt specifier instead says falling edge. Check the effective configuration before enabling interrupts. This is separate from QUP SPI 97. |
| Reset | GPIO64, active low for DSX. Recovery DT specifies a 20 ms pulse, 200 ms reset delay and 200 ms power delay. |
| Supplies | Recovery DT vdd-supply resolves to PM8953 L10 at 2.85 V and avdd-supply to L6 at 1.8 V. Linux also uses the names VDD and VIO. Preserve working regulator state until sequencing is verified. |

The same recovery device tree lists Synaptics Lansi at 0x70 and Novatek at 0x62. These are alternatives for other builds of the phone. The Synaptics 0x2c property is a separate bootloader address. For this handset use the normal DSX client at 0x20. Discover the RMI function table, report layout and product ID at runtime before assuming F12 offsets. Panel identity and the Linux input ranges do not establish the precise touch IC revision or raw packet format.

## Sources

- OrangeFox on the tested phone, bound I2C device, input capabilities and IRQ state. Its live device tree contains `/soc/i2c@78b7000/synaptics_dsx@20`, sibling variants, TLMM and PM8953 regulator nodes. Full device dumps are excluded.
- [MSM8953 downstream community Linux SoC definition](https://github.com/msm8953-mainline/linux/blob/v6.11.1-r0/arch/arm64/boot/dts/qcom/msm8953.dtsi) for QUP3 clocks, IRQ and pinmux.
- [Vince board definition](https://github.com/msm8953-mainline/linux/blob/v6.11.1-r0/arch/arm64/boot/dts/qcom/msm8953-xiaomi-vince.dts) and [Xiaomi common definition](https://github.com/msm8953-mainline/linux/blob/v6.11.1-r0/arch/arm64/boot/dts/qcom/msm8953-xiaomi-common.dtsi). The board file disables both Novatek and the common RMI4 node by default. Its Novatek reset polarity does not describe the Synaptics handset.

## Physical v23 test

Recovery exposed page-zero descriptors at 0xe9 (F34), 0xe3 (F01, data 0x04) and 0xdd (F12, query 0x4c, control 0x13, data 0x06). Query 8 indicated Data1 without Data0. Control 28 read 0xff. A six-byte read at 0x06 returned 01 d6 01 1c 05 49 for a finger at (470,1308) and all zeros on release.

The owner confirmed single-finger drawing in the standalone v23 RAM test. It configures the clock, pins and reset, checks these descriptors and polls the first contact. This assumes the inherited power rails are on. It runs for about four minutes and stops before storage access. Hold Power and Volume Down to return to Fastboot. This test does not launch Windows.

The standalone patch in outputs is based on the same U-Boot revision as v22. The copies under touch/firmware and touch/rmi are for ongoing development. Run the decoder checks with cc -Wall -Wextra -Werror touch/rmi/test.c -o /tmp/rmi-test && /tmp/rmi-test.
