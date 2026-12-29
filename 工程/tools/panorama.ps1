param([ValidateRange(1024,3840)][int]$FaceWidth=3840,
      [ValidateRange(1024,16384)][int]$PanoramaWidth=12288,
      [ValidateRange(8,80)][int]$Frames=32,
      [ValidateRange(1,12)][int]$Workers=8)
. "$PSScriptRoot\env.ps1"
# Use the regular game and the regular shaders. All six exposures share a
# simulation time and a jitter phase. 96 degrees leaves room for the filter.
& "$PSScriptRoot\extra.ps1" panorama
$views="$build\views.txt"
$prior=Test-Path -LiteralPath $views
if($prior){$saved=[IO.File]::ReadAllBytes($views)}
$poses=@'
pnFront 0 0 0 0 96 110
pnRight 0 0 90 0 96 110
pnBack 0 0 180 0 96 110
pnLeft 0 0 -90 0 96 110
pnUp 0 0 0 90 96 110
pnDown 0 0 0 -90 96 110
'@
$stamp=Get-Date
try {
    [IO.File]::WriteAllText($views,$poses,[Text.Encoding]::ASCII)
    $options="-shots -width $FaceWidth -frames $Frames -phase 0 -panorama -unculled -fullmesh -reference"
    $p=Start-Process -FilePath (Join-Path $bin '山河彼岸.exe') -ArgumentList $options -WorkingDirectory $bin -PassThru -Wait -WindowStyle Hidden
    if($p.ExitCode){throw "Native capture failed $($p.ExitCode)"}
    foreach($face in @('Front','Right','Back','Left','Up','Down')){
        $pic=Get-Item -LiteralPath "$work\预览\pn$face.png"
        if($pic.Length -lt 1024 -or $pic.LastWriteTime -lt $stamp.AddSeconds(-1)){throw "Missing capture $face"}
    }
} finally {
    if($prior){[IO.File]::WriteAllBytes($views,$saved)}
    elseif(Test-Path -LiteralPath $views){Remove-Item -LiteralPath $views}
}
& "$build\panoramic.exe" "$work\预览" "$build\sphere" $PanoramaWidth $Workers
if($LASTEXITCODE){throw "Panorama export failed $LASTEXITCODE"}
$edges=Import-Csv -LiteralPath "$build\sphere\edges.csv"
if(@($edges).Count -ne 12){throw "Incomplete edge report"}
$edges | Format-Table
python.exe -B "$PSScriptRoot\terrace.py" --release
if($LASTEXITCODE){throw "Viewer assembly failed $LASTEXITCODE"}
