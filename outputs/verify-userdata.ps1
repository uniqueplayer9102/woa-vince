param([Parameter(Mandatory)][string]$s, [Parameter(Mandatory)][string]$Image)
$adb = "adb"
$expected = (Get-FileHash -Algorithm SHA256 -LiteralPath $Image).Hash
if (!((& $adb devices) -match "^$s\s+recovery")) { throw "Vince must be in OrangeFox" }
if ((& $adb -s $s shell getprop ro.product.device).Trim() -ne 'vince') { throw 'Wrong device' }
$hash = & $adb -s $s shell 'p=/dev/block/bootdevice/by-name/userdata; test -b "$p" && dd if="$p" bs=1048576 count=640 2>/dev/null | sha256sum'
if ("$hash" -notmatch '^$expected\s') { throw "Readback did not verify. Result $hash" }
'Verified 640 MiB Windows PE volume on Vince'
