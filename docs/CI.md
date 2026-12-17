# CI/CD

PulseOS uses GitHub Actions so the complete OS can be built without requiring every contributor to run Linux locally.

## Verify workflow

`.github/workflows/verify.yml` runs on pushes and pull requests. It performs:

- Bash syntax validation;
- Python bytecode compilation;
- the native C++ build and its `libpulseos` unit tests (CTest);
- ShellCheck;
- required-file validation;
- the PulseOS unsafe-tuning scan;
- a fixed-credential scan.

## Build ISO workflow

`.github/workflows/build-iso.yml` is started by hand (**Actions -> Build ISO -> Run workflow**) on any branch. It publishes nothing. It:

- builds the base bootc image and the Anaconda installer environment with rootful Podman;
- generates the installer ISO with osbuild Image Builder;
- checks the ISO with `scripts/check-iso.sh` (volume label, kernel and initrd paths used by the boot menu, UEFI boot files);
- calculates SHA-256 and uploads the ISO and checksum as a workflow artifact kept for 14 days;
- boots the ISO's kernel and initrd under KVM with `scripts/smoke-iso-qemu.sh` and waits for Anaconda to start. This runs after the upload, so a failed boot still leaves the ISO to inspect.

Use it to get an ISO for VMware or QEMU testing from a branch before merging.

## Build PulseOS workflow

`.github/workflows/build-image.yml` is the release pipeline. It runs on:

- version tags matching `v*`;
- manual `workflow_dispatch` runs.

It builds the same image and ISO as **Build ISO**, but also publishes and signs the OCI image, and creates a GitHub Release for tags.

### OCI channels

A successful manual run on `main` publishes:

```text
ghcr.io/lololegeek/pulse-os:<full-git-sha>
ghcr.io/lololegeek/pulse-os:edge
```

A successful version-tag build additionally publishes:

```text
ghcr.io/lololegeek/pulse-os:<version>
ghcr.io/lololegeek/pulse-os:stable
```

The pushed image digest is signed keylessly with Cosign using GitHub Actions OIDC.

## GitHub Releases

A `vX.Y.Z` tag causes the build workflow to create/update the corresponding GitHub Release and attach:

- the installer ISO;
- the SHA-256 checksum file.

## Package visibility

GHCR container packages may require a one-time visibility configuration in GitHub Packages. Before telling users to install from an ISO that tracks `edge` or `stable`, verify that an unauthenticated client can pull the corresponding image.

## Why the ISO job uses privileged containers

osbuild/Image Builder must create filesystems, loop devices and bootable image structures. The CI therefore executes Image Builder in its documented privileged-container pattern and shares the rootful Podman container store so the locally-built bootc payload can be embedded in the ISO.
