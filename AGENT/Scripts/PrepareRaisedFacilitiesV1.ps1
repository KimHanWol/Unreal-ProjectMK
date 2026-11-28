Add-Type -AssemblyName System.Drawing
$TaskRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$AssetDir = Join-Path $TaskRoot 'Content/Asset/RaisedFacilitiesV1/Source'
New-Item -ItemType Directory -Force -Path $AssetDir | Out-Null

function Resize-Sprite($SourcePath, $Name, [int]$Width, [int]$Height, [bool]$Crop = $false, [int]$CanvasHeight = 0) {
    $Source = [System.Drawing.Bitmap]::FromFile($SourcePath)
    $Left = 0; $Top = 0; $Right = $Source.Width - 1; $Bottom = $Source.Height - 1
    if ($Crop) {
        $Left = $Source.Width; $Top = $Source.Height; $Right = 0; $Bottom = 0
        for ($Y = 0; $Y -lt $Source.Height; $Y++) {
            for ($X = 0; $X -lt $Source.Width; $X++) {
                if ($Source.GetPixel($X, $Y).A -gt 200) {
                    $Left = [Math]::Min($Left, $X); $Top = [Math]::Min($Top, $Y)
                    $Right = [Math]::Max($Right, $X); $Bottom = [Math]::Max($Bottom, $Y)
                }
            }
        }
    }
    if ($Height -eq 0) { $Height = [Math]::Round($Width * ($Bottom - $Top + 1) / ($Right - $Left + 1)) }
    if ($CanvasHeight -eq 0) { $CanvasHeight = $Height }
    $Output = [System.Drawing.Bitmap]::new($Width, $CanvasHeight, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $Graphics = [System.Drawing.Graphics]::FromImage($Output)
    $Graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $Graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $Graphics.DrawImage($Source, [System.Drawing.Rectangle]::new(0, 0, $Width, $Height), $Left, $Top, $Right-$Left+1, $Bottom-$Top+1, [System.Drawing.GraphicsUnit]::Pixel)
    $Graphics.Dispose(); $Source.Dispose()
    for ($Y = 0; $Y -lt $Output.Height; $Y++) {
        for ($X = 0; $X -lt $Output.Width; $X++) {
            $Color = $Output.GetPixel($X, $Y)
            $Alpha = if ($Color.A -gt 127) { 255 } else { 0 }
            $Output.SetPixel($X, $Y, [System.Drawing.Color]::FromArgb($Alpha, $Color.R, $Color.G, $Color.B))
        }
    }
    $Output.Save((Join-Path $AssetDir ($Name+'.png')), [System.Drawing.Imaging.ImageFormat]::Png)
    $Output.Dispose()
}

$Generated = 'C:/Users/wssh0/.codex/generated_images/01a14e2b-6aff-76e0-b68a-a4e91adb82de'
Copy-Item -LiteralPath "$Generated/exec-0e04ef1e-3c73-494b-b4ce-99b2be2cc68d.png" -Destination "$AssetDir/deck-original.png"
Copy-Item -LiteralPath "$Generated/exec-8b50b888-0a3f-43c1-a9d3-fbc31709f775.png" -Destination "$AssetDir/planter-original.png"
Resize-Sprite "$AssetDir/deck-original.png" 'DeckStrip' 96 16 $true 32
Resize-Sprite "$AssetDir/deck-original.png" 'FacilityDeckSingle' 32 16 $true 32
Resize-Sprite "$AssetDir/planter-original.png" 'TreePlanter' 32 32 $true
$Strip = [System.Drawing.Bitmap]::FromFile("$AssetDir/DeckStrip.png")
$Names = @('FacilityDeckLeft', 'FacilityDeck', 'FacilityDeckRight')
for ($Index = 0; $Index -lt 3; $Index++) {
    $Tile = $Strip.Clone([System.Drawing.Rectangle]::new($Index*32,0,32,32), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $Tile.Save((Join-Path $AssetDir ($Names[$Index]+'.png')), [System.Drawing.Imaging.ImageFormat]::Png)
    $Tile.Dispose()
}
$Strip.Dispose()
Resize-Sprite "$TaskRoot/Content/Asset/ForestryBoardV2/Source/LumberyardEnclosure.png" 'LumberyardEnclosure' 704 20
