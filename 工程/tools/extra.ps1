param([ValidateSet('startup','decode','spots','panorama')][string]$Check='startup')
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
try {
    if ($Check -eq 'panorama'){
        cl.exe @opts "$PSScriptRoot\panoramic.cpp" /Fepanoramic.exe /link /INCREMENTAL:NO windowscodecs.lib ole32.lib
        if($LASTEXITCODE){throw 'Could not build the panorama export tool'}
    }
    if ($Check -eq 'spots'){
        $diagnostic="$build\定点复核"
        [void][IO.Directory]::CreateDirectory("$diagnostic\data")
        foreach($file in Get-ChildItem -LiteralPath "$bin\data" -File){
            $out=Join-Path "$diagnostic\data" $file.Name
            if(!(Test-Path -LiteralPath $out) -or (Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath $out).Hash){
                Copy-Item -LiteralPath $file.FullName -Destination $out
            }
            if((Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath $out).Hash){throw "Asset mismatch $out"}
        }
        cl.exe @opts "$PSScriptRoot\stations.cpp" "/Fe$diagnostic\stations.exe" /link /SUBSYSTEM:CONSOLE /INCREMENTAL:NO user32.lib gdi32.lib d3d11.lib dxgi.lib ole32.lib windowscodecs.lib shell32.lib winmm.lib
        if($LASTEXITCODE){throw 'Build of the local GPU timing test failed'}
        & "$diagnostic\stations.exe"
        if($LASTEXITCODE){throw 'Station timings failed'}
        Get-Content -LiteralPath "$build\stations.txt"
    }
    if ($Check -eq 'startup'){
        cl.exe @opts "$PSScriptRoot\launchcheck.cpp" /Felaunchcheck.exe /link /INCREMENTAL:NO user32.lib
        if($LASTEXITCODE){throw 'QA build failed'}
        & .\launchcheck.exe "$bin\山河彼岸.exe" $bin | Tee-Object -FilePath "$build\interactive_start.txt"
        if($LASTEXITCODE){throw 'Private interactive launch inconclusive'}
    }
    if ($Check -eq 'decode'){
        cl.exe @opts "$PSScriptRoot\checkplayback.cpp" /Fecheckplayback.exe /link /INCREMENTAL:NO mfplat.lib mfreadwrite.lib mfuuid.lib ole32.lib propsys.lib
        if($LASTEXITCODE){throw 'QA build failed'}
        $ch=Import-Csv -Encoding UTF8 -LiteralPath "$root\交付\验收\实测数据\视频章节.csv"
        foreach($id in 1,2){
            $f=(Get-ChildItem -LiteralPath "$root\交付\验收" -File -Filter "0$($id)_*.mp4")
            if($f.Count -ne 1){throw 'Missing film'}
            $times=@($ch | Where-Object {$_.'视频序号' -eq "$id"} | ForEach-Object {$_.'秒'})
            if($id -eq 1){$times+=@('269.56667','282.90000')}else{$times+=@('0','90.33333')}
            & .\checkplayback.exe $f.FullName @times | Tee-Object -FilePath "$build\win_decode_$id.txt"
            if($LASTEXITCODE){throw "Windows media check failed for video $id"}
        }
    }
} finally { Pop-Location }
