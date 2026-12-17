# Testing and benchmarking PulseOS

Performance claims must be reproducible. PulseOS prioritizes frame pacing and tail latency, not only average FPS.

## Minimum functional test

Before a release candidate:

1. build the bootc image and installer ISO;
2. boot the installer on UEFI hardware/VM;
3. complete an install with a normal user;
4. boot Gaming Mode;
5. switch to Desktop Mode and back;
6. verify networking, audio and controller input;
7. run `pulseosctl doctor`;
8. stage an OS update and reboot into it;
9. verify the previous deployment remains selectable/rollback-capable.

## Test the ISO in VMware

Get an ISO from **Actions -> Build ISO** (see [BUILDING.md](BUILDING.md#build-with-github-actions)) and check it first. In Windows PowerShell:

```powershell
Get-FileHash -Algorithm SHA256 .\PulseOS-Gaming-*.iso
Get-Content .\PulseOS-Gaming-*.iso.sha256
```

The two hashes must match.

VM settings known to fit the installer (VMware Workstation / Player):

- guest OS: **Linux, Fedora 64-bit** (or "Other Linux 6.x kernel 64-bit");
- firmware: **UEFI** (*VM Settings -> Options -> Advanced -> Firmware type*), Secure Boot **off** while PulseOS is alpha;
- at least 4 vCPUs, 8 GB RAM and a 64 GB disk;
- *Display -> Accelerate 3D graphics* on, otherwise Plasma and Gamescope run on software rendering.

Boot the ISO and pick **Install PulseOS Gaming**. If the installer screen stays black, reboot and pick **Install PulseOS (basic graphics)**.

Gaming Mode may not start on VMware's virtual GPU. `pulseos-session` then falls back to the Plasma desktop on its own, which is expected in a VM. Use `pulseosctl doctor` to see what the VM provides, and do not use VM results for performance claims.

## Gaming benchmark methodology

Keep constant:

- BIOS/UEFI version and settings;
- CPU/RAM clocks;
- GPU firmware/VBIOS;
- game version and save/benchmark scene;
- graphics settings and resolution;
- display refresh/VRR configuration;
- ambient/thermal starting conditions where practical.

Record:

- average FPS;
- 1% low FPS or p99 frametime;
- 0.1% low/p99.9 when the tool is reliable enough;
- frametime plot and stutter count;
- CPU/GPU utilization and clocks;
- CPU/GPU temperatures and power;
- shader-cache state (cold vs warm);
- Proton version for Windows games.

Use at least three comparable runs for normal benchmark claims. Do not silently discard an inconvenient run; explain an outlier and the rule used to exclude it.

## Comparing distributions

A fair SteamOS/Bazzite/CachyOS/Fedora/Windows comparison should use the closest practical kernel/driver/game versions and identical firmware/BIOS/game settings. When exact parity is impossible, document the difference rather than hiding it.

## Latency

Software frametime is not the same as end-to-end input latency. When making click-to-photon claims, use appropriate external measurement hardware or clearly label software-only proxies.
