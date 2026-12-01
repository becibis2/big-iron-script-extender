# Compiles every script in scripts\Source\User with the Creation Kit's PapyrusCompiler.
# Imports: this repo, PMM JIP F4SE's sources (required by BigIron.psc), F4SE/game sources,
# and the vanilla sources extracted from Base.zip.
#   $env:FO4_DIR      Fallout 4 folder (default: Steam's default library)
#   $env:PMMJIP_SRC   folder holding PMMJIP.psc
param(
    [string]$GameDir = $(if ($env:FO4_DIR) { $env:FO4_DIR } else { "C:\Program Files (x86)\Steam\steamapps\common\Fallout 4" }),
    [string]$PmmJipSrc = $env:PMMJIP_SRC
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$src = Join-Path $root "scripts\Source\User"
$out = Join-Path $root "build\Scripts"
$base = Join-Path $root "build\_vanilla_src"
if (-not (Test-Path (Join-Path $base "ScriptObject.psc"))) {
    Expand-Archive (Join-Path $GameDir "Data\Scripts\Source\Base\Base.zip") -DestinationPath $base -Force
}
if (-not $PmmJipSrc -or -not (Test-Path (Join-Path $PmmJipSrc "PMMJIP.psc"))) {
    throw "Set -PmmJipSrc or PMMJIP_SRC to the folder containing PMMJIP.psc (PMM JIP F4SE is required)."
}
New-Item -ItemType Directory -Force $out | Out-Null
$imports = @($src, $PmmJipSrc, (Join-Path $GameDir "Data\Scripts\Source"), $base) -join ";"
& (Join-Path $GameDir "Papyrus Compiler\PapyrusCompiler.exe") $src -all -f="Institute_Papyrus_Flags.flg" -i="$imports" -o="$out" 2>&1 |
    ForEach-Object { "$_" } | Where-Object { $_ -match '\(\d+,\d+\)|succeeded|failed' }
exit $LASTEXITCODE
