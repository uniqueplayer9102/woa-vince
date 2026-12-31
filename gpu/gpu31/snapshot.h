// SPDX-License-Identifier: GPL-2.0+
extern void vince_mark(unsigned int row, const char *s);

static const char *gpu31_parent(unsigned int cfg)
{
    static const char *const names[] = {
        "XO", "GPLL0", "GPLL3", "GPLL6", "GPLL4", "GPLL0/2", "GPLL6/2", "?"
    };
    return names[(cfg >> 8) & 7];
}

static void gpu31_snapshot(void)
{
    static const struct { unsigned int offset; const char *name; } regs[] = {
        {0x5904c,"CX      "}, {0x5901c,"GX      "}, {0x5b00c,"CLAMP   "},
        {0x59000,"ROOT_CMD"}, {0x59004,"ROOT_CFG"}, {0x59020,"GFX3D   "},
        {0x5f018,"LDO_VREF"}, {0x5f01c,"SW_CTRL "}, {0x5f028,"SW_STAT "}
    };
    unsigned int data[2][9], changed = 0;
    char line[63];

    vince_mark(0,"GPU31 | GFX root and supply | read only");
    for (unsigned int pass = 0; pass < 2; ++pass) {
        for (unsigned int i = 0; i < 9; ++i) {
            unsigned long addr = 0x01800000UL + regs[i].offset;
            snprintf(line,sizeof(line),"Sample %u reading %08lx",pass+1,addr);
            vince_mark(11,line);
            data[pass][i] = readl((void *)addr);
        }
        if (!pass)
            mdelay(100);
    }
    for (unsigned int i = 0; i < 9; ++i) {
        if (data[0][i] != data[1][i])
            changed |= 1u << i;
        snprintf(line,sizeof(line),"%s +%05x   %08x   %08x",
                 regs[i].name,regs[i].offset,data[0][i],data[1][i]);
        vince_mark(i+1,line);
    }
    snprintf(line,sizeof(line),"Root %s  mux %s  HID %02x  changed %03x",
             data[1][3]&1 ? "updating" : (data[1][3]>>31 ? "off" : "on"),
             gpu31_parent(data[1][4]),data[1][4]&31,changed);
    vince_mark(10,line);
    snprintf(line,sizeof(line),"Ready %u BHS ack %u Vref settled %u | WinPE in 30s",
             (data[1][8]>>2)&1,(data[1][8]>>1)&1,(data[1][8]>>4)&1);
    vince_mark(11,line);
    mdelay(30000);
}
