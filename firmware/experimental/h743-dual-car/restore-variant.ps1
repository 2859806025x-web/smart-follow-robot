param([Parameter(Mandatory=$true)][string]$Variant,[Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference='Stop'
$manifest=Get-Content -Raw -Encoding UTF8 (Join-Path $PSScriptRoot 'variants.json') | ConvertFrom-Json
$map=$manifest.PSObject.Properties[$Variant]
if(!$map){throw "Unknown variant: $Variant"}
$destination=[IO.Path]::GetFullPath($Destination)
if(Test-Path -LiteralPath $destination){throw "Destination must be a NEW directory."}
$repo=(git -C $PSScriptRoot rev-parse --show-toplevel).Trim()
if($LASTEXITCODE -ne 0){throw "Git repository unavailable"}
$base='f1e7250224a3e4ce038d15a9a5e04fbb0b739ca4'
$prefix='firmware/h743-cubeide'
$temp=Join-Path ([IO.Path]::GetTempPath()) ('robot-restore-'+[guid]::NewGuid())
New-Item -ItemType Directory $temp | Out-Null
$zip=Join-Path $temp 'base.zip'
git -C $repo archive --format=zip "--output=$zip" $base "$prefix/Core" "$prefix/Components" "$prefix/Drivers" "$prefix/.project" "$prefix/.cproject" "$prefix/.settings" "$prefix/SmartFollow_H743.ioc" "$prefix/STM32H743VITX_FLASH.ld"
if($LASTEXITCODE -ne 0){throw "Unable to archive pinned baseline; temporary directory: $temp"}
Expand-Archive -LiteralPath $zip -DestinationPath (Join-Path $temp 'unpacked')
$src=Join-Path (Join-Path $temp 'unpacked') $prefix
New-Item -ItemType Directory $destination | Out-Null
Get-ChildItem -LiteralPath $src -Force | Copy-Item -Destination $destination -Recurse
foreach($entry in $map.Value.PSObject.Properties){
  $target=Join-Path $destination $entry.Name
  New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
  Copy-Item -LiteralPath (Join-Path $PSScriptRoot $entry.Value) -Destination $target
}
Write-Output "Restored $Variant at $destination. No firmware built or flashed. Temporary archive retained at $temp."
