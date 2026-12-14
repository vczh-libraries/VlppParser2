$ErrorActionPreference = 'Stop'

if ($env:OS -ne 'Windows_NT') {
    throw 'The C++ preprocessing experiment requires Windows.'
}
if (-not $env:VLPP_VSDEVCMD_PATH) {
    throw 'Set VLPP_VSDEVCMD_PATH to the Visual Studio VsDevCmd.bat file.'
}

$repositories = (Resolve-Path -LiteralPath "$PSScriptRoot\..\..\..\..\..").Path
$devCmd = "call `"$env:VLPP_VSDEVCMD_PATH`" -no_logo -arch=x64 -host_arch=x64"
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
    $command = "$devCmd && cl /nologo /std:c++20 /permissive- /utf-8 /MD /DNDEBUG /D_CONSOLE /P $includes $files"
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

    # cl /utf-8 /P omits the BOM that Experiment_Cpp uses to select its decoder.
    # Reject invalid UTF-8 before MSBuild can replace undecodable bytes.
    $utf8 = [Text.UTF8Encoding]::new($false, $true)
    foreach ($file in Get-ChildItem -LiteralPath $staging -Recurse -File -Filter '*.i') {
        try {
            [void]$utf8.GetCharCount([IO.File]::ReadAllBytes($file.FullName))
        }
        catch [Text.DecoderFallbackException] {
            throw "Invalid UTF-8 in $($file.Name). $($_.Exception.Message)"
        }
    }

    # Pass each file as one multiline item to preserve blank lines and indentation.
    $project = Join-Path $staging 'WriteInputs.proj'
    @'
<Project>
  <ItemGroup>
    <Unit Include="*\*.i" />
  </ItemGroup>
  <Target Name="WriteInputs">
    <WriteLinesToFile File="%(Unit.FullPath)" Overwrite="true" Encoding="UTF-8"
                      Lines="$([System.IO.File]::ReadAllText('%(Unit.FullPath)'))" />
  </Target>
</Project>
'@ | Set-Content -LiteralPath $project -Encoding Ascii
    $command = "$devCmd && MSBuild `"$project`" /nologo /verbosity:minimal"
    & $env:ComSpec /d /c $command
    if ($LASTEXITCODE -ne 0) {
        throw "Writing UTF-8 experiment inputs failed with exit code $LASTEXITCODE."
    }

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
