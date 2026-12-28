<#
.SYNOPSIS
    Interstellar Console Qt (Qt 6) Windows 向け MSIX パッケージ生成スクリプト

.DESCRIPTION
    CMake configure -> build -> ステージングフォルダ配置 -> windeployqt ->
    AppxManifest.xml 生成 -> makeappx pack -> （証明書指定時のみ）signtool sign
    の順に実行し、InterstellarConsole-<version>-windows-x64.msix を生成します。

    Desktop Bridge（Win32 フルトラスト）方式で既存アプリをそのままパッケージ化します。
    MSIX のインストール先は読み取り専用のため、アプリ本体の IO ディレクトリ既定値は
    QStandardPaths::AppDataLocation 配下（isc_io / isc_remote）へ変更済みです。

.NOTES
    実行ポリシーに関する注意:
      Windows の既定設定ではローカルの .ps1 実行がブロックされる場合があります。
      その場合は以下のようにプロセス限定で回避するか、CurrentUser スコープで
      RemoteSigned を設定してください。

      例1（一時回避・推奨）:
        powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-msix.ps1 -QtDir "C:\Qt\6.8.1\msvc2022_64"

      例2（恒久設定）:
        Set-ExecutionPolicy -Scope CurrentUser RemoteSigned

    証明書・パスワードの扱い:
      - 証明書ファイル（.pfx）やパスワードはリポジトリに含めないでください。
      - パスワードはコマンドライン引数ではなく、環境変数 MSIX_CERT_PASSWORD のみで
        受け取ります（プロセス一覧やシェル履歴への残存を抑止するため）。
      - MSIX_CERT_PATH（または -CertPath）が未指定の場合は未署名の MSIX を生成し、
        そのままでは Windows にインストールできない旨を警告表示します。

    アイコンアセット（配置済み）:
      native-qt\packaging\windows\msix\Assets\ 配下に、ルート用および
      4 起動モード別サブディレクトリ（navigator / dome / gui / remote、
      高 DPI 用 .scale-200.png を含む）の必須 PNG アセットが配置済みです
      （構成一覧と差し替え時の生成手順例は native-qt\README.md の「MSIX 配布」節を参照）。
        - navigator\StoreLogo.png              (50x50、Properties/Logo 参照)
        - {navigator,dome,gui,remote}\Square44x44Logo.png    (44x44)
        - {navigator,dome,gui,remote}\Square150x150Logo.png  (150x150)

    前提ツール:
      - CMake 3.21 以上
      - Qt 6.4 以上（bin\windeployqt.exe を含む）
      - Visual Studio 2022 (MSVC) または MinGW-w64
      - Windows 10/11 SDK（makeappx.exe および signtool.exe）

.PARAMETER QtDir
    Qt のインストールディレクトリ（例: C:\Qt\6.8.1\msvc2022_64）。
    省略時は環境変数 QT_DIR を使用します。

.PARAMETER Version
    パッケージバージョン（例: 0.1.0 または 0.1.0.0）。
    省略時は環境変数 VERSION、さらに未指定なら CMakeLists.txt の project(VERSION ...) から取得します。
    AppxManifest.xml には 4 桁（Major.Minor.Build.Revision）へ整形して埋め込みます。

.PARAMETER CertPath
    署名用 PFX 証明書のパス。省略時は環境変数 MSIX_CERT_PATH を使用します。
    未指定の場合は未署名パッケージを生成して警告を表示します。
    パスワードは環境変数 MSIX_CERT_PASSWORD のみから読み取ります。

.PARAMETER Publisher
    AppxManifest.xml の Identity Publisher 値。省略時は環境変数 MSIX_PUBLISHER、
    さらに未指定なら "CN=Misato Observatory" を使用します。
    署名証明書の Subject と完全一致させる必要があります。

.PARAMETER IdentityName
    AppxManifest.xml の Identity Name 値。省略時は環境変数 MSIX_IDENTITY_NAME、
    さらに未指定なら "MisatoObservatory.InterstellarConsoleQt" を使用します。

.PARAMETER TimestampUrl
    signtool 用のタイムスタンプサーバ URL（任意）。省略時は環境変数 MSIX_TIMESTAMP_URL を使用します。

