$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false

if ($env:OS -ne 'Windows_NT') {
    throw 'The C++ parser experiment requires Windows.'
}

# Keep this order in sync with "Files for Experimentation" in job.experiment-cpp.prompt.md.
$files = @(
    'Vlpp\Vlpp.i'
    'Vlpp\Vlpp.Linux.i'
    'Vlpp\Vlpp.Windows.i'
    'VlppOS\VlppOS.i'
    'VlppOS\VlppOS.Linux.i'
    'VlppOS\VlppOS.Windows.i'
    'VlppRegex\VlppRegex.i'
    'VlppReflection\VlppReflection.i'
    'VlppParser2\VlppGlrParser.i'
    'VlppParser2\VlppGlrParserCompiler.i'
    'Workflow\VlppWorkflowCompiler.i'
    'Workflow\VlppWorkflowLibrary.i'
    'Workflow\VlppWorkflowRuntime.i'
    'GacUI\GacUI.i'
    'GacUI\DarkSkin.i'
    'GacUI\DarkSkinReflection.i'
    'GacUI\GacUI.UnitTest.i'
    'GacUI\GacUI.UnitTest.UI.i'
    'GacUI\GacUI.UnitTest.UIReflection.i'
    'GacUI\GacUI.Windows.i'
    'GacUI\GacUICompiler.i'
    'GacUI\GacUIReflection.i'
    'GacUI\Test.RemotingHelpers.i'
    'GacUI\TuiSkin.i'
    'GacUI\TuiSkinReflection.i'
    'FullOrg\FullOrg.i'
)

$repoRoot = (Resolve-Path -LiteralPath "$PSScriptRoot\..\..\..\..").Path
$solution = "$repoRoot\Test\UnitTest"
Push-Location -LiteralPath $solution
try {
    & "$repoRoot\.github\Scripts\copilotBuild.ps1" -Configuration Release -Platform x64
    if ($LASTEXITCODE -ne 0) {
        exit 1
    }
}
finally {
    Pop-Location
}

foreach ($file in $files) {
    $name = [IO.Path]::GetFileName($file)
    & "$solution\x64\Release\Experiment_Cpp.exe" "$PSScriptRoot\$file"
    if ($LASTEXITCODE -ne 0) {
        Write-Host "${name}: FAILED"
        exit 1
    }
    Write-Host "${name}: SUCCEEDED"
}
exit 0
