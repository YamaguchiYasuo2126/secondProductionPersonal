# カードの文言はUpgradeMenu::Drawの行番号と合わせる。
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$labels = @('フェーズクリア！ 強化を1つ選択', 'ボス撃破！ 新しい能力を1つ選択', '強化は武器を切り替えても保持されます',
    '1：多重射撃', '2：連撃の心得', '3：集中',
    '1：敵間跳弾', '2：裂波の斧', '3：見切り',
    '弓の同時発射 ＋1本', '弓・斧の通常後隙 −15％', '最大まで溜める区間 −20％',
    '命中後に別の敵へ1回跳ぶ', '3段目：前方へ斬撃', '回避直後に攻撃をすり抜けると',
    '通常・チャージ共通', 'コンボのテンポを強化', '長押し開始の猶予は維持',
    '跳弾は威力65％・壁で遮断', 'チャージ：四方へ斬撃', '敵だけ0.8秒スロー／再使用3秒',
    '選択中', '← → / 1・2・3 / 左スティック：選択', 'Enter・SPACE / パッドA：決定・HP回復', '取得済み・上限：他を選択')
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
        $graphics.DrawString($labels[$row], $font, [System.Drawing.Brushes]::White,
            [System.Drawing.RectangleF]::new(0, 40 * $row, 640, 40), $format)
    }
    $bitmap.Save([IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../Resources/UI/upgrade-menu.png')), [System.Drawing.Imaging.ImageFormat]::Png)
} finally { $format.Dispose(); $font.Dispose(); $graphics.Dispose(); $bitmap.Dispose() }
