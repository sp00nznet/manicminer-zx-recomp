/* host.c - the Manic Miner host: load the snapshot onto the zxrecomp runtime and
 * run the recompiled game from its RAM entry.
 *
 *   manicminer <game.z80> [entry=0x8400]
 *
 * A .z80/.sna snapshot is the whole 48K machine. We load its RAM into $4000-$FFFF
 * and boot the recompiled game from its cold-start entry ($8400 for Manic Miner).
 * The ULA screen ($4000-$57FF bitmap + $5800-$5AFF attributes) is read out and
 * presented; Manic Miner runs a 50 Hz interrupt for timing, which the host fires.
 *
 * env:  TI_STEPS=<n>  dispatch cap (default 4,000,000)
 *       TI_IRQ=<n>    dispatches between 50 Hz interrupts (default 60000)
 */
#include "zxrecomp/cpu.h"
#include "zxrecomp/mem.h"
#include "zxrecomp/ula.h"
#include "zxrecomp/io.h"
#include "zxrecomp/recomp_rt.h"
#include "zxrecomp/snapshot.h"

#include "decode.h"
#include "interp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(MANICMINER_HAVE_RECOMP)
void manicminer_register_funcs(void);
#else
static void manicminer_register_funcs(void) { }
#endif

/* Write the ULA screen as a scaled 24-bit colour BMP (the 16-colour palette). */
static void write_bmp(const char *path, int scale)
{
    static uint8_t fb[192][256];
    zx_ula_readout(fb);
    int W = 256 * scale, H = 192 * scale;
    int rowsize = (W * 3 + 3) & ~3, imgsize = rowsize * H, filesize = 54 + imgsize;
    FILE *f = fopen(path, "wb");
    if (!f) return;
    uint8_t hdr[54];
    memset(hdr, 0, sizeof hdr);
    hdr[0] = 'B'; hdr[1] = 'M';
    hdr[2]=(uint8_t)filesize; hdr[3]=(uint8_t)(filesize>>8); hdr[4]=(uint8_t)(filesize>>16); hdr[5]=(uint8_t)(filesize>>24);
    hdr[10]=54; hdr[14]=40;
    hdr[18]=(uint8_t)W; hdr[19]=(uint8_t)(W>>8); hdr[22]=(uint8_t)H; hdr[23]=(uint8_t)(H>>8);
    hdr[26]=1; hdr[28]=24;
    fwrite(hdr, 1, 54, f);
    uint8_t *row = (uint8_t *)malloc((size_t)rowsize);
    for (int y = H - 1; y >= 0; y--) {                 /* BMP bottom-up */
        memset(row, 0, (size_t)rowsize);
        int sy = y / scale;
        for (int x = 0; x < W; x++) {
            uint32_t rgb = zx_palette[fb[sy][x / scale] & 0x0F];
            row[x*3+0] = (uint8_t)(rgb & 0xFF);          /* B */
            row[x*3+1] = (uint8_t)((rgb >> 8) & 0xFF);   /* G */
            row[x*3+2] = (uint8_t)((rgb >> 16) & 0xFF);  /* R */
        }
        fwrite(row, 1, (size_t)rowsize, f);
    }
    free(row);
    fclose(f);
}

/* Fire a maskable interrupt (Manic Miner runs IM 1/IM 2 for its 50 Hz timing). */
static void fire_interrupt(void)
{
    if (!zx_cpu.iff1) return;
    zx_cpu.iff1 = zx_cpu.iff2 = 0;
    zx_push16(zx_cpu.pc.w);
    if (zx_cpu.im == 2)
        zx_cpu.pc.w = zx_mem_read16((uint16_t)((zx_cpu.i << 8) | 0xFF));
    else
        zx_cpu.pc.w = 0x0038;                           /* IM 1 vector */
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: manicminer <game.z80> [entry=0x8400]\n"); return 2; }
    uint16_t entry = (uint16_t)(argc > 2 ? strtoul(argv[2], NULL, 0) : 0x8400);

    static uint8_t ram48k[49152];
    zx_regs_t regs;
    if (zx_snapshot_load(argv[1], ram48k, &regs) != 0) {
        fprintf(stderr, "error: cannot load snapshot '%s'\n", argv[1]); return 1;
    }
    zx_mem_init();
    memcpy(zx_ram + 0x4000, ram48k, 49152);             /* RAM image $4000-$FFFF */
    zx_ula_reset();

    /* Cold-boot the game from its RAM entry; carry I/IM/border from the snapshot. */
    memset(&zx_cpu, 0, sizeof zx_cpu);
    zx_cpu.pc.w = entry;
    zx_cpu.sp.w = regs.sp;
    zx_cpu.i = regs.i; zx_cpu.im = regs.im;
    zx_set_border(regs.border);

    z80_interp_install();          /* fallback for any non-recompiled address */
    manicminer_register_funcs();

    uint64_t cap = getenv("TI_STEPS") ? strtoull(getenv("TI_STEPS"), NULL, 0) : 4000000ULL;
    uint64_t irq = getenv("TI_IRQ")   ? strtoull(getenv("TI_IRQ"),   NULL, 0) : 60000ULL;
    printf("loaded %s (%s), boot $%04X\n", argv[1], zx_snapshot_format(), entry);

    uint64_t rec = 0, interp = 0;
    for (uint64_t n = 0; n < cap; n++) {
        if (zx_cpu.halted) { zx_cpu.halted = 0; fire_interrupt(); }
        if (irq && (n % irq) == 0) fire_interrupt();
        uint16_t pc = zx_cpu.pc.w;
        zx_func_t fn = zx_lookup_func(pc);
        if (fn) { fn(); rec++; } else { z80_interp_step(pc); interp++; }
    }

    int lit = 0;
    static uint8_t fb[192][256];
    zx_ula_readout(fb);
    for (int y = 0; y < 192; y++) for (int x = 0; x < 256; x++) lit += fb[y][x] ? 1 : 0;
    printf("dispatch: %llu recompiled, %llu interpreted; screen %d non-zero px\n",
           (unsigned long long)rec, (unsigned long long)interp, lit);

    const char *shot = NULL;
    for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "--shot") && i + 1 < argc) shot = argv[i + 1];
    if (shot) { write_bmp(shot, 3); printf("wrote %s\n", shot); }
    return 0;
}
