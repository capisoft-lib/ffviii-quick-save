param([string]$Junction = "$env:LOCALAPPDATA\Programs\Junction VIII", [switch]$Tests)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'MSVC x86 introuvable' }
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x86 -host_arch=x64' | Out-Null
New-Item -ItemType Directory -Force -Path build,dist | Out-Null
$flags = @('/nologo','/std:c++17','/W4','/WX','/utf-8','/O2','/MT','/EHsc','/DUNICODE','/D_UNICODE','/Fo:build\')
if ($Tests) {
    foreach ($test in 'storage','encounter') {
        & cl.exe @flags "tests\$test.cpp" "/Fe:build\$test.exe"
        if ($LASTEXITCODE) {throw "Compilation du test $test"}
        & ".\build\$test.exe"
        if ($LASTEXITCODE) {throw "Échec du test $test"}
    }
}
& cl.exe @flags /LD src\quick.cpp /Fe:build\FF8QuickSave.dll user32.lib shell32.lib bcrypt.lib /link /DYNAMICBASE /NXCOMPAT
if ($LASTEXITCODE) {throw 'Compilation du mod'}
Copy-Item -LiteralPath mod.xml -Destination build
[Reflection.Assembly]::LoadFrom("$Junction\SharpCompress.dll") | Out-Null
[Reflection.Assembly]::LoadFrom("$Junction\AppWrapper.dll") | Out-Null
$folder = (Resolve-Path build).Path
$entries = [Collections.Generic.List[AppWrapper.IrosArc+ArchiveCreateEntry]]::new()
foreach($name in 'mod.xml','FF8QuickSave.dll') {
    $entries.Add([AppWrapper.IrosArc+ArchiveCreateEntry]::FromDisk($folder,$name))
}
$target = Join-Path $PSScriptRoot 'dist\FFVIII Quick Save.iroj'
$stream = [IO.File]::Create($target)
try {
    [AppWrapper.IrosArc]::Create($stream,$entries,'None','Nothing',[Action[double,string]]{param($n,$s)})
} finally { $stream.Dispose() }
$archive=[AppWrapper.IrosArc]::new($target)
try {
    foreach ($name in 'mod.xml','FF8QuickSave.dll') {
        $raw=$archive.GetBytes($name)
        if ([Convert]::ToBase64String($raw) -ne [Convert]::ToBase64String([IO.File]::ReadAllBytes("$folder\$name"))) {throw "Archive incompatible : $name"}
    }
} finally {$archive.Dispose()}
Get-FileHash -LiteralPath $target
