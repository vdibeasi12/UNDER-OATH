<#
Builds the project and runs the automated tests without opening the game.

Usage, from the repository folder:
    powershell -ExecutionPolicy Bypass -File .\Tools\Test.ps1 -Branch some-branch
    powershell -ExecutionPolicy Bypass -File .\Tools\Test.ps1 -Branch some-branch -Play

  -Branch     Fetch, switch to and pull this branch first. Omit to test what is checked out.
  -Play       Open the editor afterwards if everything passed.
  -SkipTests  Compile only.

Everything is also written to Saved\TestRun\ (summary.txt, build.log, tests.log).
The last line printed is always "RESULT: PASS" or "RESULT: FAIL ...".
Set the UNDEROATH_UE_ROOT environment variable if the engine is somewhere unusual.
#>
param(
    [string]$Branch = "",
    [switch]$Play,
    [switch]$SkipTests
)

$ErrorActionPreference = "Continue"

$Repo = Split-Path -Parent $PSScriptRoot
$Proj = Join-Path $Repo "UnderOath.uproject"
$OutDir = Join-Path $Repo "Saved\TestRun"
$BuildLog = Join-Path $OutDir "build.log"
$TestLog = Join-Path $OutDir "tests.log"
$SummaryFile = Join-Path $OutDir "summary.txt"

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Remove-Item -Force -ErrorAction SilentlyContinue $BuildLog, $TestLog, $SummaryFile

$Summary = New-Object System.Collections.Generic.List[string]

function Add-Line([string]$Text) {
    $Summary.Add($Text)
    Write-Host $Text
}

function Finish([string]$Result, [int]$Code) {
    Add-Line ""
    Add-Line $Result
    [System.IO.File]::WriteAllLines($SummaryFile, $Summary)
    exit $Code
}

Set-Location $Repo
[Environment]::CurrentDirectory = $Repo

# --- Find the engine -------------------------------------------------------
$Candidates = @(
    $env:UNDEROATH_UE_ROOT,
    (Join-Path $env:USERPROFILE "Epic Games\UE_5.9"),
    "C:\Program Files\Epic Games\UE_5.9"
)
$EngineRoot = $null
foreach ($Candidate in $Candidates) {
    if ($Candidate -and (Test-Path (Join-Path $Candidate "Engine\Build\BatchFiles\Build.bat"))) {
        $EngineRoot = $Candidate
        break
    }
}
if (-not $EngineRoot) {
    Finish "RESULT: FAIL (Unreal Engine 5.9 not found; set UNDEROATH_UE_ROOT)" 2
}

# --- Get the code ----------------------------------------------------------
Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 2

# The editor rewrites this file on its own; discard that so git can switch branches.
git checkout -- Config/DefaultEngine.ini 2>$null

if ($Branch) {
    git fetch origin 2>&1 | Out-Null
    git checkout $Branch 2>&1 | Out-Null
    git pull origin $Branch 2>&1 | Out-Null
}

$CurrentBranch = (git rev-parse --abbrev-ref HEAD)
$Head = (git --no-pager log --oneline -1)
Add-Line "Branch: $CurrentBranch"
Add-Line "Commit: $Head"

if ($Branch -and ($CurrentBranch -ne $Branch)) {
    Add-Line (git --no-pager status -sb | Out-String)
    Finish "RESULT: FAIL (could not switch to branch $Branch)" 2
}

# --- Compile ---------------------------------------------------------------
Add-Line ""
Add-Line "Compiling (this takes a few minutes)..."
$BuildBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
& $BuildBat UnderOathEditor Win64 Development "-Project=$Proj" -WaitMutex 2>&1 | Out-File -FilePath $BuildLog -Encoding ascii
$BuildExit = $LASTEXITCODE

if ($BuildExit -ne 0) {
    Add-Line "Build failed. Errors:"
    $ErrorLines = Select-String -Path $BuildLog -Pattern "error [A-Z]+[0-9]+|: error|fatal error|Unhandled exception|Result: Failed" | Select-Object -First 60
    foreach ($Line in $ErrorLines) {
        Add-Line ("  " + $Line.Line.Trim())
    }
    if (-not $ErrorLines) {
        Add-Line "  (no error lines recognised; last 30 lines of the build log follow)"
        foreach ($Line in (Get-Content $BuildLog -Tail 30)) {
            Add-Line ("  " + $Line)
        }
    }
    Finish "RESULT: FAIL (build)" 1
}
Add-Line "Build succeeded."

if ($SkipTests) {
    Finish "RESULT: PASS (build only, tests skipped)" 0
}

# --- Automated tests, no window --------------------------------------------
Add-Line ""
Add-Line "Running automated tests..."
$EditorCmd = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$ArgLine = '"' + $Proj + '" -ExecCmds="Automation RunTests UnderOath; Quit" -TestExit="Automation Test Queue Empty" -unattended -nopause -nosplash -nullrhi -nosound -abslog="' + $TestLog + '"'
$Process = Start-Process -FilePath $EditorCmd -ArgumentList $ArgLine -PassThru -WindowStyle Hidden
if (-not $Process.WaitForExit(1500000)) {
    $Process.Kill()
    Finish "RESULT: FAIL (tests did not finish within 25 minutes)" 1
}

if (-not (Test-Path $TestLog)) {
    Finish "RESULT: FAIL (the test run produced no log)" 1
}

$Completed = Select-String -Path $TestLog -Pattern "Test Completed\. Result=\{(\w+)\} Name=\{([^}]*)\} Path=\{([^}]*)\}"
$Passed = 0
$Failed = 0
foreach ($Match in $Completed) {
    $Outcome = $Match.Matches[0].Groups[1].Value
    $Path = $Match.Matches[0].Groups[3].Value
    if (($Outcome -eq "Success") -or ($Outcome -eq "Passed")) {
        $Passed = $Passed + 1
        Add-Line "  pass  $Path"
    }
    else {
        $Failed = $Failed + 1
        Add-Line "  FAIL  $Path  ($Outcome)"
    }
}

if ($Failed -gt 0) {
    Add-Line ""
    Add-Line "Failure details:"
    $Details = Select-String -Path $TestLog -Pattern "LogAutomationController: Error:" | Select-Object -First 40
    foreach ($Line in $Details) {
        Add-Line ("  " + $Line.Line.Trim())
    }
}

$DataWarnings = Select-String -Path $TestLog -Pattern "LogUnderOath: Warning:" | Select-Object -First 20
if ($DataWarnings) {
    Add-Line ""
    Add-Line "Game warnings during the run:"
    foreach ($Line in $DataWarnings) {
        Add-Line ("  " + $Line.Line.Trim())
    }
}

Add-Line ""
Add-Line "Tests passed: $Passed   failed: $Failed"

if (($Passed + $Failed) -eq 0) {
    Add-Line "Last 25 lines of the test log:"
    foreach ($Line in (Get-Content $TestLog -Tail 25)) {
        Add-Line ("  " + $Line)
    }
    Finish "RESULT: FAIL (no tests ran)" 1
}
if ($Failed -gt 0) {
    Finish "RESULT: FAIL (tests)" 1
}

if ($Play) {
    Start-Process -FilePath (Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe") -ArgumentList ('"' + $Proj + '"')
    Add-Line "Editor launched."
}

Finish "RESULT: PASS" 0
