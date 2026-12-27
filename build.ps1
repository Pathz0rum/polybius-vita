param([switch]$Replay)
$ErrorActionPreference="Stop"
if(!$env:VITASDK){throw "Set VITASDK first"}
$env:Path="$env:VITASDK\bin;$env:Path"
$out=Join-Path $PSScriptRoot "build"
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $out
try{
$extra=@()
$name="Polybius-1.0-FullTap"
if($Replay){$extra+= "-DREPLAY";$name="Replay"}
arm-vita-eabi-gcc -DVITA @extra -O3 "-Wl,-q" "-Wl,--defsym=__sce_headroom=0x10000" "-Wl,-z,nocopyreloc" -fwrapv -fno-strict-aliasing -Wno-unused-result "$PSScriptRoot/main.c" -o game.elf -lvita2d -lSceAppMgr_stub -lSceSysmem_stub -lSceDisplay_stub -lSceGxm_stub -lSceCommonDialog_stub -lSceSysmodule_stub -lSceCtrl_stub -lSceAudio_stub -lScePgf_stub -lScePvf_stub -lSceIofilemgr_stub -lm
if($LASTEXITCODE){throw "Compile failed"}
vita-elf-create game.elf game.velf
if($LASTEXITCODE){throw "VELF failed"}
vita-make-fself -s game.velf eboot.bin
if($LASTEXITCODE){throw "SELF failed"}
vita-mksfoex -s APP_VER=01.07 -s TITLE_ID=PLYS00601 "Polybius 6.1" param.sfo
if($LASTEXITCODE){throw "SFO failed"}
$target=if($Replay){"$out/Replay.vpk"}else{"$PSScriptRoot/$name.vpk"}
vita-pack-vpk -s param.sfo -b eboot.bin -a "$PSScriptRoot/sce_sys/icon0.png=sce_sys/icon0.png" -a "$PSScriptRoot/sce_sys/pic0.png=sce_sys/pic0.png" -a "$PSScriptRoot/sce_sys/livearea/contents/bg.png=sce_sys/livearea/contents/bg.png" -a "$PSScriptRoot/sce_sys/livearea/contents/frame1.png=sce_sys/livearea/contents/frame1.png" -a "$PSScriptRoot/sce_sys/livearea/contents/template.xml=sce_sys/livearea/contents/template.xml" $target
if($LASTEXITCODE){throw "VPK failed"}
}finally{Pop-Location}
