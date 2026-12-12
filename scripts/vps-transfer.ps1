<#
.SYNOPSIS
  Uploads a file or folder from Windows to an Ubuntu VPS over SSH.

.DESCRIPTION
  Uses the OpenSSH client that ships with Windows 10 and 11 (ssh.exe, scp.exe).
  Nothing else needs to be installed.

  Edit the "VPS configuration" block below once, then run:

      .\vps-transfer.ps1
      .\vps-transfer.ps1 -Source C:\site\dist -Dest /var/www/app/
      .\vps-transfer.ps1 -Source .\backup.zip -Yes

  If PowerShell refuses to run the script:
      Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
#>
param(
    [string]$Source,          # local file or folder; asked for when omitted
    [string]$Dest,            # remote folder; defaults to $DefaultDest
    [switch]$Yes              # skip the confirmation question
)

# ---------------- VPS configuration ----------------
$VpsHost     = "YOUR_VPS_IP"
$VpsUser     = "root"
$VpsPort     = 22
$SshKey      = "$env:USERPROFILE\.ssh\id_ed25519"   # leave as is to use a password if this file does not exist
$DefaultDest = "/var/www/"
# ---------------------------------------------------

$ErrorActionPreference = "Stop"

function Fail([string]$Message) {
    Write-Host "Error: $Message" -ForegroundColor Red
    exit 1
}

foreach ($tool in "ssh", "scp") {
    if (-not (Get-Command "$tool.exe" -ErrorAction SilentlyContinue)) {
        Fail "$tool.exe was not found. Enable it in Settings > System > Optional features > OpenSSH Client."
    }
}
if ($VpsHost -eq "YOUR_VPS_IP") {
    Fail "Open this script and set `$VpsHost (and `$VpsUser) in the VPS configuration block first."
}

Write-Host ""
Write-Host "======================================" -ForegroundColor Cyan
Write-Host "        VPS FILE TRANSFER"              -ForegroundColor Cyan
Write-Host "======================================" -ForegroundColor Cyan
Write-Host "Server: $VpsUser@$VpsHost"
Write-Host "Port:   $VpsPort"
Write-Host ""

# --- Source ---
if (-not $Source) {
    $Source = Read-Host "Local file or folder path"
}
$Source = $Source.Trim().Trim('"')          # paths dragged into the window arrive quoted
if (-not $Source -or -not (Test-Path -LiteralPath $Source)) {
    Fail "Source does not exist: $Source"
}
$SourceItem = Get-Item -LiteralPath $Source
$SourcePath = $SourceItem.FullName

# --- Destination ---
if (-not $Dest) {
    $answer = Read-Host "Remote folder [$DefaultDest]"
    $Dest = if ($answer.Trim()) { $answer.Trim() } else { $DefaultDest }
}
if (-not $Dest.StartsWith("/")) {
    Fail "The remote folder must be an absolute Linux path such as /var/www/ (got: $Dest)"
}
if (-not $Dest.EndsWith("/")) { $Dest += "/" }

# --- SSH options shared by ssh and scp ---
$sshOptions = @()
if (Test-Path -LiteralPath $SshKey) {
    $sshOptions += @("-i", $SshKey)
    $auth = "key $SshKey"
} else {
    $auth = "password (key not found: $SshKey)"
}

$kind = if ($SourceItem.PSIsContainer) { "folder" } else { "file" }
Write-Host ""
Write-Host "Source:      $SourcePath ($kind)"
Write-Host "Destination: ${VpsUser}@${VpsHost}:$Dest"
Write-Host "Login:       $auth"
Write-Host ""

if (-not $Yes) {
    $confirm = Read-Host "Continue transfer? (y/n)"
    if ($confirm -notmatch '^[yY]') {
        Write-Host "Transfer cancelled."
        exit 0
    }
}

# --- Create the remote folder ---
# The path is wrapped in single quotes for the remote shell; embedded quotes are escaped.
$quotedDest = "'" + $Dest.Replace("'", "'\''") + "'"
Write-Host "Connecting to VPS..." -ForegroundColor Cyan
& ssh.exe @sshOptions -p $VpsPort "$VpsUser@$VpsHost" "mkdir -p -- $quotedDest"
if ($LASTEXITCODE -ne 0) {
    Fail "Could not connect or create $Dest on the server (ssh exit code $LASTEXITCODE)."
}

# --- Transfer ---
# -r copies folders, -p keeps modification times, -C compresses in transit.
# A folder is copied as a folder: C:\site\dist -> /var/www/dist
Write-Host "Starting transfer..." -ForegroundColor Cyan
$started = Get-Date
& scp.exe @sshOptions -P $VpsPort -r -p -C -- $SourcePath "${VpsUser}@${VpsHost}:$Dest"
$code = $LASTEXITCODE
$seconds = [int]((Get-Date) - $started).TotalSeconds

Write-Host ""
if ($code -eq 0) {
    Write-Host "Transfer completed successfully in $seconds s." -ForegroundColor Green
    exit 0
}
Write-Host "Transfer failed (scp exit code $code)." -ForegroundColor Red
exit 1
