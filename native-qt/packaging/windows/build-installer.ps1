<#
.SYNOPSIS
    Interstellar Console (Qt 6) Windows 向け NSIS インストーラー（.exe）生成スクリプト

.DESCRIPTION
    Qt のインストールパスを引数 -QtDir または環境変数 QT_DIR で受け取り、
    CMake configure -> build -> windeployqt -> cpack -G NSIS の順に実行して
    インストーラー（.exe）を生成し、出力パスとサイズを表示します。

    同梱される packaging\LICENSE.Qt.txt は CMakeLists.txt の install() ルール経由で
    インストーラーへ組み込まれます（CPack 単体では Qt DLL が入らないため、
    本スクリプト内で windeployqt の出力ディレクトリを CPack へ引き渡します）。

.NOTES
    実行ポリシーに関する注意:
      Windows の既定設定ではローカルの .ps1 実行がブロックされる場合があります。
      その場合は以下のようにプロセス限定で回避するか、CurrentUser スコープで
      RemoteSigned を設定してください。

      例1（一時回避・推奨）:
        powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-installer.ps1 -QtDir "C:\Qt\6.8.1\msvc2022_64"

      例2（恒久設定）:
        Set-ExecutionPolicy -Scope CurrentUser RemoteSigned

    アイコンアセット（配置済み）:
      以下のアイコンは配置済みで、CMakeLists.txt 経由で自動組み込みされます。
        - packaging\windows\appicon.ico          (exe 埋め込み用、Navigator 由来)
        - packaging\icons\icon48_b.ico           (インストーラー本体 / Navigator ショートカット)
        - packaging\icons\icon48_g.ico           (Dome ショートカット)
        - packaging\icons\icon48_s.ico           (GUI ショートカット)
        - packaging\icons\icon48_p.ico           (Remote ショートカット)

    前提ツール:
      - CMake 3.21 以上（cpack を含む）
      - Qt 6.4 以上（bin\windeployqt.exe を含む）
      - Visual Studio 2022 (MSVC) または MinGW-w64
      - NSIS 3.03 以上（makensis.exe）

.PARAMETER QtDir
    Qt のインストールディレクトリ（例: C:\Qt\6.8.1\msvc2022_64）。
    省略時は環境変数 QT_DIR を使用します。

.PARAMETER Preset
    CMake プリセット名。windows-msvc（既定）または windows-mingw を指定します。
#>

[CmdletBinding()]
param(
    [Parameter(Mandatory = $false)]
    [string]$QtDir = $env:QT_DIR,

    [Parameter(Mandatory = $false)]
    [ValidateSet("windows-msvc", "windows-mingw")]
    [string]$Preset = "windows-msvc"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Invoke-ExternalCommand {
    param(
        [Parameter(Mandatory = $true)]
        [string]$FilePath,

        [Parameter(Mandatory = $true)]
        [string[]]$Arguments
    )

    Write-Host ("> {0} {1}" -f $FilePath, ($Arguments -join " ")) -ForegroundColor DarkGray
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw ("コマンドが終了コード {0} で失敗しました: {1}" -f $LASTEXITCODE, $FilePath)
    }
}

# Qt ディレクトリ検証
if ([string]::IsNullOrWhiteSpace($QtDir)) {
    throw "Qt のインストールパスを引数 -QtDir または環境変数 QT_DIR で指定してください。例: -QtDir 'C:\Qt\6.8.1\msvc2022_64'"
}
if (-not (Test-Path -Path $QtDir -PathType Container)) {
    throw "指定された Qt ディレクトリが存在しません: $QtDir"
}
$QtDirResolved = (Resolve-Path -Path $QtDir).Path
$WindeployQt = Join-Path $QtDirResolved "bin\windeployqt.exe"
if (-not (Test-Path -Path $WindeployQt -PathType Leaf)) {
    throw "windeployqt.exe が見つかりません: $WindeployQt"
}

# 必須ツールの確認
foreach ($cmd in @("cmake", "cpack")) {
    if (-not (Get-Command $cmd -ErrorAction SilentlyContinue)) {
        throw "$cmd が PATH に見つかりません。インストールと PATH 設定を確認してください。"
    }
}

# NSIS（makensis）の確認。PATH にない場合は標準インストール先を探索する
if (-not (Get-Command "makensis" -ErrorAction SilentlyContinue)) {
    $nsisCandidates = @(
        "C:\Program Files (x86)\NSIS",
        "C:\Program Files\NSIS"
    )
    $foundNsis = $false
    foreach ($dir in $nsisCandidates) {
        $candidate = Join-Path $dir "makensis.exe"
        if (Test-Path -Path $candidate -PathType Leaf) {
            $env:PATH = "$dir;$env:PATH"
            $foundNsis = $true
            Write-Host "NSIS を検出しました: $candidate"
            break
        }
    }
    if (-not $foundNsis) {
        throw "makensis.exe（NSIS 3.03 以上）が見つかりません。NSIS をインストールし PATH を通してください。"
    }
}

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$NativeQtDir = (Resolve-Path -Path (Join-Path $ScriptDir "..\..")).Path
$LicenseQtPath = Join-Path $NativeQtDir "packaging\LICENSE.Qt.txt"
if (-not (Test-Path -Path $LicenseQtPath -PathType Leaf)) {
    throw "Qt ライセンス案内ファイルが見つかりません: $LicenseQtPath"
}

