param([string]$Zip="$PSScriptRoot\LocalSources\VRM4U_5_9_20261211.zip")
$ErrorActionPreference='Stop'
$hash='48f6a29c0d8e168a91714c978742c8497b482714c87e7cd305ec1699c28db8be'
$url='https://github.com/ruyo/VRM4U/releases/download/v1.2026.12.11/VRM4U_5_9_20261211.zip'
if(!(Test-Path -LiteralPath $Zip)){
 $partial="$Zip.$([guid]::NewGuid()).download"
 Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $partial
 if((Get-FileHash -LiteralPath $partial).Hash -ne $hash){throw 'Unexpected VRM4U download hash'}
 Move-Item -LiteralPath $partial -Destination $Zip
}
if((Get-FileHash -LiteralPath $Zip).Hash -ne $hash){throw 'Unexpected VRM4U archive hash'}
$target="$PSScriptRoot\Unreal\Plugins\VRM4U"
if(Test-Path -LiteralPath $target){throw 'Existing plugin preserved. Review it before proceeding.'}
$stage="$PSScriptRoot\LocalSources\Plugin-$([guid]::NewGuid())"
Expand-Archive -LiteralPath $Zip -DestinationPath $stage
$descriptor=@(Get-ChildItem $stage -Recurse -Filter VRM4U.uplugin)
if($descriptor.Count -ne 1){throw 'Missing or ambiguous plugin directory'}
$dir=$descriptor[0].DirectoryName
$engine=Get-Content "$PSScriptRoot\..\UE_5.9\Engine\Binaries\Win64\UnrealEditor.modules" -Raw|ConvertFrom-Json
$plugin=Get-Content "$dir\Binaries\Win64\UnrealEditor.modules" -Raw|ConvertFrom-Json
if(!$engine.BuildId -or $engine.BuildId -ne $plugin.BuildId){throw 'Build IDs differ. Do not load incompatible binaries.'}
New-Item -ItemType Directory -Force "$PSScriptRoot\Unreal\Plugins"|Out-Null
Copy-Item -LiteralPath $dir -Destination $target -Recurse
"Installed locally. Confirm editor plugin loading and check the importer on a test copy before batch work."