.PARAMETER WindowsSdkBinDir
    makeappx.exe / signtool.exe が配置された Windows SDK の bin ディレクトリ（任意）。
    省略時は環境変数 WINDOWS_SDK_BIN_DIR、さらに未指定なら PATH と Windows Kits 配下を自動探索します。

.PARAMETER Preset
    CMake プリセット名。windows-msvc（既定）または windows-mingw を指定します。
#>

[CmdletBinding()]
param(
    [Parameter(Mandatory = $false)]
    [string]$QtDir = $env:QT_DIR,

    [Parameter(Mandatory = $false)]
    [string]$Version = $env:VERSION,

    [Parameter(Mandatory = $false)]
    [string]$CertPath = $env:MSIX_CERT_PATH,

    [Parameter(Mandatory = $false)]
    [string]$Publisher = $env:MSIX_PUBLISHER,

    [Parameter(Mandatory = $false)]
    [string]$IdentityName = $env:MSIX_IDENTITY_NAME,

    [Parameter(Mandatory = $false)]
    [string]$TimestampUrl = $env:MSIX_TIMESTAMP_URL,

    [Parameter(Mandatory = $false)]
    [string]$WindowsSdkBinDir = $env:WINDOWS_SDK_BIN_DIR,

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

    # /p の直後の引数（signtool の証明書パスワード等）はログへ出さずマスクする
    $displayArgs = New-Object System.Collections.Generic.List[string]
    $maskNext = $false
    foreach ($arg in $Arguments) {
        if ($maskNext) {
            $displayArgs.Add("***")
            $maskNext = $false
        } elseif ($arg -eq "/p") {
            $displayArgs.Add($arg)
            $maskNext = $true
        } else {
            $displayArgs.Add($arg)
        }
    }

    Write-Host ("> {0} {1}" -f $FilePath, ($displayArgs -join " ")) -ForegroundColor DarkGray
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw ("コマンドが終了コード {0} で失敗しました: {1}" -f $LASTEXITCODE, $FilePath)
    }
}

function Find-WindowsSdkTool {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ToolName,

        [Parameter(Mandatory = $false)]
        [string]$PreferredBinDir
    )

    # 1. 明示指定ディレクトリ
    if (-not [string]::IsNullOrWhiteSpace($PreferredBinDir)) {
        if (-not (Test-Path -Path $PreferredBinDir -PathType Container)) {
            throw "指定された Windows SDK ディレクトリが存在しません: $PreferredBinDir"
        }
        $directCandidate = Join-Path $PreferredBinDir $ToolName
        if (Test-Path -Path $directCandidate -PathType Leaf) {
            return (Resolve-Path -Path $directCandidate).Path
        }
        $archCandidate = Join-Path $PreferredBinDir "x64\$ToolName"
        if (Test-Path -Path $archCandidate -PathType Leaf) {
            return (Resolve-Path -Path $archCandidate).Path
        }
        throw "指定された Windows SDK ディレクトリ内に $ToolName が見つかりません: $PreferredBinDir"
    }

    # 2. PATH 上
    $inPath = Get-Command $ToolName -ErrorAction SilentlyContinue
    if ($inPath) {
        return $inPath.Source
    }

    # 3. Windows Kits 標準配置（バージョン降順で最新の x64 版を選択）
    $kitsRoots = @(
        "C:\Program Files (x86)\Windows Kits\10\bin",
        "C:\Program Files\Windows Kits\10\bin"
    )
    $candidates = New-Object System.Collections.Generic.List[object]
    foreach ($root in $kitsRoots) {
        if (-not (Test-Path -Path $root -PathType Container)) {
            continue
        }
        $versionDirs = Get-ChildItem -Path $root -Directory -ErrorAction SilentlyContinue
        foreach ($dir in $versionDirs) {
            $exePath = Join-Path $dir.FullName "x64\$ToolName"
            if (Test-Path -Path $exePath -PathType Leaf) {
                $parsedVersion = [Version]"0.0.0.0"
                [void][Version]::TryParse($dir.Name, [ref]$parsedVersion)
                $candidates.Add([PSCustomObject]@{
                    Version = $parsedVersion
                    Path    = $exePath
                })
            }
        }
    }

    if ($candidates.Count -gt 0) {
        $best = $candidates | Sort-Object -Property Version, Path -Descending | Select-Object -First 1
        return $best.Path
    }

    throw ("Windows SDK の {0} が見つかりません。Visual Studio Installer または Windows 10/11 SDK を導入するか、-WindowsSdkBinDir（環境変数 WINDOWS_SDK_BIN_DIR）で配置先を指定してください。" -f $ToolName)
}

