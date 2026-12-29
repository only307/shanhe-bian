# Use only a local working copy of the baseline release. Never start the
# original executable in its real game directory, as it writes sibling logs.
. "$PSScriptRoot\env.ps1"
$prior=Join-Path $work '原版校拍'
$cases=Join-Path $PSScriptRoot 'pair-views.txt'
$keys=@(Get-Content -LiteralPath $cases -Encoding ascii | ForEach-Object {($_ -split '\s+')[0]})
if($keys.Count -ne 32 -or ($keys -notmatch '^[a-zA-Z0-9_]+$').Count -ne 0 -or @($keys | Sort-Object -Unique).Count -ne $keys.Count){throw 'Invalid pair-views.txt'}
foreach($copy in @($prior,$root)){
    $seed=Join-Path $copy '交付\山河彼岸'
    $app=Join-Path $seed '山河彼岸.exe'
    if(!(Test-Path -LiteralPath $app -PathType Leaf)){throw "Missing working copy $app"}
    $out=Join-Path $copy '制作记录'
    $dest=Join-Path $out '并排校拍'
    $temp=Join-Path $out '预览'
    foreach($d in @("$out\build",$dest,$temp)){[void][IO.Directory]::CreateDirectory($d)}
    $files=@("$out\build\views.txt","$out\build\shots.log")
    $files+=@($keys | ForEach-Object {Join-Path $temp "$_.png"})
    $backup=@{}
    foreach($f in $files){
        if(Test-Path -LiteralPath $f -PathType Leaf){$backup[$f]=[IO.File]::ReadAllBytes($f)}
    }
    try {
        Copy-Item -LiteralPath $cases -Destination "$out\build\views.txt" -Force
        $start=[DateTime]::UtcNow.AddSeconds(-1)
        $p=Start-Process -FilePath $app -WorkingDirectory $seed -ArgumentList '-shots -frames 21 -width 1920' -WindowStyle Hidden -Wait -PassThru
        if($p.ExitCode){throw "Native capture failed $($p.ExitCode)"}
        foreach($f in $files){
            $item=Get-Item -LiteralPath $f
            if($item.Length -lt 128 -or ($f -ne $files[0] -and $item.LastWriteTimeUtc -lt $start)){throw "Capture is missing $f"}
            Copy-Item -LiteralPath $f -Destination $dest -Force
        }
        Get-Content -LiteralPath "$dest\shots.log" -First 2
    } finally {
        foreach($f in $files){
            if($backup.ContainsKey($f)){[IO.File]::WriteAllBytes($f,$backup[$f])}
            elseif(Test-Path -LiteralPath $f -PathType Leaf){Remove-Item -LiteralPath $f}
        }
        $backup=$null
    }
}
python.exe -B "$PSScriptRoot\comparison.py"
if($LASTEXITCODE){throw 'Comparison assembly failed'}
