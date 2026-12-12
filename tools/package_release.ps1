param(
    [string]$QtRoot = 'H:\qt\6.11.0\mingw_64',
    [string]$MinGWBin = 'H:\qt\Tools\mingw1310_64\bin'
)

$ErrorActionPreference = 'Stop'
$projectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$releaseRoot = Join-Path $projectRoot 'dist'
$packageRoot = [IO.Path]::GetFullPath((Join-Path $releaseRoot '题库训练器'))
$archivePath = Join-Path $releaseRoot '题库训练器-绿色版.zip'
$buildRoot = Join-Path $projectRoot 'build\release'
$previousPath = $env:PATH

try {
    $env:PATH = "$MinGWBin;$QtRoot\bin;$previousPath"
    & cmake -S $projectRoot -B $buildRoot "-DCMAKE_PREFIX_PATH=$QtRoot" '-DCMAKE_BUILD_TYPE=Release'
    if ($LASTEXITCODE -ne 0) { throw 'Release 配置失败。' }
    & cmake --build $buildRoot --target train_for_test --parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'Release 编译失败。' }

    # 重建固定的发布目录，防止上次发布遗留题库或过期 DLL。
    if ($packageRoot -ne (Join-Path $projectRoot 'dist\题库训练器')) {
        throw '发布目录必须位于项目的 dist\题库训练器。'
    }
    if (Test-Path -LiteralPath $packageRoot) {
        Remove-Item -LiteralPath $packageRoot -Recurse -Force
    }
    New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $buildRoot 'train_for_test.exe') -Destination $packageRoot
    & (Join-Path $QtRoot 'bin\windeployqt.exe') --release --compiler-runtime --no-translations (Join-Path $packageRoot 'train_for_test.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Qt 运行依赖部署失败。' }
    foreach ($runtime in @('libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll')) {
        Copy-Item -LiteralPath (Join-Path $MinGWBin $runtime) -Destination $packageRoot -Force
    }

    # 只打包题库文件，不复制用户的个人配置、历史成绩或备份文件。
    $bankSource = Join-Path ([Environment]::GetFolderPath('ApplicationData')) 'train_for_test\题库'
    foreach ($type in @('single', 'multiple', 'judge', 'short_answer')) {
        $sourceFolder = Join-Path $bankSource $type
        if (!(Test-Path -LiteralPath $sourceFolder)) { continue }
        $banks = @(Get-ChildItem -LiteralPath $sourceFolder -Filter '*.xlsx' -File |
            Where-Object { $_.Name -notmatch '嵌入式|STM32|Cortex|ARM|embedded' })
        if ($banks.Count -eq 0) { continue }
        $destination = Join-Path $packageRoot "示例题库\$type"
        New-Item -ItemType Directory -Path $destination -Force | Out-Null
        foreach ($bank in $banks) {
            Copy-Item -LiteralPath $bank.FullName -Destination $destination
        }
    }

    $instructions = @(
        '题库训练器 Windows 64位绿色版',
        '',
        '1. 将压缩包完整解压到可写目录，双击 train_for_test.exe。无需安装 Qt。',
        '2. 在对应题型入口导入 Excel，再选择题库和训练题数。',
        '3. 示例题库目录：single=单选，multiple=多选，judge=判断，short_answer=简答。',
        '4. 填空题可从简答题入口导入，隐藏答案后自行回忆，再显示答案核对。',
        '5. 选择题完成后可用鼠标滚轮、右侧滚动条或键盘浏览错题。',
        '6. 总结显示已选答案、选错项、漏选项、正确选项全文及解析。红色为选错，绿色为正确。',
        '7. 题库导入后保存在当前 Windows 用户的应用数据目录；可在软件中重命名、删除。',
        '',
        '请保留整个文件夹及 DLL、plugins 等运行文件，不要仅复制 exe。'
    )
    Set-Content -LiteralPath (Join-Path $packageRoot '使用说明.txt') -Value $instructions -Encoding utf8
    Compress-Archive -LiteralPath $packageRoot -DestinationPath $archivePath -Force
    Get-Item -LiteralPath $archivePath | Select-Object FullName, Length, LastWriteTime
} finally {
    $env:PATH = $previousPath
}
