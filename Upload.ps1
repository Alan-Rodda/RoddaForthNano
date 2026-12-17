param([Parameter(Mandatory)][ValidatePattern('^COM[0-9]+$')][string]$Port, [switch]$OldBootloader)
$ErrorActionPreference = 'Stop'
$base = "$env:LOCALAPPDATA\Arduino15\packages\arduino\tools\avrdude"
$tool = Get-ChildItem $base -Directory | Where-Object {
    (Test-Path "$($_.FullName)\bin\avrdude.exe") -and (Test-Path "$($_.FullName)\etc\avrdude.conf")
} | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (!$tool) { throw 'Install Arduino AVR Boards in Boards Manager first.' }
$baud = if ($OldBootloader) { 57600 } else { 115200 }
Push-Location $PSScriptRoot
try {
    & "$($tool.FullName)\bin\avrdude.exe" -C "$($tool.FullName)\etc\avrdude.conf" -p atmega328p -c arduino -P $Port -b $baud -D -U 'flash:w:RoddaForthNano.hex:i'
    if ($LASTEXITCODE -ne 0) { throw 'Upload or verification failed.' }
} finally { Pop-Location }
