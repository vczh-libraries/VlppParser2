$ErrorActionPreference = 'Stop'

if ($env:OS -ne 'Windows_NT') {
    throw 'The C++ preprocessing experiment requires Windows.'
}
if (-not $env:VLPP_VSDEVCMD_PATH) {
    throw 'Set VLPP_VSDEVCMD_PATH to the Visual Studio VsDevCmd.bat file.'
}

$repositories = (Resolve-Path -LiteralPath "$PSScriptRoot\..\..\..\..\..").Path
$includes = @()
$tempRoot = (Get-Item -LiteralPath ([IO.Path]::GetTempPath())).FullName.TrimEnd('\')
$staging = (New-Item -ItemType Directory -Path $tempRoot -Name ([guid]::NewGuid().ToString())).FullName

function Invoke-Preprocess($name) {
    $source = (Resolve-Path -LiteralPath "$repositories\$name\Release\IncludeOnly").Path
    $output = (New-Item -ItemType Directory -Path "$staging\$name").FullName
    $units = Get-ChildItem -LiteralPath $source -File -Filter '*.cpp'
    if (!$units) {
        throw "No release translation units in $source."
    }

    # Each repository depends on the preceding repositories in release order.
    # /P writes one .i per translation unit in the working directory, retaining #line.
    $script:includes += "/I`"$source`""
    $files = ($units | ForEach-Object { '"'+ $_.FullName + '"' }) -join ' '
    $command = "call `"$env:VLPP_VSDEVCMD_PATH`" -no_logo -arch=x64 -host_arch=x64 && cl /nologo /std:c++20 /permissive- /utf-8 /MD /DNDEBUG /D_CONSOLE /P $includes $files"
    Push-Location -LiteralPath $output
    try {
        & $env:ComSpec /d /c $command
        if ($LASTEXITCODE -ne 0) {
            throw "Preprocessing $name failed with exit code $LASTEXITCODE."
        }
    }
    finally {
        Pop-Location
    }
}

function Preprocess-Vlpp           { Invoke-Preprocess 'Vlpp' }
function Preprocess-VlppOS         { Invoke-Preprocess 'VlppOS' }
function Preprocess-VlppRegex      { Invoke-Preprocess 'VlppRegex' }
function Preprocess-VlppReflection { Invoke-Preprocess 'VlppReflection' }
function Preprocess-VlppParser2    { Invoke-Preprocess 'VlppParser2' }
function Preprocess-Workflow       { Invoke-Preprocess 'Workflow' }
function Preprocess-GacUI          { Invoke-Preprocess 'GacUI' }

try {
    Preprocess-Vlpp
    Preprocess-VlppOS
    Preprocess-VlppRegex
    Preprocess-VlppReflection
    Preprocess-VlppParser2
    Preprocess-Workflow
    Preprocess-GacUI

    foreach ($group in Get-ChildItem -LiteralPath $staging -Directory) {
        $destination = New-Item -ItemType Directory -Force -Path (Join-Path $PSScriptRoot $group.Name)
        Get-ChildItem -LiteralPath $group.FullName -File -Filter '*.i' | Copy-Item -Destination $destination.FullName
    }
}
finally {
    if ((Get-Item -LiteralPath $staging).Parent.FullName -eq $tempRoot) {
        Remove-Item -LiteralPath $staging -Recurse -Force
    }
}
