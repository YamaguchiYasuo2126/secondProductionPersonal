# 文言変更後は pwsh -File DirectXGame/Tools/GenerateWeaponRingLabels.ps1 でラベル画像を再生成する。
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$labels = @('武器選択', '弓', '斧', 'Tab を離す：装備', '1：弓 / 2：斧・マウス：選択', '右クリック：キャンセル', 'Tab / LB 長押し：武器切り替え', '装備中', '選択中', 'LB を離す：装備', '右スティック：選択', 'B ボタン：キャンセル')
# C++のDrawLabelと共通の寸法。1行640×40ピクセルで配置する。
$bitmap = [System.Drawing.Bitmap]::new(640, 40 * $labels.Count, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$font = [System.Drawing.Font]::new('Yu Gothic UI', 20, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$format = [System.Drawing.StringFormat]::new()
$format.Alignment = [System.Drawing.StringAlignment]::Center
$format.LineAlignment = [System.Drawing.StringAlignment]::Center
try {
    $graphics.Clear([System.Drawing.Color]::Transparent)
    $graphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    for ($row = 0; $row -lt $labels.Count; ++$row) {
        $rectangle = [System.Drawing.RectangleF]::new(0, 40 * $row, 640, 40)
        $graphics.DrawString($labels[$row], $font, [System.Drawing.Brushes]::White, $rectangle, $format)
    }
    $destination = Join-Path $PSScriptRoot '../Resources/UI/weapon-ring-labels.png'
    $bitmap.Save([System.IO.Path]::GetFullPath($destination), [System.Drawing.Imaging.ImageFormat]::Png)
} finally {
    $format.Dispose()
    $font.Dispose()
    $graphics.Dispose()
    $bitmap.Dispose()
}
