set -eu
fat=${STAGE:?Set STAGE to an absolute staging directory}/pe640.fat
(sleep 20; echo 'info registers'; echo 'pmemsave 0x90001000 6998400 pe.raw'; sleep 1; echo quit) | timeout 50 qemu-system-aarch64 -machine virt -cpu cortex-a53 -m 2304 -nodefaults -nic none -display none -serial file:trace.log -monitor stdio -device loader,file=u-boot.bin,addr=0x41000000,cpu-num=0,force-raw=on -device loader,file=mbr.bin,addr=0x9ff00000,force-raw=on -device loader,file=$fat,addr=0xa0000000,force-raw=on > monitor.log
grep 'PC=' monitor.log
cp pe.raw "$POS/work/pe.raw"
