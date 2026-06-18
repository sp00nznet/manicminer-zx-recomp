# manicminer-zx-recomp

**Manic Miner (Matthew Smith, 1983) — the ZX Spectrum classic, statically
recompiled to native C.**

Guide Miner Willy through twenty caverns, collect the flashing keys, dodge the
Poisonous Pansies and the Manic Mining Robots, and mind the Solar Power
Generator. *Manic Miner* is the game that defined the Spectrum platformer — and
it's a near-perfect recompilation target: a self-contained machine-code program
that does *everything* itself (no ROM calls in the reachable code), so it
recompiles to **pure native C**.

It's built on [**zxrecomp**](https://github.com/sp00nznet/zxrecomp), the reusable
ZX Spectrum (Z80) recompilation toolkit, vendored here as a git submodule.

> **No game data here.** The `.z80`/`.sna` snapshot is `.gitignore`d — bring your
> own copy that you legally own. The recompiled C is the output you generate.

## Status — it renders, fully recompiled

Booted from its cold-start entry (`$8400`) on the zxrecomp runtime, Manic Miner
runs **fully recompiled — 4,000,000 dispatches, zero interpreter fallback** — and
draws its iconic title screen in colour, straight out of the Spectrum's
attribute display:

![Manic Miner title screen](screenshots/mm.png)

- ✅ **Recompiled** — `z80recomp emit … 0x8400` turns Manic Miner into **409
  `zx_func_<addr>` C functions** (`games/manicminer/generated/recomp_funcs.c`),
  compiled straight into the host. **Zero external refs** — no ROM dependency.
- ✅ **Renders in colour** — the host loads the snapshot's 48K RAM, boots from
  `$8400`, fires the 50 Hz interrupt, and reads out the ULA screen (interleaved
  256×192 bitmap + ink/paper/bright attributes) through the 16-colour palette.
- 🚧 **Playable** — wire the keyboard (the half-row matrix on port `$FE`) and the
  beeper, then an SDL window: Q/A up-down, O/P left-right, SPACE to jump.

## Building & running

```powershell
git clone --recursive https://github.com/sp00nznet/manicminer-zx-recomp
cd manicminer-zx-recomp
cmake -S . -B build; cmake --build build --config Release

# recompile a Manic Miner .z80 you own, then rebuild with it:
.\build\zxrecomp\tools\z80recomp\Release\z80recomp.exe emit "Manic Miner.z80" games\manicminer\generated manicminer 0x8400
cmake -S . -B build -DMANICMINER_HAVE_RECOMP=ON; cmake --build build --config Release
.\build\Release\manicminer.exe "Manic Miner.z80" 0x8400 --shot shot.bmp
```

## Layout

```
zxrecomp/                       the toolkit (git submodule)
games/manicminer/
  src/host.c                    load the snapshot + run the recompiled game
  generated/recomp_funcs.{c,h}  the recompiled C (you generate it; gitignored)
scripts/extract.ps1             pull a .z80 off an archive you own
```

## Legal

The recompiled C and the host are original work, MIT-licensed. **No Manic Miner
snapshot or Spectrum ROM is included.** *Manic Miner* is by Matthew Smith /
Software Projects; this is an independent, non-commercial preservation project.
The screenshot is of the recompiled game running. Built on
[**zxrecomp**](https://github.com/sp00nznet/zxrecomp).
