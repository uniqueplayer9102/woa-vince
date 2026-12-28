/*
 * Intel ACPI Component Architecture
 * AML/ASL+ Disassembler version 20250404 (64-bit version)
 * Copyright (c) 2000 - 2025 Intel Corporation
 * 
 * Disassembly of XSDT.dat
 *
 * ACPI Data Table [XSDT]
 *
 * Format: [HexOffset DecimalOffset ByteLength]  FieldName : FieldValue (in hex)
 */

[000h 0000 004h]                   Signature : "XSDT"    [Extended System Description Table]
[004h 0004 004h]                Table Length : 0000003C
[008h 0008 001h]                    Revision : 01
[009h 0009 001h]                    Checksum : B8
[00Ah 0010 006h]                      Oem ID : "VINCE "
[010h 0016 008h]                Oem Table ID : "MSM8953 "
[018h 0024 004h]                Oem Revision : 00000001
[01Ch 0028 004h]             Asl Compiler ID : "VINC"
[020h 0032 004h]       Asl Compiler Revision : 00000001

[024h 0036 008h]       ACPI Table Address   0 : 0000000070123080
[02Ch 0044 008h]       ACPI Table Address   1 : 00000000701231C0
[034h 0052 008h]       ACPI Table Address   2 : 00000000701234C0

Raw Table Data: Length 60 (0x3C)

    0000: 58 53 44 54 3C 00 00 00 01 B8 56 49 4E 43 45 20  // XSDT<.....VINCE 
    0010: 4D 53 4D 38 39 35 33 20 01 00 00 00 56 49 4E 43  // MSM8953 ....VINC
    0020: 01 00 00 00 80 30 12 70 00 00 00 00 C0 31 12 70  // .....0.p.....1.p
    0030: 00 00 00 00 C0 34 12 70 00 00 00 00              // .....4.p....
