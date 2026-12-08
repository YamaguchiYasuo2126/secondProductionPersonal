# 文言変更後に実行する。GameScene::DrawPhaseHudと行番号・寸法を合わせる。
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$labels = @('フェーズ', '／', '生存', '未出現', '準備中', '戦闘中', '次のフェーズへ', '全フェーズ クリア！', 'クリア画面へ', '出現位置を探しています', '', '強化を選択中', 'HP', 'BOSS：石の番人', '倒れました', 'R / A：最初から再挑戦', '', '通常後隙（％）', '同時発射', '溜め区間（％）', 'BOSS出現！', '弓：敵間跳弾', '斧：裂波', '見切り：習得', '見切り：準備中', '見切り！ 敵スロー' )
$bitmap = [System.Drawing.Bitmap]::new(640, 40 * $labels.Count, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$font = [System.Drawing.Font]::new('Yu Gothic UI', 22, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$format = [System.Drawing.StringFormat]::new()
$format.Alignment = [System.Drawing.StringAlignment]::Center
$format.LineAlignment = [System.Drawing.StringAlignment]::Center
try {
    $graphics.Clear([System.Drawing.Color]::Transparent)
    $graphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    for ($row = 0; $row -lt $labels.Count; ++$row) {
        $graphics.DrawString($labels[$row], $font, [System.Drawing.Brushes]::White,
            [System.Drawing.RectangleF]::new(0, 40 * $row, 640, 40), $format)
    }
    for ($digit = 0; $digit -lt 10; ++$digit) {
        $graphics.DrawString([string]$digit, $font, [System.Drawing.Brushes]::White,
            [System.Drawing.RectangleF]::new(32 * $digit, 400, 32, 40), $format)
    }
    $destination = Join-Path $PSScriptRoot '../Resources/UI/phase-hud.png'
    $bitmap.Save([IO.Path]::GetFullPath($destination), [System.Drawing.Imaging.ImageFormat]::Png)
} finally {
    $format.Dispose()
    $font.Dispose()
    $graphics.Dispose()
    $bitmap.Dispose()
}