# 必須アイコンアセットの確認（配置済み: exe 埋め込み用および 4 モード別ショートカット用）
$RequiredIcons = @(
    (Join-Path $NativeQtDir "packaging\windows\appicon.ico"),
    (Join-Path $NativeQtDir "packaging\icons\icon48_b.ico"),
    (Join-Path $NativeQtDir "packaging\icons\icon48_g.ico"),
    (Join-Path $NativeQtDir "packaging\icons\icon48_s.ico"),
    (Join-Path $NativeQtDir "packaging\icons\icon48_p.ico")
)
$MissingIcons = @($RequiredIcons | Where-Object { -not (Test-Path -Path $_ -PathType Leaf) })
if ($MissingIcons.Count -gt 0) {
    throw ("必須アイコンファイルが見つかりません: {0}" -f ($MissingIcons -join ", "))
}

$BuildDir = Join-Path $NativeQtDir "build\$Preset"
$WindeployDir = Join-Path $BuildDir "windeploy"
$QtDirCMake = $QtDirResolved -replace "\\", "/"
$WindeployDirCMake = $WindeployDir -replace "\\", "/"

if ($Preset -eq "windows-msvc") {
    $ExePath = Join-Path $BuildDir "Release\interstellar-console.exe"
} else {
    $ExePath = Join-Path $BuildDir "interstellar-console.exe"
}

Push-Location $NativeQtDir
$originalPath = $env:PATH
try {
    Write-Host "[1/4] CMake configure（プリセット: $Preset）..." -ForegroundColor Cyan
    Invoke-ExternalCommand -FilePath "cmake" -Arguments @(
        "--preset", $Preset,
        "-DCMAKE_PREFIX_PATH=$QtDirCMake",
        "-DISC_WINDEPLOY_DIR=$WindeployDirCMake"
    )

    Write-Host "[2/4] CMake build（プリセット: $Preset）..." -ForegroundColor Cyan
    Invoke-ExternalCommand -FilePath "cmake" -Arguments @(
        "--build", "--preset", $Preset
    )

    if (-not (Test-Path -Path $ExePath -PathType Leaf)) {
        throw "実行ファイルが生成されませんでした: $ExePath"
    }

    Write-Host "[3/4] windeployqt 実行（出力先: $WindeployDir）..." -ForegroundColor Cyan
    if (Test-Path -Path $WindeployDir) {
        Remove-Item -Path $WindeployDir -Recurse -Force
    }
    New-Item -Path $WindeployDir -ItemType Directory -Force | Out-Null

    # windeployqt が Qt の DLL 群を確実に解決できるよう一時的に PATH 先頭へ追加
    $QtBinDir = Join-Path $QtDirResolved "bin"
    $env:PATH = "$QtBinDir;$originalPath"
    Invoke-ExternalCommand -FilePath $WindeployQt -Arguments @(
        "--release",
        "--dir", $WindeployDir,
        $ExePath
    )
    $env:PATH = $originalPath

    Write-Host "[4/4] CPack NSIS でインストーラーを生成（LICENSE.Qt.txt を同梱）..." -ForegroundColor Cyan
    Push-Location $BuildDir
    try {
        if ($Preset -eq "windows-msvc") {
            Invoke-ExternalCommand -FilePath "cpack" -Arguments @("-C", "Release", "-G", "NSIS")
        } else {
            Invoke-ExternalCommand -FilePath "cpack" -Arguments @("-G", "NSIS")
        }
    } finally {
        Pop-Location
    }

    $installers = @(Get-ChildItem -Path $BuildDir -Filter "InterstellarConsole-*-windows-*.exe" -File | Sort-Object LastWriteTime -Descending)
    if ($installers.Count -eq 0) {
        throw "生成されたインストーラー（.exe）が見つかりません（$BuildDir）。"
    }

    $installer = $installers[0]
    $sizeMB = [Math]::Round($installer.Length / 1MB, 2)

    Write-Host ""
    Write-Host "インストーラーの生成が完了しました:" -ForegroundColor Green
    Write-Host ("  パス  : {0}" -f $installer.FullName)
    Write-Host ("  サイズ: {0:N2} MB ({1:N0} bytes)" -f $sizeMB, $installer.Length)
    Write-Host "  同梱物: interstellar-console.exe, Qt ランタイム(windeployqt), icons\icon48_{b,g,s,p}.ico（4 モード別ショートカット含む）, README.md, LICENSE.Qt.txt"
} finally {
    $env:PATH = $originalPath
    Pop-Location
}
