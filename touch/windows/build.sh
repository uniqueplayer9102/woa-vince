#!/bin/bash
set -eu
src=$(realpath "$(dirname "$0")")
out=${1:?provide output directory}
mkdir -p "$out"
cd "$out"
lib() {
	local dll=$1
	shift
	printf 'LIBRARY %s.dll\nEXPORTS\n' "$dll" > "$dll.def"
	printf '%s\n' "$@" >> "$dll.def"
	lld-link-21 /lib /machine:arm64 /def:"$dll.def" /out:"$dll.lib"
}
lib kernel32 ExitProcess CloseHandle GetLastError Sleep GetFirmwareEnvironmentVariableW \
	CreateThread QueryPerformanceCounter QueryPerformanceFrequency GetSystemTimes \
	GetActiveProcessorCount GlobalMemoryStatusEx AcquireSRWLockExclusive ReleaseSRWLockExclusive
lib user32 SendInput CreateWindowExW SetWindowTextW GetMessageW DispatchMessageW \
	SetTimer ShowWindow SendMessageW
lib gdi32 CreateFontW
lib advapi32 OpenProcessToken LookupPrivilegeValueW AdjustTokenPrivileges
clang-21 --target=aarch64-pc-windows-msvc -Oz -ffreestanding -fno-stack-protector -Wall -Werror -c "$src/bridge.c" -o bridge.obj
lld-link-21 /machine:arm64 /entry:start /subsystem:windows /nodefaultlib /out:VinceTouch.exe bridge.obj kernel32.lib user32.lib advapi32.lib gdi32.lib
