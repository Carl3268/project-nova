@echo off
setlocal
set "NOVA_DEST=%~dp0"
powershell.exe -NoLogo -NoProfile -Command ^
  "$ErrorActionPreference = 'Stop';" ^
  "$folder = $env:NOVA_DEST;" ^
  "$target = Join-Path $folder 'NOVA.exe';" ^
  "$expected = 'd8f9b6bde96791599088ca4714e8b3bf9cd700bcae93dad2d3495622b8a4dade';" ^
  "$temp = Join-Path $folder ([IO.Path]::GetRandomFileName());" ^
  "$base = 'https://raw.githubusercontent.com/Carl3268/project-nova/main/windows/nova-1.3/';" ^
  "try {" ^
  "  if (Test-Path -LiteralPath $target) {" ^
  "    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -eq $expected) { Write-Host 'NOVA.exe da san sang.'; exit 0 }" ^
  "    throw 'Da co NOVA.exe khac. Vui long doi ten tep cu va thu lai.';" ^
  "  }" ^
  "  $output = [IO.File]::Open($temp, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write);" ^
  "  try {" ^
  "    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12;" ^
  "    $client = New-Object Net.WebClient;" ^
  "    foreach ($i in 1..6) {" ^
  "      $name = 'NOVA.part{0:D2}' -f $i;" ^
  "      $part = Join-Path $folder ('windows\nova-1.3\' + $name);" ^
  "      Write-Host ('NOVA  ' + $i + '/6');" ^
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
