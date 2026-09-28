# Challenge - launch the packaged Development build, capture the screen, keep the log (Day 13).
# Usage: pwsh -File Scripts/run_packaged.ps1 [-StartTag Camp] [-WaitSeconds 45] [-Tab] [-ExePath <archive>\Windows\Challenge.exe] [-Portal Camp]
# -Portal <tag> starts the game at the PlayerStart tagged <tag> through the map URL (the Shipping route; -ini: is inert there).
# Starts Saved/StagedBuilds/Windows/Challenge.exe detached (Start-Process), waits, captures the primary screen to
# Saved/Screenshots/Challenge/<Shot>.png, optionally sends Tab (the Game Pass board) and captures again, stops the game
# and copies its log to Saved/Generated/<LogName>.
param(
    [string]$StartTag = "Camp",
    [int]$WaitSeconds = 45,
    [switch]$Tab,
    [string]$Shot = "day13_03_packaged_camp",
    [string]$LogName = "day13_packaged_run.log",
    [string]$ExePath = "",
    [string]$Portal = ""
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$exe = Join-Path $root "Saved\StagedBuilds\Windows\Challenge.exe"
if ($ExePath) { $exe = $ExePath }
if (-not (Test-Path $exe)) { throw "packaged exe not found: $exe" }
$shots = Join-Path $root "Saved\Screenshots\Challenge"
New-Item -ItemType Directory -Force $shots | Out-Null
$args = @("-windowed", "-ResX=1280", "-ResY=720", "-log", "-nosplash")
if ($Portal) {
    # Shipping builds ignore -ini: overrides (ALLOW_INI_OVERRIDE_FROM_COMMANDLINE = !UE_BUILD_SHIPPING): the map URL portal
    # (L_Valley#<tag>) reaches AGameModeBase::InitNewPlayer -> FindPlayerStart(Portal) -> the PlayerStart with that PlayerStartTag.
    $args = @("/Game/Challenge/Maps/L_Valley#$Portal") + $args
} elseif ($StartTag) { $args += "-ini:Engine:[ConsoleVariables]:challenge.StartTag=$StartTag" }
Write-Host ("launching {0} {1}" -f $exe, ($args -join " "))
$p = Start-Process -FilePath $exe -ArgumentList $args -PassThru
$t0 = Get-Date
# A Development build opens the Unreal Insights trace-control listener (LogTrace: Control listening on port N) and Windows
# Firewall prompts for UnrealGame on the first launches - press Escape on that prompt so it does not cover the capture.
Start-Sleep -Seconds 12
try { $wsh0 = New-Object -ComObject WScript.Shell; if ($wsh0.AppActivate("Windows Security")) { Start-Sleep -Milliseconds 400; Add-Type -AssemblyName System.Windows.Forms; [System.Windows.Forms.SendKeys]::SendWait("{ESC}"); Write-Host "firewall prompt dismissed" } } catch {}
Start-Sleep -Seconds ([Math]::Max(1, $WaitSeconds - 12))
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
function Capture-Screen([string]$path) {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
    Write-Host "captured $path"
}
Capture-Screen (Join-Path $shots "$Shot.png")
if ($Tab) {
    try {
        $wsh = New-Object -ComObject WScript.Shell
        $null = $wsh.AppActivate($p.Id)
        Start-Sleep -Milliseconds 500
        [System.Windows.Forms.SendKeys]::SendWait("{TAB}")
        Start-Sleep -Seconds 3
        $boardShot = ($Shot -replace "_camp$", "_board") + ".png"
        Capture-Screen (Join-Path $shots $boardShot)
    } catch { Write-Host "tab capture skipped: $_" }
}
$alive = -not $p.HasExited
Write-Host ("process alive after {0:N0} s: {1} (pid {2})" -f ((Get-Date) - $t0).TotalSeconds, $alive, $p.Id)
# The archive root Challenge.exe is a bootstrap that launches Challenge/Binaries/Win64/Challenge.exe and waits: stop both.
if ($alive) { Stop-Process -Id $p.Id -Force }
$exeDir = Split-Path -Parent $exe
Get-Process -Name Challenge -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$exeDir*" } | ForEach-Object { Write-Host "stopping child $($_.Id) $($_.Path)"; Stop-Process -Id $_.Id -Force }
Start-Sleep -Seconds 2
# Development archives log inside the archive; Shipping / installed builds save under %LOCALAPPDATA%\Challenge\Saved
# (FApp::IsInstalled) - and a Shipping build without bUseLoggingInShipping writes no log at all.
$logDirs = @((Join-Path (Split-Path -Parent $exe) "Challenge\Saved\Logs"), (Join-Path $env:LOCALAPPDATA "Challenge\Saved\Logs"))
$log = $logDirs | ForEach-Object { Get-ChildItem (Join-Path $_ "*.log") -ErrorAction SilentlyContinue } | Where-Object { $_.LastWriteTime -gt $t0 } | Sort-Object LastWriteTime | Select-Object -Last 1 | ForEach-Object { $_.FullName }
$logDir = $logDirs -join " | "
if ($log -and (Test-Path $log)) {
    Copy-Item $log (Join-Path $root "Saved\Generated\$LogName") -Force
    Write-Host "log copied to Saved/Generated/$LogName"
} else { Write-Host "no game log at $log" }
