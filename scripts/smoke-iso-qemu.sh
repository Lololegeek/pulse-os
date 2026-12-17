#!/usr/bin/env bash
# Boot the installer ISO in QEMU and wait until Anaconda starts.
#
# The kernel and initrd are taken from the ISO and booted directly with a
# serial console, so the test can read the boot log. This proves that the
# kernel boots, the initramfs finds the ISO by its label, mounts the stage2
# image and reaches the installer. It does not exercise the GRUB menu or
# firmware boot path (check-iso.sh covers the files those need) and does not
# run an installation.
set -euo pipefail

iso="${1:?usage: smoke-iso-qemu.sh <file.iso> [timeout-seconds]}"
timeout_s="${2:-900}"
label="${PULSEOS_ISO_LABEL:-PulseOS-Installer}"
extra_args="${PULSEOS_SMOKE_EXTRA_ARGS:-}"

for command in qemu-system-x86_64 xorriso; do
  command -v "$command" >/dev/null 2>&1 || { echo "$command is required" >&2; exit 2; }
done
[[ -s "$iso" ]] || { echo "ISO not found or empty: $iso" >&2; exit 2; }

work="$(mktemp -d)"
qemu_pid=""
# shellcheck disable=SC2317  # invoked through the EXIT trap
cleanup() {
  if [[ -n "$qemu_pid" ]] && kill -0 "$qemu_pid" 2>/dev/null; then
    kill "$qemu_pid" 2>/dev/null || true
    wait "$qemu_pid" 2>/dev/null || true
  fi
  rm -rf "$work"
}
trap cleanup EXIT

xorriso -osirrox on -indev "$iso" \
  -extract /images/pxeboot/vmlinuz "$work/vmlinuz" \
  -extract /images/pxeboot/initrd.img "$work/initrd.img" >/dev/null 2>&1

accel=(-machine q35 -cpu max)
if [[ -r /dev/kvm && -w /dev/kvm ]]; then
  accel=(-machine "q35,accel=kvm" -cpu host)
else
  echo "warning: /dev/kvm unavailable, using slow software emulation" >&2
fi

log="$work/serial.log"
: > "$log"

qemu-system-x86_64 "${accel[@]}" \
  -smp 4 -m 6144 \
  -display none -monitor none -no-reboot \
  -serial "file:$log" \
  -drive "file=$iso,media=cdrom,readonly=on" \
  -kernel "$work/vmlinuz" -initrd "$work/initrd.img" \
  -append "inst.stage2=hd:LABEL=${label} console=ttyS0,115200 inst.text rd.shell=0 systemd.show_status=1 ${extra_args}" \
  -nic user,model=virtio-net-pci &
qemu_pid=$!

# Anaconda prints one of these once the installer environment is up.
success='Starting installer, one moment|anaconda [0-9.]+ (for .* )?started|Starting Anaconda|Started anaconda'
failure='Kernel panic|Freezing execution|Entering emergency mode|dracut-initqueue.*timeout|Could not boot|Warning: /dev/root does not exist|Failed to mount.*LiveOS'

status=1
start=$SECONDS
while (( SECONDS - start < timeout_s )); do
  if grep -Eq "$success" "$log"; then
    status=0
    break
  fi
  if grep -Eq "$failure" "$log"; then
    status=1
    break
  fi
  if ! kill -0 "$qemu_pid" 2>/dev/null; then
    echo "QEMU exited before the installer started" >&2
    break
  fi
  sleep 5
done

elapsed=$(( SECONDS - start ))
if (( status == 0 )); then
  printf 'Installer reached in %ss:\n' "$elapsed"
  grep -Em3 "$success" "$log" | tr -d '\r'
else
  if (( elapsed >= timeout_s )); then
    echo "Timed out after ${timeout_s}s waiting for the installer" >&2
  else
    echo "Boot failed after ${elapsed}s" >&2
  fi
  echo '--- last 120 lines of the serial console ---' >&2
  tail -n 120 "$log" | tr -d '\r' >&2
fi
exit "$status"