function ConvertTo-MsixVersion {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RawVersion
    )

    $trimmed = $RawVersion.Trim()
    if ($trimmed -match '^\d+\.\d+\.\d+$') {
        $fourPart = "$trimmed.0"
    } elseif ($trimmed -match '^\d+\.\d+\.\d+\.\d+$') {
        $fourPart = $trimmed
    } else {
        throw "VERSION の形式が不正です: '$RawVersion'（例: 0.1.0 または 0.1.0.0）"
    }

    foreach ($part in $fourPart.Split('.')) {
        $num = [int]$part
        if ($num -lt 0 -or $num -gt 65535) {
            throw "VERSION の各要素は 0〜65535 の範囲である必要があります: '$fourPart'"
        }
    }
    return $fourPart
}

# パス・ディレクトリの解決
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$NativeQtDir = (Resolve-Path -Path (Join-Path $ScriptDir "..\..")).Path
$CMakeListsPath = Join-Path $NativeQtDir "CMakeLists.txt"
$LicenseQtPath = Join-Path $NativeQtDir "packaging\LICENSE.Qt.txt"
$ManifestTemplatePath = Join-Path $NativeQtDir "packaging\windows\msix\AppxManifest.xml.in"
$AssetsDir = Join-Path $NativeQtDir "packaging\windows\msix\Assets"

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
if (-not (Get-Command "cmake" -ErrorAction SilentlyContinue)) {
    throw "cmake が PATH に見つかりません。インストールと PATH 設定を確認してください。"
}
$MakeAppx = Find-WindowsSdkTool -ToolName "makeappx.exe" -PreferredBinDir $WindowsSdkBinDir
$SignTool = Find-WindowsSdkTool -ToolName "signtool.exe" -PreferredBinDir $WindowsSdkBinDir
Write-Host "Windows SDK ツールを検出しました:" -ForegroundColor DarkGray
Write-Host "  makeappx: $MakeAppx" -ForegroundColor DarkGray
Write-Host "  signtool: $SignTool" -ForegroundColor DarkGray

# 同梱物・テンプレートの確認
if (-not (Test-Path -Path $CMakeListsPath -PathType Leaf)) {
    throw "CMakeLists.txt が見つかりません: $CMakeListsPath"
}
if (-not (Test-Path -Path $LicenseQtPath -PathType Leaf)) {
    throw "Qt ライセンス案内ファイルが見つかりません: $LicenseQtPath"
}
if (-not (Test-Path -Path $ManifestTemplatePath -PathType Leaf)) {
    throw "MSIX マニフェスト雛形が見つかりません: $ManifestTemplatePath"
}

# 必須アイコンアセットの確認（配置済み: ルートおよび 4 モード別の AppxManifest.xml.in 参照先）
$RequiredAssets = @(
    "StoreLogo.png",
    "Square44x44Logo.png",
    "Square150x150Logo.png",
    "navigator\StoreLogo.png",
    "navigator\Square44x44Logo.png",
    "navigator\Square150x150Logo.png",
    "dome\Square44x44Logo.png",
    "dome\Square150x150Logo.png",
    "gui\Square44x44Logo.png",
    "gui\Square150x150Logo.png",
    "remote\Square44x44Logo.png",
    "remote\Square150x150Logo.png"
)
$MissingAssets = @()
foreach ($asset in $RequiredAssets) {
    $assetPath = Join-Path $AssetsDir $asset
    if (-not (Test-Path -Path $assetPath -PathType Leaf)) {
        $MissingAssets += $asset
    }
}
if ($MissingAssets.Count -gt 0) {
    $missingList = $MissingAssets -join ", "
    throw "MSIX 用アイコン画像が不足しています（配置先: $AssetsDir / 不足: $missingList）。構成一覧と差し替え時の生成手順例は native-qt\README.md の「MSIX 配布」節を参照してください。"
}

