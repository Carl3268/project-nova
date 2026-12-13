@echo off
setlocal
set "NOVA_DEST=%~dp0"
powershell.exe -NoLogo -NoProfile -Command ^
  "$ErrorActionPreference = 'Stop';" ^
  "$folder = $env:NOVA_DEST;" ^
  "$target = Join-Path $folder 'NOVA.exe';" ^
  "$expected = 'a60280b0dbf739cc764c368e8f9df30a95d8b38082fc1e1b5238f231cfca7399';" ^
  "$temp = Join-Path $folder ([IO.Path]::GetRandomFileName());" ^
  "$base = 'https://raw.githubusercontent.com/Carl3268/project-nova/main/windows/nova-1.1/';" ^
  "try {" ^
  "  if (Test-Path -LiteralPath $target) {" ^
  "    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -eq $expected) { Write-Host 'NOVA.exe da san sang.'; exit 0 }" ^
  "    throw 'Da co NOVA.exe khac. Vui long doi ten tep cu va thu lai.';" ^
  "  }" ^
  "  $output = [IO.File]::Open($temp, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write);" ^
  "  try {" ^
  "    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12;" ^
  "    $client = New-Object Net.WebClient;" ^
  "    foreach ($i in 1..17) {" ^
  "      $name = 'NOVA.part{0:D2}' -f $i;" ^
  "      $part = Join-Path $folder ('windows\nova-1.1\' + $name);" ^
  "      Write-Host ('NOVA  ' + $i + '/17');" ^
  "      if (Test-Path -LiteralPath $part -PathType Leaf) { $bytes = [IO.File]::ReadAllBytes($part) } else { $bytes = $client.DownloadData($base + $name) };" ^
  "      $output.Write($bytes,0,$bytes.Length);" ^
  "    }" ^
  "  } finally { $output.Dispose() };" ^
  "  if ((Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash -ne $expected) { throw 'Sai SHA-256. Kiem tra cac phan va thu lai.' };" ^
  "  [IO.File]::Move($temp,$target);" ^
  "  Write-Host ('Da kiem tra SHA-256. Mo ' + $target);" ^
  "} catch { Write-Host $_.Exception.Message; exit 1 } finally { if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Force } }"
set "result=%errorlevel%"
pause
exit /b %result%
