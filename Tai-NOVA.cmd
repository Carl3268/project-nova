@echo off
setlocal
set "NOVA_DEST=%~dp0"
powershell.exe -NoLogo -NoProfile -Command ^
  "$ErrorActionPreference = 'Stop';" ^
  "$folder = $env:NOVA_DEST;" ^
  "$target = Join-Path $folder 'NOVA.exe';" ^
  "$temp = Join-Path $folder ([IO.Path]::GetRandomFileName());" ^
  "$base = 'https://github.com/Carl3268/project-nova/releases/download/v1.11.0/';" ^
  "try {" ^
  "  [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12;" ^
  "  $client = New-Object Net.WebClient;" ^
  "  $expected = $client.DownloadString($base + 'NOVA.exe.sha256').Trim();" ^
  "  if ($expected -notmatch '^([a-fA-F0-9]{64})  NOVA\.exe$') { throw 'Sai dinh dang SHA-256.' };" ^
  "  $hash = $Matches[1];" ^
  "  if (Test-Path -LiteralPath $target) {" ^
  "    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -eq $hash) { Write-Host 'NOVA.exe da san sang.'; exit 0 }" ^
  "    throw 'Da co NOVA.exe khac. Doi ten tep cu truoc khi tai ban moi.';" ^
  "  }" ^
  "  Write-Host 'Dang tai NOVA 1.11.0 tu GitHub Releases...';" ^
  "  $client.DownloadFile($base + 'NOVA.exe',$temp);" ^
  "  if ((Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash -ne $hash) { throw 'Sai SHA-256.' };" ^
  "  [IO.File]::Move($temp,$target);" ^
  "  Write-Host ('Da kiem tra SHA-256. Mo ' + $target);" ^
  "} catch { Write-Host $_.Exception.Message; exit 1 } finally { if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Force } }"
set "result=%errorlevel%"
pause
exit /b %result%
