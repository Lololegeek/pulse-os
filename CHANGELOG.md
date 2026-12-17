# Changelog

All notable PulseOS changes are documented here.

The project follows semantic versioning once interfaces become stable enough for it to be meaningful. Pre-1.0 releases may still make breaking changes.

## [Unreleased]

### Added

- Public open-source project scaffolding and contribution policies.
- GitHub Actions ISO/OCI build and release pipeline.
- Native C++20 `pulse-perfd` performance daemon and `libpulseos` process-policy library.
- Multi-stage native build integrated into the bootc image and CI verification.
- PulseOS x86_64 kernel capability fragment for BPF and `sched_ext`.
- Experimental `pulse-scx` C/BPF scheduler core with a benchmark-first rollout policy.
- Native architecture and kernel/scheduler documentation.
- `libpulseos` unit tests, run by `make verify`, CI and the image build.
- `scripts/check-iso.sh`: static checks of the generated installer ISO, run by both ISO workflows.
- `scripts/smoke-iso-qemu.sh`: boots the ISO to the Anaconda installer under QEMU/KVM in the Build ISO workflow.
- VMware testing instructions for the installer ISO.

### Changed

- The system performance service now runs `pulse-perfd` instead of the shell implementation.
- Removed the unavailable Fedora 44 `mesa-vdpau-drivers` package from the image definition.
- `pulse-perfd` now tunes every thread of a game, including threads started later, instead of only its main thread.
- Bumped `actions/checkout` and `actions/upload-artifact` to v7.

### Fixed

- Installer ISO builds failed because `iso.yaml` set `grub2.default` to a string.
- The installer now installs the embedded payload from `containers-storage:` instead of trying to pull a `localhost/` image from a registry, so installs work offline.
- The installer initramfs now includes `dmsquash-live`, needed to boot the live ISO.
- The live installer froze at boot (SELinux denied systemd on the unlabelled squashfs); the installer environment now runs SELinux permissive.
- `pulse-perfd` could not see the per-user GameMode marker because `ProtectHome=true` hid `/run/user`.
- Release image signing failed because Cosign could not read Podman's root credentials; the pushed digest is now signed.
- README and build docs no longer say that pushes to `main` build and publish images.

## [0.1.0] - 2026-09-06

### Added

- Fedora 44 bootc operating-system image.
- Gamescope + Steam Gaming Mode and KDE Plasma desktop mode.
- Proton, GameMode, `scx_lavd`, PipeWire, zram and gaming configuration.
- Atomic update helper and reversible gaming performance agent.
- Anaconda/image-builder installer source.
- Separate NVIDIA image build definition.
