# Extract a Manic Miner .z80 from a ZX Spectrum archive you own, then recompile.
# Usage: .\scripts\extract.ps1 "Manic Miner.z80"
param([Parameter(Mandatory=$true)][string]$Snap)
$exe = ".\build\zxrecomp\tools\z80recomp\Release\z80recomp.exe"
& $exe info $Snap
Write-Host "Recompile:  & $exe emit "$Snap" games\manicminer\generated manicminer 0x8400"
