param([ValidateSet('all','geometry','control','stability','startup','timing','stills','sight','turns')][string]$Test='all')
# Invoke from a working copy after building. No synthetic system mouse or
# keyboard input. All inputs and captures are confined to the owned processes.
. "$PSScriptRoot\env.ps1"
$game=Join-Path $bin '山河彼岸.exe'
function Invoke-RiversDiagnostic([string]$Arguments){
    $p=Start-Process -FilePath $game -WorkingDirectory $bin -ArgumentList $Arguments -WindowStyle Hidden -PassThru -Wait
    if($p.ExitCode -ne 0){throw "Game diagnostic $Arguments exited $($p.ExitCode)"}
}
function Invoke-RiversPython([string]$Script,[string]$Log){
    $output=Join-Path $build $Log
    python.exe -B "$PSScriptRoot\$Script" | Tee-Object -FilePath $output
    if($LASTEXITCODE){throw "$Script exited $LASTEXITCODE"}
}
function Invoke-RiversWindow([string]$Mode,[string]$Name,[string]$Log){
    $output=Join-Path $build $Log
    if($Mode -eq 'interactive'){
        & "$build\launchcheck.exe" "$bin\$Name.exe" $bin | Tee-Object -FilePath $output
    }else{
        & "$build\launchcheck.exe" "$bin\$Name.exe" $bin $Mode | Tee-Object -FilePath $output
    }
    if($LASTEXITCODE){throw "Private window test $Mode failed for $Name"}
}
if(!(Test-Path -LiteralPath $game -PathType Leaf)){throw "Run build.ps1 all first"}
if($Test -in 'all','geometry'){
    & "$PSScriptRoot\build.ps1" verify
    Invoke-RiversPython 'edgecheck.py' 'surface-check.txt'
    Invoke-RiversPython 'cliffcheck.py' 'cliff-check.txt'
    Invoke-RiversPython 'mooringcheck.py' 'mooring-check.txt'
    Invoke-RiversPython 'flockcheck.py' 'flock-check.txt'
    Invoke-RiversPython 'pasturecheck.py' 'pasture-check.txt'
    Invoke-RiversPython 'caravancheck.py' 'caravan-check.txt'
    Invoke-RiversPython 'wallcheck.py' 'wall-check.txt'
    Invoke-RiversPython 'citycheck.py' 'city-check.txt'
}
if($Test -in 'all','control'){
    Invoke-RiversDiagnostic '-controls'
    Invoke-RiversDiagnostic '-soundtest'
    Invoke-RiversPython 'listencheck.py' 'listen-check.txt'
    Invoke-RiversDiagnostic '-rehearse -seams'
    Copy-Item -LiteralPath "$build\practice.txt" -Destination "$build\practice-seams.txt"
    Invoke-RiversDiagnostic '-rehearse'
}
if($Test -in 'all','stability','stills'){
    Invoke-RiversDiagnostic '-still'
}
if($Test -in 'all','stability','sight'){
    Invoke-RiversDiagnostic '-lookouttest -width 1920'
    Invoke-RiversDiagnostic '-routetest -width 1920'
    Invoke-RiversPython 'sighttest.py' 'sight-check.txt'
}
if($Test -in 'all','startup','timing'){
    & "$PSScriptRoot\extra.ps1" startup
    Invoke-RiversWindow 'interactive' '直达观景台' 'interactive_summit.txt'
}
if($Test -in 'all','timing','turns'){
    if(!(Test-Path -LiteralPath "$build\launchcheck.exe")){ & "$PSScriptRoot\extra.ps1" startup }
    Invoke-RiversWindow 'seams' '山河彼岸' 'launch_seams.txt'
    python.exe -B "$proj\tools\metrics.py" seams
    if($LASTEXITCODE){throw 'Seam measurements failed'}
    if($Test -ne 'turns'){
        Invoke-RiversWindow 'tour' '山河彼岸' 'launch_tour.txt'
        python.exe -B "$proj\tools\metrics.py" tour
        if($LASTEXITCODE){throw 'Tour measurements failed'}
    }
}
Write-Host "Finished $Test in $build."
