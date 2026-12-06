param(
    [Parameter(Mandatory)][string]$Probe,
    [Parameter(Mandatory)][string]$Reference,
    [Parameter(Mandatory)][string]$Prism,
    [Parameter(Mandatory)][string]$Report
)
$ErrorActionPreference = 'Stop'
function Measure-Cuts([string]$Plugin,[int]$Rate,[int]$Cutoff) {
    $lines = & $Probe $Plugin $Rate $Cutoff
    if ($LASTEXITCODE -ne 0) { throw "Falha ao medir $Plugin" }
    $points = @{}
    foreach ($line in $lines | Select-Object -Skip 1) {
        if ($line -notmatch '^(Low Cut|High Cut) (\S+) .* Q([12]) (.+)$') { throw "Resultado inesperado: $line" }
        $key = "$($Matches[1])/$($Matches[2])/$($Matches[3])"
        $values = $Matches[4].Split(' ')
        if ($values.Count -ne 5) { throw "Medição incompleta: $line" }
        $points[$key] = $values
    }
    if ($points.Count -ne 24) { throw "Faltam combinações em $Plugin" }
    return $points
}
$rows = foreach ($case in @(@(44100,200),@(48000,1000),@(48000,10000),@(96000,5000))) {
    $rate,$cutoff = $case
    $a = Measure-Cuts $Reference $rate $cutoff
    $b = Measure-Cuts $Prism $rate $cutoff
    foreach ($key in $a.Keys | Sort-Object) {
        $shape,$slope,$q = $key.Split('/')
        $frequencies = @(($cutoff*.5),($cutoff*.8),$cutoff,($cutoff*1.25),($cutoff*2))
        for ($i=0; $i -lt 5; $i++) {
            $ref = [double]::Parse($a[$key][$i],[cultureinfo]::InvariantCulture)
            $actual = [double]::Parse($b[$key][$i],[cultureinfo]::InvariantCulture)
            [pscustomobject]@{RateHz=$rate; CutoffHz=$cutoff; Shape=$shape; Slope=$slope; Q=$q; ToneHz=$frequencies[$i]; ReferenceDb=$ref; PrismDb=$actual; DifferenceDb=($actual-$ref)}
        }
    }
}
$rows | Export-Csv -LiteralPath $Report -NoTypeInformation -Encoding UTF8