# バージョン決定（未指定時は CMakeLists.txt から取得）
if ([string]::IsNullOrWhiteSpace($Version)) {
    $cmakeContent = Get-Content -Path $CMakeListsPath -Raw -Encoding UTF8
    if ($cmakeContent -match 'project\s*\(\s*InterstellarConsoleQt\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)') {
        $Version = $Matches[1]
    } else {
        throw "CMakeLists.txt からバージョンを取得できませんでした。-Version または環境変数 VERSION を指定してください。"
    }
}
$PackageVersion = $Version.Trim()
$MsixVersion = ConvertTo-MsixVersion -RawVersion $PackageVersion

# Publisher / IdentityName の既定値
if ([string]::IsNullOrWhiteSpace($Publisher)) {
    $Publisher = "CN=Misato Observatory"
}
if ([string]::IsNullOrWhiteSpace($IdentityName)) {
    $IdentityName = "MisatoObservatory.InterstellarConsoleQt"
}

# 証明書パスの検証（指定がある場合のみ）
$CertPathResolved = $null
if (-not [string]::IsNullOrWhiteSpace($CertPath)) {
    if (-not (Test-Path -Path $CertPath -PathType Leaf)) {
        throw "指定された証明書ファイル（.pfx）が存在しません: $CertPath"
    }
    $CertPathResolved = (Resolve-Path -Path $CertPath).Path
}

$BuildDir = Join-Path $NativeQtDir "build\$Preset"
$StagingDir = Join-Path $BuildDir "msix-staging"
$StagingBinDir = Join-Path $StagingDir "bin"
$StagingAssetsDir = Join-Path $StagingDir "Assets"
$MsixPath = Join-Path $BuildDir ("InterstellarConsole-{0}-windows-x64.msix" -f $PackageVersion)
$QtDirCMake = $QtDirResolved -replace "\\", "/"

if ($Preset -eq "windows-msvc") {
    $ExePath = Join-Path $BuildDir "Release\interstellar-console-qt.exe"
} else {
    $ExePath = Join-Path $BuildDir "interstellar-console-qt.exe"
}

