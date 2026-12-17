#!/usr/bin/env bash
# Static sanity checks for a generated PulseOS installer ISO.
#
# These catch the mistakes that make an ISO unbootable before anyone spends
# time in a VM: a volume label that no longer matches inst.stage2=LABEL=, boot
# menu entries pointing at a kernel/initrd that is not on the image, or a
# missing UEFI boot path. It does not boot the ISO.
set -euo pipefail

iso="${1:?usage: check-iso.sh <file.iso> [expected-volume-label]}"
expected_label="${2:-PulseOS-Installer}"
min_size_mib="${PULSEOS_ISO_MIN_MIB:-500}"

fail=0
say() { printf '%-58s %s\n' "$1" "$2"; }
bad() { say "$1" "$2"; fail=1; }

if ! command -v xorriso >/dev/null 2>&1; then
  echo "xorriso is required (apt install xorriso / dnf install xorriso)" >&2
  exit 2
fi
if [[ ! -s "$iso" ]]; then
  echo "ISO not found or empty: $iso" >&2
  exit 2
fi

size_mib=$(( $(stat -c %s "$iso") / 1024 / 1024 ))
if (( size_mib >= min_size_mib )); then
  say "size (${size_mib} MiB)" OK
else
  bad "size (${size_mib} MiB < ${min_size_mib} MiB)" FAIL
fi

volume_id="$(xorriso -indev "$iso" -pvd_info 2>/dev/null |
  sed -n 's/^Volume Id *: *//p' | sed 's/[[:space:]]*$//' | head -1)"
if [[ "$volume_id" == "$expected_label" ]]; then
  say "volume label ($volume_id)" OK
else
  bad "volume label ('$volume_id', boot menu expects '$expected_label')" FAIL
fi

# One path per line, without xorriso's quoting.
files="$(xorriso -indev "$iso" -find / -type f 2>/dev/null | sed "s/^'//; s/'\$//")"

require_file() {
  local path="$1" why="$2"
  if grep -qxF "$path" <<<"$files"; then
    say "$path" OK
  else
    bad "$path ($why)" MISSING
  fi
}

# These paths are hard-coded in installer/Containerfile's iso.yaml boot entries.
require_file /images/pxeboot/vmlinuz 'kernel used by the boot menu'
require_file /images/pxeboot/initrd.img 'initrd used by the boot menu'

if grep -qixF /EFI/BOOT/BOOTX64.EFI <<<"$files"; then
  say '/EFI/BOOT/BOOTX64.EFI' OK
else
  bad '/EFI/BOOT/BOOTX64.EFI (UEFI boot loader)' MISSING
fi

if grep -qxE '/images/install\.img|/LiveOS/squashfs\.img' <<<"$files"; then
  say 'Anaconda stage2 image' OK
else
  bad 'Anaconda stage2 image (images/install.img or LiveOS/squashfs.img)' MISSING
fi

boot_report="$(xorriso -indev "$iso" -report_el_torito plain 2>/dev/null || true)"
if grep -q 'UEFI' <<<"$boot_report"; then
  say 'El Torito UEFI boot entry' OK
else
  bad 'El Torito UEFI boot entry' MISSING
fi
if grep -q 'BIOS' <<<"$boot_report"; then
  say 'El Torito BIOS boot entry' 'OK (legacy BIOS VMs can boot it)'
else
  say 'El Torito BIOS boot entry' 'ABSENT (use UEFI firmware in the VM)'
fi

if (( fail != 0 )); then
  echo >&2
  echo "ISO layout (first 80 files):" >&2
  head -80 <<<"$files" >&2
  echo "El Torito report:" >&2
  printf '%s\n' "$boot_report" >&2
fi

exit "$fail"
