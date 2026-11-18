<#
.SYNOPSIS
    NemoEngine を使うゲームプロジェクトを Template から作成します。
.EXAMPLE
    .\Tool\New_GameProject.ps1 -Name ShootingGame
.EXAMPLE
    .\Tool\New_GameProject.ps1 -Name ShootingGame -DryRun
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_]*$')]
    [string]$Name,

    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

# このスクリプトはリポジトリ直下の Tool/ に置く。
$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$gameProjectsDir = Join-Path $repoRoot 'GameProject'
$templateDir = Join-Path $gameProjectsDir 'Template'
$destinationDir = Join-Path $gameProjectsDir $Name
$solutionPath = Join-Path $repoRoot 'CG2_DirectXGame.slnx'
$templateProjectPath = Join-Path $templateDir 'Template.vcxproj'
$templateFiltersPath = Join-Path $templateDir 'Template.vcxproj.filters'

if (Test-Path -LiteralPath $destinationDir) {
    throw "同名のゲームプロジェクトが既にあります: $destinationDir"
}

# 生成物や .vcxproj.user をコピーしないよう、必要なものだけを列挙する。
$sourceDirectories = @('Game', 'Resources', 'Shaders')
$sourceFiles = @('main.cpp', 'Template.vcxproj', 'Template.vcxproj.filters')
foreach ($nameToCheck in ($sourceDirectories + $sourceFiles)) {
    $sourcePath = Join-Path $templateDir $nameToCheck
    if (-not (Test-Path -LiteralPath $sourcePath)) {
        throw "Template の必要なファイルが見つかりません: $sourcePath"
    }
}
if (-not (Test-Path -LiteralPath $solutionPath)) {
    throw "ソリューションが見つかりません: $solutionPath"
}

$projectText = [System.IO.File]::ReadAllText($templateProjectPath)
$solutionText = [System.IO.File]::ReadAllText($solutionPath)
$filtersText = [System.IO.File]::ReadAllText($templateFiltersPath)

# 書き込む前に、コピー元の形式と参照先を検査する。
$guidPattern = '<ProjectGuid>\{[0-9A-Fa-f-]{36}\}</ProjectGuid>'
$guidMatches = [regex]::Matches($projectText, $guidPattern)
if ($guidMatches.Count -ne 1) {
    throw 'Template.vcxproj の ProjectGuid が想定と違います'
}

$rootNamespaceTag = '<RootNamespace>Template</RootNamespace>'
if (([regex]::Matches($projectText, [regex]::Escape($rootNamespaceTag))).Count -ne 1) {
    throw 'Template.vcxproj の RootNamespace が想定と違います'
}

$engineReference = '..\..\Engine\NemoEngine.vcxproj'
if (-not $projectText.Contains($engineReference)) {
    throw 'Template の NemoEngine 参照が想定と違います'
}
if (-not (Test-Path -LiteralPath (Join-Path $templateDir $engineReference))) {
    throw 'NemoEngine のプロジェクトが見つかりません'
}

$solutionCloseTag = '</Solution>'
if (([regex]::Matches($solutionText, [regex]::Escape($solutionCloseTag))).Count -ne 1) {
    throw 'ソリューションファイルの形式が想定と違います'
}

$projectRelativePath = "GameProject/$Name/$Name.vcxproj"
if ($solutionText.IndexOf($projectRelativePath, [StringComparison]::OrdinalIgnoreCase) -ge 0) {
    throw "ソリューションに同じプロジェクトが既に登録されています: $projectRelativePath"
}

$newGuid = [guid]::NewGuid().ToString('D')
$newGuidTag = '<ProjectGuid>{' + $newGuid + '}</ProjectGuid>'
$projectText = $projectText.Replace($guidMatches[0].Value, $newGuidTag)
$projectText = $projectText.Replace($rootNamespaceTag, "<RootNamespace>$Name</RootNamespace>")

$newline = if ($solutionText.Contains("`r`n")) { "`r`n" } else { "`n" }
$newProjectEntry = '  <Project Path="{0}" Id="{1}" />' -f $projectRelativePath, $newGuid
$solutionText = $solutionText.Replace(
    $solutionCloseTag,
    "$newProjectEntry$newline$solutionCloseTag"
)

# パースできる XML であることを、元ファイルを変更する前に確認する。
[void]([xml]$projectText)
[void]([xml]$filtersText)
[void]([xml]$solutionText)

if ($DryRun) {
    Write-Host "確認OK: $destinationDir にプロジェクトを作成できます。"
    Write-Host 'DryRun のため、ファイルは変更していません。'
    return
}

$utf8 = [System.Text.UTF8Encoding]::new($false)
New-Item -ItemType Directory -Path $destinationDir | Out-Null

foreach ($directoryName in $sourceDirectories) {
    Copy-Item -LiteralPath (Join-Path $templateDir $directoryName) -Destination $destinationDir -Recurse -Force
}
Copy-Item -LiteralPath (Join-Path $templateDir 'main.cpp') -Destination $destinationDir
Copy-Item -LiteralPath $templateFiltersPath -Destination (Join-Path $destinationDir "$Name.vcxproj.filters")

[System.IO.File]::WriteAllText(
    (Join-Path $destinationDir "$Name.vcxproj"),
    $projectText,
    $utf8
)

# プロジェクトの準備が終わってから、最後にソリューションへ登録する。
[System.IO.File]::WriteAllText($solutionPath, $solutionText, $utf8)

Write-Host "ゲームプロジェクトを作成しました: $destinationDir"
Write-Host 'Visual Studio でソリューションを再読み込みしてください。'
