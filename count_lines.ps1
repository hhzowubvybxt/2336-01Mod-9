<#
.SYNOPSIS
    C++/Qt 代码行统计工具 - 生成 SourceCounter 格式报告
.DESCRIPTION
    统计 .cpp/.h 源文件的代码行数、注释行数、空行数，
    计算注释率，输出类似 SourceCounter 的统计报告。
.EXAMPLE
    .\count_lines.ps1
#>

[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = [System.Text.Encoding]::UTF8

$ScriptDir = $PSScriptRoot
$Dirs = @("$ScriptDir\backend", "$ScriptDir\frontend-user")
$Extensions = @("*.cpp", "*.h")

# 统计结果
$totalFiles = 0
$totalCode = 0
$totalComment = 0
$totalBlank = 0
$totalLines = 0

$results = @()

foreach ($dir in $Dirs) {
    if (-not (Test-Path $dir)) { continue }

    foreach ($ext in $Extensions) {
        $files = Get-ChildItem -Path $dir -Filter $ext -File -ErrorAction SilentlyContinue |
                 Where-Object { $_.Name -notmatch '^moc_|^qrc_|^ui_' }

        foreach ($file in $files) {
            $content = Get-Content -Path $file.FullName -Encoding UTF8 -ErrorAction SilentlyContinue
            if (-not $content) { continue }

            $codeLines = 0
            $commentLines = 0
            $blankLines = 0
            $inBlockComment = $false

            foreach ($line in $content) {
                $trimmed = $line.Trim()

                # 空行
                if ([string]::IsNullOrWhiteSpace($trimmed)) {
                    $blankLines++
                    continue
                }

                # 多行注释开始
                if ($trimmed -match '^/\*') {
                    $inBlockComment = $true
                    $commentLines++
                    if ($trimmed -match '\*/') {
                        $inBlockComment = $false
                    }
                    continue
                }

                # 多行注释中
                if ($inBlockComment) {
                    $commentLines++
                    if ($trimmed -match '\*/') {
                        $inBlockComment = $false
                    }
                    continue
                }

                # 单行注释
                if ($trimmed -match '^//') {
                    $commentLines++
                    continue
                }

                # 代码行（可能包含行内注释）
                $codeLines++
                if ($trimmed -match '//') {
                    $commentLines++
                }
            }

            $fileTotal = $codeLines + $commentLines + $blankLines
            $relativePath = $file.FullName.Replace($ScriptDir, "").TrimStart("\")

            $results += [PSCustomObject]@{
                File = $relativePath
                Code = $codeLines
                Comment = $commentLines
                Blank = $blankLines
                Total = $fileTotal
            }

            $totalFiles++
            $totalCode += $codeLines
            $totalComment += $commentLines
            $totalBlank += $blankLines
            $totalLines += $fileTotal
        }
    }
}

# 计算注释率
$commentRate = if ($totalLines -gt 0) { [math]::Round($totalComment / $totalLines * 100, 2) } else { 0 }

# 输出报告
Write-Host ""
Write-Host "=" * 80 -ForegroundColor Cyan
Write-Host "  SourceCounter 代码行统计报告" -ForegroundColor Cyan
Write-Host "  生成时间: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')" -ForegroundColor Cyan
Write-Host "=" * 80 -ForegroundColor Cyan
Write-Host ""

# 表头
$header = "{0,-45} {1,8} {2,8} {3,8} {4,8}" -f "文件", "代码行", "注释行", "空行", "总行数"
Write-Host $header -ForegroundColor Yellow
Write-Host ("-" * 80) -ForegroundColor Gray

# 文件明细
foreach ($r in $results | Sort-Object File) {
    $row = "{0,-45} {1,8} {2,8} {3,8} {4,8}" -f $r.File, $r.Code, $r.Comment, $r.Blank, $r.Total
    Write-Host $row
}

Write-Host ("-" * 80) -ForegroundColor Gray

# 汇总
$summary = "{0,-45} {1,8} {2,8} {3,8} {4,8}" -f "【合计】", $totalCode, $totalComment, $totalBlank, $totalLines
Write-Host $summary -ForegroundColor Green

Write-Host ""
Write-Host "=" * 80 -ForegroundColor Cyan
Write-Host "  统计汇总" -ForegroundColor Cyan
Write-Host "=" * 80 -ForegroundColor Cyan
Write-Host ""
Write-Host "  文件总数:     $totalFiles" -ForegroundColor White
Write-Host "  代码行数:     $totalCode" -ForegroundColor White
Write-Host "  注释行数:     $totalComment" -ForegroundColor White
Write-Host "  空行数:       $totalBlank" -ForegroundColor White
Write-Host "  总行数:       $totalLines" -ForegroundColor White
Write-Host ""
if ($commentRate -ge 20) {
    Write-Host "  注释率:       $commentRate% (>= 20% 符合规范)" -ForegroundColor Green
} else {
    Write-Host "  注释率:       $commentRate% (< 20% 不符合规范)" -ForegroundColor Red
}
Write-Host ""

# 生成 CSV 报告
$csvPath = "$ScriptDir\docs\code_statistics.csv"
$mdPath = "$ScriptDir\docs\code_statistics.md"

# 确保 docs 目录存在
if (-not (Test-Path "$ScriptDir\docs")) {
    New-Item -ItemType Directory -Path "$ScriptDir\docs" | Out-Null
}

# CSV 输出
$results | Export-Csv -Path $csvPath -NoTypeInformation -Encoding UTF8

# Markdown 报告
$mdContent = @"
# 代码行统计报告

**生成工具**: SourceCounter 格式统计脚本
**生成时间**: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')

## 统计汇总

| 指标 | 数值 |
|------|------|
| 文件总数 | $totalFiles |
| 代码行数 | $totalCode |
| 注释行数 | $totalComment |
| 空行数 | $totalBlank |
| 总行数 | $totalLines |
| **注释率** | **$commentRate%** |

## 文件明细

| 文件 | 代码行 | 注释行 | 空行 | 总行数 |
|------|--------|--------|------|--------|
"@

foreach ($r in $results | Sort-Object File) {
    $mdContent += "`n| $($r.File) | $($r.Code) | $($r.Comment) | $($r.Blank) | $($r.Total) |"
}

$mdContent += @"

| **合计** | **$totalCode** | **$totalComment** | **$totalBlank** | **$totalLines** |

---

> 注释率计算公式: 注释行数 / 总行数 × 100%
>
> 规范要求: 注释率 >= 20%
"@

[System.IO.File]::WriteAllText($mdPath, $mdContent, [System.Text.UTF8Encoding]::new($true))

Write-Host "  报告已生成:" -ForegroundColor Yellow
Write-Host "    - CSV: $csvPath" -ForegroundColor Gray
Write-Host "    - Markdown: $mdPath" -ForegroundColor Gray
Write-Host ""
