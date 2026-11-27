# 一键构建：自动定位 Visual Studio，编译 Windows 主程序（可选构建渲染测试工具）
# 用法：
#   powershell -ExecutionPolicy Bypass -File .\build.ps1
#   powershell -ExecutionPolicy Bypass -File .\build.ps1 -WithRenderTest
param(
    [switch]$WithRenderTest
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$winDir = Join-Path $root 'windows'

function Find-VcVars64 {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $install = & $vswhere -latest -products * `
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
            -property installationPath
        if ($install) {
            $candidate = Join-Path $install 'VC\Auxiliary\Build\vcvars64.bat'
            if (Test-Path $candidate) { return $candidate }
        }
    }
    # 兜底：扫描常见安装目录
    foreach ($base in @("$env:ProgramFiles\Microsoft Visual Studio", "${env:ProgramFiles(x86)}\Microsoft Visual Studio")) {
        if (-not (Test-Path $base)) { continue }
        $found = Get-ChildItem $base -Recurse -Filter vcvars64.bat -ErrorAction SilentlyContinue |
                 Select-Object -First 1
        if ($found) { return $found.FullName }
    }
    return $null
}

$vcvars = Find-VcVars64
if (-not $vcvars) {
    throw '未找到 vcvars64.bat，请安装 Visual Studio 或 Build Tools（含“使用 C++ 的桌面开发”）。'
}
Write-Host "==> 使用 MSVC 环境: $vcvars"

# 在 vcvars64 环境里依次执行编译；编译命令全部落在 windows/ 目录
$script = "`"$vcvars`" >nul && cd /d `"$winDir`" && build.bat"
if ($WithRenderTest) {
    $script += " && cd /d `"$winDir\..\tests\tree-render`" && cl /nologo /std:c++17 /O2 /MT /EHsc /utf-8 /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /W3 render_tree.cpp /Fe:render_tree.exe /link user32.lib gdi32.lib gdiplus.lib shell32.lib advapi32.lib winhttp.lib wtsapi32.lib ole32.lib"
}

cmd.exe /d /s /c $script
if ($LASTEXITCODE -ne 0) { throw "构建失败，退出码 $LASTEXITCODE" }

$exe = Join-Path $winDir 'KuroCat-Tree.exe'
Write-Host "==> 构建完成: $exe"
if ($WithRenderTest) {
    Write-Host "==> 渲染测试工具: $(Join-Path $root 'tests\tree-render\render_tree.exe')"
}
