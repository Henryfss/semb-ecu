# Gera os PNG do painel: 800x480 (pixel a pixel da tela) e 3x (apresentacao).
# Uso: powershell -ExecutionPolicy Bypass -File exportar.ps1
$chrome = "$env:ProgramFiles\Google\Chrome\Application\chrome.exe"
$html = 'file:///' + ((Join-Path $PSScriptRoot 'painel.html') -replace '\\', '/')
$perfil = Join-Path $env:TEMP 'painel-chrome'
foreach ($estado in 'rodando', 'pronto', 'alerta') {
    foreach ($escala in 1, 3) {
        $sufixo = if ($escala -eq 1) { '800x480' } else { 'grande' }
        $saida = Join-Path $PSScriptRoot "painel-$estado-$sufixo.png"
        $opcoes = @('--headless=new', '--disable-gpu', '--hide-scrollbars', "--user-data-dir=`"$perfil`"",
            "--force-device-scale-factor=$escala", '--window-size=800,480', '--virtual-time-budget=6000',
            "--screenshot=`"$saida`"", "`"$html`?estado=$estado`"")
        Start-Process $chrome -ArgumentList $opcoes -Wait -WindowStyle Hidden
    }
}
