# Builds ScriptHook VI (K:\GTAVI\src\scripthook-vi) with the ZoeLife mod, then installs both next to
# larp.exe in the "runner layout" ScriptHook VI documents for larp:
#
#   Larp\bin\xinput1_4.dll                     proxy larp loads; it starts shvi\shvi_core.dll
#   Larp\bin\shvi\shvi_core.dll, shvi_crash.exe
#   Larp\bin\shvi\natives\1794606036.json      the FULL native table (the mod's natives are only in it)
#   Larp\bin\shvi\plugins\zoelife.asi   this mod
#   Larp\bin\shvi\plugins\zoelife.ini   settings (kept if it already exists)
#   Larp\bin\shvi\plugins\zoelife\zoelife_logo.png   F9 menu header + phone wallpaper logo
#
# Run from PowerShell:  powershell -ExecutionPolicy Bypass -File K:\GTAVI\corner-selling\build-and-install.ps1
# Uninstall: delete Larp\bin\xinput1_4.dll and Larp\bin\shvi.
param([string]$LarpBin = 'K:\GTAVI\Larp\bin')
$ErrorActionPreference = 'Stop'
$src = 'K:\GTAVI\src\scripthook-vi'
$mod = $PSScriptRoot

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -products * -latest -property installationPath
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if (-not (Test-Path $cmake)) { throw "no CMake in $vs (install the 'C++ CMake tools' component)" }

# K: records no file owners, so git refuses the dependency checkouts ("dubious ownership"). Trust them for
# this run only: the variables last as long as this script, and no git config file is changed.
$env:GIT_CONFIG_COUNT = '1'
$env:GIT_CONFIG_KEY_0 = 'safe.directory'
$env:GIT_CONFIG_VALUE_0 = '*'
# A checkout that failed before leaves an empty source folder behind: start those over.
Get-ChildItem "$src\build\_deps" -Directory -Filter '*-src' -ErrorAction SilentlyContinue |
    Where-Object { -not (Get-ChildItem $_.FullName -Exclude '.git' -ErrorAction SilentlyContinue) } |
    ForEach-Object {
        $name = $_.Name -replace '-src$', ''
        Remove-Item -Recurse -Force "$src\build\_deps\$name-src", "$src\build\_deps\$name-subbuild", "$src\build\_deps\$name-build" -ErrorAction SilentlyContinue
    }

& $cmake -S $src -B "$src\build" -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE) { throw 'configure failed' }
& $cmake --build "$src\build" --config Release --target shvi_core shvi_crash shvi_proxy_xinput1_4 zoelife -- /m
if ($LASTEXITCODE) { throw 'build failed' }

function Find-Built($name) {
    $f = Get-ChildItem -Path "$src\build" -Recurse -Filter $name | Where-Object FullName -match '\\Release\\|\\plugins\\' | Select-Object -First 1
    if (-not $f) { throw "built $name not found under $src\build" }
    $f.FullName
}

if (-not (Test-Path (Join-Path $LarpBin 'larp.exe'))) { throw "no larp.exe in $LarpBin" }
$shvi = Join-Path $LarpBin 'shvi'
New-Item -ItemType Directory -Force "$shvi\natives", "$shvi\plugins" | Out-Null

$proxy = Join-Path $LarpBin 'xinput1_4.dll'
$marker = Join-Path $shvi 'installed-by-zoelife.txt'
if ((Test-Path $proxy) -and -not (Test-Path $marker) -and -not (Test-Path (Join-Path $shvi 'installed-by-corner-selling.txt'))) {
    throw "$proxy exists and wasn't put there by this script: not overwriting it"
}
Copy-Item (Find-Built 'xinput1_4.dll') $proxy -Force
Set-Content -Path $marker -Value 'xinput1_4.dll next to larp.exe is ScriptHook VI''s proxy, installed by build-and-install.ps1'
Copy-Item (Find-Built 'shvi_core.dll') $shvi -Force
Copy-Item (Find-Built 'shvi_crash.exe') $shvi -Force
Copy-Item "$src\nativedb\db\1794606036\native_table_full.json" "$shvi\natives\1794606036.json" -Force
Copy-Item (Find-Built 'zoelife.asi') "$shvi\plugins" -Force
New-Item -ItemType Directory -Force "$shvi\plugins\zoelife" | Out-Null
Copy-Item "$mod\zoelife\zoelife_logo.png" "$shvi\plugins\zoelife" -Force  # F9 menu header + phone wallpaper
# Renamed from Corner Selling: remove the old plugin so it doesn't load twice. Its .ini/save files stay;
# zoelife.asi copies them to the new names on first load.
$oldAsi = Join-Path "$shvi\plugins" 'corner_selling.asi'
if (Test-Path $oldAsi) { Remove-Item $oldAsi -Force; Write-Host "Removed old plugin: $oldAsi" }
$oldMarker = Join-Path $shvi 'installed-by-corner-selling.txt'
if (Test-Path $oldMarker) { Remove-Item $oldMarker -Force; Write-Host "Removed old marker: $oldMarker" }
if (-not (Test-Path "$shvi\plugins\zoelife.ini") -and -not (Test-Path "$shvi\plugins\corner_selling.ini")) { Copy-Item "$mod\zoelife.ini" "$shvi\plugins" }
if (-not (Test-Path "$shvi\plugins\zoelife_turf.ini") -and -not (Test-Path "$shvi\plugins\corner_selling_turf.ini")) { Copy-Item "$mod\zoelife_turf.ini" "$shvi\plugins" }

Write-Host "Installed to $LarpBin. Start the game with series-x.cmd / series-s.cmd as usual."
Write-Host "Log: $shvi\shvi.log"
