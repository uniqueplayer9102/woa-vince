#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
cd build
lib() {
    local name=$1
    shift
    printf 'LIBRARY %s.dll\nEXPORTS\n' "$name" > "$name.def"
    printf '%s\n' "$@" >> "$name.def"
    lld-link-21 /lib /machine:arm64 /def:"$name.def" /out:"$name.lib"
}
lib kernel32 ExitProcess
lib user32 MessageBoxW
lib gdi32 D3DKMTEnumAdapters2 D3DKMTQueryAdapterInfo D3DKMTCloseAdapter
lib cfgmgr32 CM_Get_Device_ID_ListW CM_Locate_DevNodeW CM_Get_DevNode_Status CM_Get_First_Log_Conf CM_Get_Next_Res_Des CM_Get_Res_Des_Data CM_Free_Res_Des_Handle CM_Free_Log_Conf_Handle
clang-21 -DGPU29 --target=aarch64-pc-windows-msvc -Oz -ffreestanding -fno-stack-protector -Wall -Wextra -Werror -c ../probe.c -o probe.obj
lld-link-21 /machine:arm64 /entry:start /subsystem:windows /nodefaultlib /out:VinceGPU.exe probe.obj kernel32.lib user32.lib gdi32.lib cfgmgr32.lib
file VinceGPU.exe
