param([ValidateSet('all','world','shaders','game','assets','code','check','bake','render','trees','models','fieldwork','district','rooms','branches','woods','gather','strata','woodcheck','optimizer','bounce','light','lightcheck','levels','levelcheck','waitan','forage','sound','verify','credits','stock')][string]$Target='all')
. "$PSScriptRoot\env.ps1"
$code=Join-Path $proj 'src'
$VC=(Get-ChildItem -Path "$env:ProgramFiles\Microsoft Visual Studio\2022\*\VC\Tools\MSVC\*" -Directory | Sort-Object Name -Descending | Select-Object -First 1).FullName
$SDK="$([Environment]::GetEnvironmentVariable('ProgramFiles(x86)'))\Windows Kits\10"
$ver=(Get-ChildItem -LiteralPath "$SDK\Include" -Directory | Where-Object {Test-Path -LiteralPath "$SDK\Lib\$($_.Name)\um\x64\d3d11.lib"} | Sort-Object Name -Descending | Select-Object -First 1).Name
if(!$VC -or !$ver){throw 'MSVC x64 and Windows 10/11 SDK required'}
$env:Path="$VC\bin\Hostx64\x64;$SDK\bin\$ver\x64;"+$env:Path
$env:INCLUDE="$VC\include;$SDK\Include\$ver\um;$SDK\Include\$ver\shared;$SDK\Include\$ver\winrt;$SDK\Include\$ver\ucrt"
$env:LIB="$VC\lib\x64;$SDK\Lib\$ver\um\x64;$SDK\Lib\$ver\ucrt\x64"
$opts=@('/nologo','/EHsc','/utf-8','/std:c++20','/O2','/MT','/fp:precise','/W3','/permissive-','/DUNICODE','/D_UNICODE','/D_CRT_SECURE_NO_WARNINGS','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN')
Push-Location -LiteralPath $build
try{
    if($Target -in 'all','assets','credits'){
        python.exe -B "$PSScriptRoot\credits.py"
        if($LASTEXITCODE){throw 'Source notices failed'}
    }
    if($Target -in 'all','assets','optimizer','models','stock','fieldwork','branches','trees','strata' -or ($Target -in 'world','code','bake' -and !(Test-Path "$build\optimize.dll"))){
        $meshopt=Join-Path $proj 'third_party\meshoptimizer'
        cl.exe @opts /LD "$code\optimize.cpp" "$meshopt\simplifier.cpp" "$meshopt\vcacheoptimizer.cpp" "$meshopt\allocator.cpp" /Feoptimize.dll /link /INCREMENTAL:NO
        if($LASTEXITCODE){throw 'Geometry optimizer build failed'}
    }
    if($Target -in 'all','assets','stock' -or ($Target -in 'world','code','bake' -and (!(Test-Path "$build\stock.src") -or !(Test-Path "$bin\data\stock.bin")))){
        python.exe -B "$PSScriptRoot\pantry.py"
        if($LASTEXITCODE){throw 'Market shelf import failed'}
    }
    if($Target -in 'all','assets','strata' -or ($Target -in 'world','code','bake' -and (!(Test-Path "$build\bedding.src") -or !(Test-Path "$bin\data\bedding.bin")))){
        python.exe -B "$proj\tools\strata.py"
        if($LASTEXITCODE){throw 'Cliff survey import failed'}
    }
    if($Target -in 'all','assets','models' -or ($Target -in 'world','code','bake' -and (!(Test-Path "$build\models.src") -or !(Test-Path "$bin\data\models.bin")))){
        python.exe -B "$proj\tools\models.py"
        if($LASTEXITCODE){throw 'Prop import failed'}
    }
    if($Target -in 'all','assets','fieldwork' -or ($Target -in 'world','code','bake' -and (!(Test-Path "$build\fieldwork.src") -or !(Test-Path "$bin\data\fieldwork.bin")))){
        python.exe -B "$proj\tools\fieldwork.py"
        if($LASTEXITCODE){throw 'Scanned terrain and street props failed'}
    }
    if($Target -in 'all','assets','sound' -or !(Test-Path "$bin\data\fieldnotes.bin")){
        python.exe -B "$proj\tools\acoustics.py"
        if($LASTEXITCODE){throw 'Field recording pack failed'}
    }
    if($Target -in 'all','assets','forage' -or !(Test-Path "$bin\data\sward.bin")){
        python.exe -B "$proj\tools\forage.py"
        if($LASTEXITCODE){throw 'Meadow material failed'}
    }
    if($Target -in 'all','assets','rooms' -or !(Test-Path "$bin\data\rooms.bin") -or !(Test-Path "$bin\data\office.bin")){
        python.exe -B "$proj\tools\rooms.py"
        if($LASTEXITCODE){throw 'Room environments failed'}
    }
    if($Target -in 'all','assets','waitan' -or ($Target -in 'world','code','bake' -and !(Test-Path "$build\waitan.src"))){
        python.exe -B "$PSScriptRoot\waitan.py"
        if($LASTEXITCODE){throw 'Bund kit conversion failed'}
    }
    if($Target -in 'all','assets','district' -or ($Target -in 'world','code','bake' -and (!(Test-Path "$build\district.src") -or !(Test-Path "$bin\data\district.bin")))){
        python.exe -B "$proj\tools\district.py"
        if($LASTEXITCODE){throw 'Rooftop and street kit import failed'}
    }
    if($Target -in 'gather','woodcheck'){
        cl.exe @opts /LD "$code\woodland.cpp" /Fewoodland.dll /link /INCREMENTAL:NO
        if($LASTEXITCODE){throw 'Canopy layer compiler failed'}
    }
    if($Target -in 'assets','all','gather','woods' -or ($Target -in 'world','code','bake' -and (!(Test-Path "$build\woodland.src") -or !(Test-Path "$bin\data\woodland.bin")))){
        if($Target -eq 'gather'){python.exe -B "$proj\tools\woodland.py" --prepare}
        else{python.exe -B "$proj\tools\woodland.py"}
        if($LASTEXITCODE){throw 'Canopy layer preparation failed'}
    }
    if($Target -eq 'verify'){
        cl.exe @opts "$code\checkpath.cpp" /Fecheckpath.exe /link /INCREMENTAL:NO
        if($LASTEXITCODE){throw 'Movement diagnostic build failed'}
        & "$build\checkpath.exe" "$bin\data\valley.bin" | Tee-Object -FilePath "$build\pathcheck.txt"
        if($LASTEXITCODE){throw "Movement verification failed ($LASTEXITCODE)"}
    }
    if($Target -in 'all','assets' -or !(Test-Path "$bin\data\ripples.bin")){
        python.exe -B "$proj\tools\ripples.py"
        if($LASTEXITCODE){throw 'Water spectra failed'}
    }
    if($Target -in 'all','assets'){
        python.exe -B "$proj\tools\pack.py"
        if($LASTEXITCODE){throw 'Texture generation failed'}
    }
    if($Target -in 'all','assets','trees' -or ($Target -in 'world','code','bake' -and (!(Test-Path "$build\canopy.widths") -or !(Test-Path "$bin\data\leaves.bin")))){
        python.exe -B "$proj\tools\nursery.py"
        if($LASTEXITCODE){throw 'Nursery import failed'}
        cl.exe @opts "$code\tree_atlas.cpp" /Fetree_atlas.exe /link /INCREMENTAL:NO
        if($LASTEXITCODE){throw 'Atlas compiler build failed'}
        & "$build\tree_atlas.exe" $build "$bin\data"
        if($LASTEXITCODE){throw 'Canopy rasterization failed'}
    }
    if($Target -in 'all','assets','branches','trees' -or ($Target -in 'world','code','bake' -and !(Test-Path "$build\salix.src"))){
        python.exe -B "$proj\tools\willow.py"
        if($LASTEXITCODE){throw 'TreeForge willow compilation failed'}
    }
    if($Target -in 'all','assets','branches','trees' -or ($Target -in 'world','code','bake' -and !(Test-Path "$build\branches.src"))){
        python.exe -B "$proj\tools\branchwork.py"
        if($LASTEXITCODE){throw 'Tree branch sampling failed'}
    }
    if($Target -in 'all','world','code','check'){
        cl.exe @opts "$code\bake.cpp" /Febake.exe /link /INCREMENTAL:NO
        if($LASTEXITCODE){throw 'World compiler build failed'}
    }
    if($Target -in 'all','world','code','bake'){
        if($Target -ne 'bake' -or !(Test-Path "$build\relief.bin") -or !(Test-Path "$bin\data\geology.bin")){
            python.exe -B "$proj\tools\survey.py"
            if($LASTEXITCODE){throw "Elevation mesh generation failed"}
        }
        python.exe -B "$proj\tools\estuary.py"
        if($LASTEXITCODE){throw 'Neighbourhood compilation failed'}
        python.exe -B "$proj\tools\autumn.py"
        if($LASTEXITCODE){throw "Autumn canopy survey failed"}
        python.exe -B "$proj\tools\lakeside.py"
        if($LASTEXITCODE){throw 'Lake survey reconstruction failed'}
        python.exe -B "$proj\tools\flock.py"
        if($LASTEXITCODE){throw "Grazing distribution failed"}
        python.exe -B "$proj\tools\graze.py"
        if($LASTEXITCODE){throw "Pasture pose export failed"}
        python.exe -B "$proj\tools\tea.py"
        if($LASTEXITCODE){throw "Longjing terrain preparation failed"}
        python.exe -B "$proj\tools\gorge.py"
        if($LASTEXITCODE){throw "Gorge relief preparation failed"}
        node.exe "$proj\tools\gallery.mjs" "$build\timber.src"
        if($LASTEXITCODE){throw "Gallery member preparation failed"}
        python.exe -B "$proj\tools\dunes.py"
        if($LASTEXITCODE){throw "Dune preparation failed"}
        & "$build\bake.exe" $build "$bin\data"
        if($LASTEXITCODE){throw 'World generation failed'}
        foreach($f in 'valley.bin','sight.bin','lights.bin','contact.bin','ground.bin','shallows.bin','lanterns.bin','moorings.bin','sandfield.bin','ergLight.bin','foothill.bin','forage.bin','stubble.bin','deposits.bin','underwood.bin','snowslope.bin','spoor.bin'){Copy-Item -LiteralPath "$build\$f" -Destination "$bin\data\$f" -Force}
    }
    if($Target -in 'all','world','code','levelcheck' -or ($Target -in 'levels','bake' -and !(Test-Path "$build\detail_bake.exe"))){
        $meshopt=Join-Path $proj 'third_party\meshoptimizer'
        cl.exe @opts "$code\detail_bake.cpp" "$meshopt\simplifier.cpp" "$meshopt\vcacheoptimizer.cpp" "$meshopt\allocator.cpp" /Fedetail_bake.exe /link /INCREMENTAL:NO
        if($LASTEXITCODE){throw 'Index LOD compiler failed'}
    }
    if($Target -in 'all','world','code','levels','bake'){
        & "$build\detail_bake.exe" "$build\valley.bin" "$build\levels.bin"
        if($LASTEXITCODE){throw 'Index LOD failed'}
        Copy-Item -LiteralPath "$build\levels.bin" -Destination "$bin\data\levels.bin" -Force
        Copy-Item -LiteralPath "$build\lookout.bin" -Destination "$bin\data\lookout.bin" -Force
        Copy-Item -LiteralPath "$build\lakeview.bin" -Destination "$bin\data\lakeview.bin" -Force
        Copy-Item -LiteralPath "$build\portions.bin" -Destination "$bin\data\portions.bin" -Force
    }
    if($Target -in 'all','world','code','bounce','lightcheck' -or ($Target -eq 'light' -and !(Test-Path "$build\light_bake.exe"))){
        cl.exe @opts /arch:AVX2 "$code\light_bake.cpp" /Felight_bake.exe /link /INCREMENTAL:NO
        if($LASTEXITCODE){throw 'Light transfer compiler failed'}
    }
    if($Target -in 'all','world','code','bounce','light'){
        & "$build\light_bake.exe" "$build\valley.bin" "$build\lit.bin" 12
        if($LASTEXITCODE){throw 'Baked illumination failed'}
        Copy-Item -LiteralPath "$build\storelight.bin" -Destination "$bin\data\storelight.bin" -Force
        Copy-Item -LiteralPath "$build\lit.bin" -Destination "$bin\data\valley.bin" -Force
    }
    if($Target -in 'all','shaders','code','render'){
        Copy-Item -LiteralPath "$proj\third_party\tony-mc-mapface\tony_mc_mapface.dds" -Destination "$bin\data\tony_mc_mapface.dds" -Force
        $entries=@('cloudCS','detailPS','rangePS','worldVS','railVS','railPS','actorVS','movingVS','movingPS','glassInnerPS','glassOuterPS','fixedVS','shadowVS','fullVS','waterVS','worldPS','mirrorPS','earthPS','earthMirrorPS','canopyPS','canopyMirrorPS','leafCoveragePS','leafColorPS','clipPS','skyPS','waterPS','bloomPS','blurPS','finishPS','taaPS','aoPS','fogPS','glowPS')
        foreach($e in $entries){
            $profile=if($e.EndsWith('VS')){'vs_5_0'}elseif($e.EndsWith('CS')){'cs_5_0'}else{'ps_5_0'}
            $shader=if($e -eq 'detailPS'){'detail.hlsl'}elseif($e -eq 'cloudCS'){'cirrus.hlsl'}else{'scenery.hlsl'}
            fxc.exe /nologo /Ges /O3 /T $profile /E $e /Fo "$build\$e.cso" "$code\$shader"
            if($LASTEXITCODE){throw "Shader failed $e"}
        }
        foreach($e in $entries){Copy-Item -LiteralPath "$build\$e.cso" -Destination "$bin\data\$e.cso" -Force}
    }
    if($Target -in 'all','game','code','render'){
        rc.exe /nologo /c65001 /I "$proj\raw" /fo Rivers.res "$code\rivers.rc"
        if($LASTEXITCODE){throw 'Resource build failed'}
        cl.exe @opts "$code\game.cpp" Rivers.res /FeRivers.exe /link /Brepro /SUBSYSTEM:WINDOWS /INCREMENTAL:NO user32.lib gdi32.lib d3d11.lib dxgi.lib ole32.lib windowscodecs.lib shell32.lib winmm.lib
        if($LASTEXITCODE){throw 'Game build failed'}
        Copy-Item -LiteralPath "$build\Rivers.exe" -Destination "$bin\山河彼岸.exe" -Force
        Copy-Item -LiteralPath "$build\Rivers.exe" -Destination "$bin\直达观景台.exe" -Force
    }
}finally{ Pop-Location }
