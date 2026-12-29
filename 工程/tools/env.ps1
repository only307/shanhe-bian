$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$proj=Join-Path $root '工程'
$work=Join-Path $root '制作记录'
$bin=Join-Path $root '交付\山河彼岸'
$build=Join-Path $work 'build'
$raw=Join-Path $proj 'raw'
foreach($d in @($build,"$bin\data","$root\交付\验收","$work\预览","$work\temp","$work\cache","$work\profile","$work\profile\AppData\Roaming","$work\profile\AppData\Local")){
    [void][IO.Directory]::CreateDirectory($d)
}
# Child processes of this shell only. No persistent settings.
$env:TEMP="$work\temp"
$env:TMP=$env:TEMP
$env:TMPDIR=$env:TEMP
$env:USERPROFILE="$work\profile"
$env:HOME=$env:USERPROFILE
$env:LOCALAPPDATA="$work\profile\AppData\Local"
$env:APPDATA="$work\profile\AppData\Roaming"
$env:XDG_CACHE_HOME="$work\cache"
$env:PYTHONDONTWRITEBYTECODE='1'
$env:PYTHONUTF8='1'
$env:PYTHONNOUSERSITE='1'
$env:PIP_CACHE_DIR="$work\cache"
$env:PIP_DISABLE_PIP_VERSION_CHECK='1'
$env:PYTHONPATH="$work\packages"
$env:VSCMD_SKIP_SENDTELEMETRY='1'
$env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
$env:CL_MPCount=4
$env:DX_SHADER_CACHE_PATH="$work\cache"
$env:IGC_ShaderCachePath="$work\cache"
$env:NEO_CACHE_DIR="$work\cache"
$env:CURL_HOME="$work\profile"
$env:CURL_CA_BUNDLE=$null
$env:OMP_NUM_THREADS=6
$env:OPENBLAS_NUM_THREADS=3
