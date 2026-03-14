#!/usr/bin/env bash
set -euo pipefail

pick_cmd() {
  local cmd
  for cmd in "$@"; do
    if command -v "$cmd" >/dev/null 2>&1; then
      echo "$cmd"
      return 0
    fi
  done
  return 1
}

usage() {
  cat <<'USAGE'
Usage: ./build_hypervisor.sh [uefi|legacy]

Modes:
  uefi    Build ELF using src/hypervisor/hv.ld (default)
  legacy  Build x86-64 legacy kernel ELF+BIN for BIOS/legacy stage2 loaders

Env:
  HYPERVISOR_BUILD_MODE   Overrides mode selection
  LEGACY_LINK_ADDR        Link address for legacy mode (default: 0x100000)
USAGE
}

MODE="${HYPERVISOR_BUILD_MODE:-${1:-uefi}}"
if [[ "${MODE}" == "-h" || "${MODE}" == "--help" ]]; then
  usage
  exit 0
fi

mkdir -p build/hypervisor

case "${MODE}" in
  uefi)
    CC="$(pick_cmd clang gcc)" || {
      echo "ERROR: no suitable compiler found (tried: clang gcc)" >&2
      exit 1
    }

    echo "[*] Building hypervisor stub (UEFI mode) with ${CC}..."
    "${CC}" -ffreestanding -nostdlib -fno-pic \
      -T src/hypervisor/hv.ld \
      -o build/hypervisor/hypervisor.elf \
      src/hypervisor/hv.c
    echo "[+] Hypervisor built: build/hypervisor/hypervisor.elf"
    ;;

  legacy)
    CC="$(pick_cmd x86_64-elf-gcc x86_64-linux-gnu-gcc gcc clang)" || {
      echo "ERROR: no suitable compiler found for legacy mode" >&2
      exit 1
    }
    LD_BIN="$(pick_cmd x86_64-elf-ld x86_64-linux-gnu-ld ld ld.lld)" || {
      echo "ERROR: no suitable linker found for legacy mode" >&2
      exit 1
    }
    OBJCOPY_BIN="$(pick_cmd x86_64-elf-objcopy x86_64-linux-gnu-objcopy objcopy llvm-objcopy)" || {
      echo "ERROR: no suitable objcopy found for legacy mode" >&2
      exit 1
    }

    LEGACY_LINK_ADDR="${LEGACY_LINK_ADDR:-0x100000}"
    LEGACY_OBJ="build/hypervisor/hypervisor_legacy.o"
    LEGACY_ELF="build/hypervisor/hypervisor_legacy.elf"
    LEGACY_BIN="build/hypervisor/hypervisor_legacy.bin"

    echo "[*] Building hypervisor (legacy x86-64 mode) with ${CC}/${LD_BIN}..."
    "${CC}" -ffreestanding -m64 -mno-red-zone -fno-stack-protector -fno-pic -nostdlib \
      -c src/hypervisor/hv.c -o "${LEGACY_OBJ}"
    "${LD_BIN}" -nostdlib -Ttext "${LEGACY_LINK_ADDR}" -e hv_entry \
      -o "${LEGACY_ELF}" "${LEGACY_OBJ}"
    "${OBJCOPY_BIN}" -O binary "${LEGACY_ELF}" "${LEGACY_BIN}"

    LEGACY_SIZE="$(wc -c < "${LEGACY_BIN}")"
    LEGACY_SECTORS="$(((LEGACY_SIZE + 511) / 512))"
    echo "[+] Hypervisor built: ${LEGACY_ELF}"
    echo "[+] Legacy payload: ${LEGACY_BIN} (${LEGACY_SIZE} bytes, ${LEGACY_SECTORS} sectors)"
    ;;

  *)
    echo "ERROR: unknown mode: ${MODE}" >&2
    usage >&2
    exit 1
    ;;
esac
