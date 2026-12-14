# .\preparar.ps1          poe a ECU no modo da demonstracao (so na memoria)
# .\preparar.ps1 normal   reinicia a ECU no modo normal, 500 kbit/s
param([string]$Modo='demo')
$l="$(usbipd list | Select-String '0483:')"
if(-not $l){ 'ST-Link ausente: reencaixe o USB dele.'; exit 1 }
if($l -match '^\s*(\d+-\d+)' -and $l -notmatch 'Attached'){ usbipd attach --wsl --busid $Matches[1] 2>$null; Start-Sleep 4 }
$sh=[IO.File]::ReadAllText("$PSScriptRoot\ecu.sh").Replace("`r","") + "`n#"
$e="$($sh | wsl -d Ubuntu -- bash -s $Modo)"
$certo=if($Modo -eq 'demo'){'0x411c0027'}else{'0x011c0001'}
if($e -match "BTR=$certo"){ "ECU pronta ($Modo). Cartao SD: " + $(if($e -match 'SD=1'){'gravando'}else{'SEM CARTAO'}) }else{ "Falhou: $e"; exit 1 }