Push-Location $NativeQtDir
$originalPath = $env:PATH
try {
    Write-Host "[1/6] CMake configure（プリセット: $Preset / バージョン: $MsixVersion）..." -ForegroundColor Cyan
    Invoke-ExternalCommand -FilePath "cmake" -Arguments @(
        "--preset", $Preset,
        "-DCMAKE_PREFIX_PATH=$QtDirCMake",
        "-DISC_MSIX_IDENTITY_NAME=$IdentityName",
        "-DISC_MSIX_PUBLISHER=$Publisher",
        "-DISC_MSIX_VERSION=$MsixVersion",
        "-DISC_MSIX_PROCESSOR_ARCHITECTURE=x64"
    )

    Write-Host "[2/6] CMake build（プリセット: $Preset）..." -ForegroundColor Cyan
    Invoke-ExternalCommand -FilePath "cmake" -Arguments @(
        "--build", "--preset", $Preset
    )

    if (-not (Test-Path -Path $ExePath -PathType Leaf)) {
        throw "実行ファイルが生成されませんでした: $ExePath"
    }

    Write-Host "[3/6] ステージングフォルダへ実行ファイルと同梱物を配置（$StagingDir）..." -ForegroundColor Cyan
    if (Test-Path -Path $StagingDir) {
        Remove-Item -Path $StagingDir -Recurse -Force
    }
    New-Item -Path $StagingBinDir -ItemType Directory -Force | Out-Null
    New-Item -Path $StagingAssetsDir -ItemType Directory -Force | Out-Null

    Copy-Item -Path $ExePath -Destination (Join-Path $StagingBinDir "interstellar-console-qt.exe") -Force
    Copy-Item -Path (Join-Path $NativeQtDir "README.md") -Destination (Join-Path $StagingDir "README.md") -Force
    Copy-Item -Path $LicenseQtPath -Destination (Join-Path $StagingDir "LICENSE.Qt.txt") -Force
    Copy-Item -Path (Join-Path $AssetsDir "*") -Destination $StagingAssetsDir -Recurse -Force

    Write-Host "[4/6] windeployqt で Qt DLL・プラグインを同梱..." -ForegroundColor Cyan
    # windeployqt が Qt の DLL 群を確実に解決できるよう一時的に PATH 先頭へ追加
    $QtBinDir = Join-Path $QtDirResolved "bin"
    $env:PATH = "$QtBinDir;$originalPath"
    # MSIX 内で実行できない vc_redist インストーラを混ぜないため --no-compiler-runtime を指定
    Invoke-ExternalCommand -FilePath $WindeployQt -Arguments @(
        "--release",
        "--no-compiler-runtime",
        "--dir", $StagingBinDir,
        (Join-Path $StagingBinDir "interstellar-console-qt.exe")
    )
    $env:PATH = $originalPath

    Write-Host "[5/6] AppxManifest.xml を雛形から生成..." -ForegroundColor Cyan
    $manifestText = Get-Content -Path $ManifestTemplatePath -Raw -Encoding UTF8
    $manifestText = $manifestText.Replace("@ISC_MSIX_IDENTITY_NAME@", [System.Security.SecurityElement]::Escape($IdentityName))
    $manifestText = $manifestText.Replace("@ISC_MSIX_PUBLISHER@", [System.Security.SecurityElement]::Escape($Publisher))
    $manifestText = $manifestText.Replace("@ISC_MSIX_VERSION@", [System.Security.SecurityElement]::Escape($MsixVersion))
    $manifestText = $manifestText.Replace("@ISC_MSIX_PROCESSOR_ARCHITECTURE@", "x64")

    if ($manifestText -match '@ISC_MSIX_[A-Z0-9_]+@') {
        throw "AppxManifest.xml に未置換のプレースホルダが残っています: $($Matches[0])"
    }

    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText((Join-Path $StagingDir "AppxManifest.xml"), $manifestText, $utf8NoBom)

    Write-Host "[6/6] makeappx pack で MSIX を生成..." -ForegroundColor Cyan
    if (Test-Path -Path $MsixPath) {
        Remove-Item -Path $MsixPath -Force
    }
    Invoke-ExternalCommand -FilePath $MakeAppx -Arguments @(
        "pack",
        "/d", $StagingDir,
        "/p", $MsixPath,
        "/o"
    )

    if (-not (Test-Path -Path $MsixPath -PathType Leaf)) {
        throw "MSIX パッケージが生成されませんでした: $MsixPath"
    }

    $signStatus = "未署名"
    if ($null -ne $CertPathResolved) {
        Write-Host "signtool で MSIX に署名します..." -ForegroundColor Cyan
        $signArgs = @("sign", "/fd", "SHA256", "/f", $CertPathResolved)

        $certPassword = $env:MSIX_CERT_PASSWORD
        if (-not [string]::IsNullOrEmpty($certPassword)) {
            $signArgs += @("/p", $certPassword)
        } else {
            Write-Warning "環境変数 MSIX_CERT_PASSWORD が未設定です。パスワードなしの証明書として署名を試みます。"
        }

        if (-not [string]::IsNullOrWhiteSpace($TimestampUrl)) {
            $signArgs += @("/tr", $TimestampUrl, "/td", "SHA256")
        }

        $signArgs += $MsixPath
        Invoke-ExternalCommand -FilePath $SignTool -Arguments $signArgs
        $signStatus = "署名済み（$CertPathResolved）"
    } else {
        Write-Warning "証明書（-CertPath または環境変数 MSIX_CERT_PATH）が未指定のため、未署名の MSIX を生成しました。MSIX は署名が必須のため、このままでは Windows にインストールできません。"
    }

    $msixItem = Get-Item -Path $MsixPath
    $sizeMB = [Math]::Round($msixItem.Length / 1MB, 2)

    Write-Host ""
    Write-Host "MSIX パッケージの生成が完了しました:" -ForegroundColor Green
    Write-Host ("  パス    : {0}" -f $msixItem.FullName)
    Write-Host ("  サイズ  : {0:N2} MB ({1:N0} bytes)" -f $sizeMB, $msixItem.Length)
    Write-Host ("  署名状態: {0}" -f $signStatus)
    Write-Host ("  Identity: {0} / {1} / {2}" -f $IdentityName, $Publisher, $MsixVersion)
    Write-Host "  同梱物  : bin\interstellar-console-qt.exe, Qt ランタイム(windeployqt), Assets\, AppxManifest.xml, README.md, LICENSE.Qt.txt"
} finally {
    $env:PATH = $originalPath
    Pop-Location
}
