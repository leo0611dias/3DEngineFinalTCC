param(
    [Parameter(Mandatory = $true)]
    [string]$Path
)

if(-not (Test-Path -LiteralPath $Path)) {
    Write-Error "Metrics file not found: $Path"
    exit 1
}

$rows = Import-Csv -LiteralPath $Path
if($rows.Count -eq 0) {
    Write-Error "Metrics file is empty: $Path"
    exit 1
}

function Get-Average {
    param(
        [object[]]$Rows,
        [string]$Column
    )

    $values = @()
    foreach($row in $Rows) {
        $raw = $row.$Column
        if($null -ne $raw -and $raw -ne '') {
            $values += [double]::Parse($raw, [Globalization.CultureInfo]::InvariantCulture)
        }
    }

    if($values.Count -eq 0) {
        return 0
    }

    return ($values | Measure-Object -Average).Average
}

$columns = @(
    'fps',
    'visible_triangles',
    'total_triangles',
    'rasterized_pixels',
    'update_ms',
    'render_ms',
    'prep_ms',
    'geo_ms',
    'projection_ms',
    'lighting_ms',
    'visibility_ms'
)

Write-Output "Metrics summary for: $Path"
Write-Output ""
Write-Output "| Metric | Average |"
Write-Output "| --- | ---: |"

foreach($column in $columns) {
    $average = Get-Average -Rows $rows -Column $column
    Write-Output ([string]::Format([Globalization.CultureInfo]::InvariantCulture, "| {0} | {1:F4} |", $column, $average))
}
