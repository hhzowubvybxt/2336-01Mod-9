#!/usr/bin/env bash
# ============================================================
# C++/Qt 代码行统计工具 - 生成 SourceCounter 格式报告
# 
# 用法:
#   chmod +x count_lines.sh
#   ./count_lines.sh
#
# 输出:
#   - 控制台统计报告
#   - docs/code_statistics.csv
#   - docs/code_statistics.md
# ============================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
DIRS=("$SCRIPT_DIR/backend" "$SCRIPT_DIR/frontend-user")

# 颜色定义
CYAN='\033[0;36m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
GRAY='\033[0;90m'
NC='\033[0m'

# 统计变量
total_files=0
total_code=0
total_comment=0
total_blank=0
total_lines=0

# 临时文件存储结果
RESULTS_FILE=$(mktemp)
trap "rm -f $RESULTS_FILE" EXIT

# 统计单个文件
count_file() {
    local file="$1"
    local code=0
    local comment=0
    local blank=0
    local in_block=0

    while IFS= read -r line || [[ -n "$line" ]]; do
        # 去除前后空白
        trimmed="${line#"${line%%[![:space:]]*}"}"
        trimmed="${trimmed%"${trimmed##*[![:space:]]}"}"

        # 空行
        if [[ -z "$trimmed" ]]; then
            ((blank++))
            continue
        fi

        # 多行注释开始 /*
        if [[ "$trimmed" == "/*"* ]]; then
            in_block=1
            ((comment++))
            if [[ "$trimmed" == *"*/" ]]; then
                in_block=0
            fi
            continue
        fi

        # 多行注释中
        if [[ $in_block -eq 1 ]]; then
            ((comment++))
            if [[ "$trimmed" == *"*/" ]]; then
                in_block=0
            fi
            continue
        fi

        # 单行注释 //
        if [[ "$trimmed" == "//"* ]]; then
            ((comment++))
            continue
        fi

        # 代码行
        ((code++))
        # 行内注释也计入注释
        if [[ "$trimmed" == *"//"* ]]; then
            ((comment++))
        fi

    done < "$file"

    local file_total=$((code + comment + blank))
    echo "$file|$code|$comment|$blank|$file_total"
}

# 遍历目录统计
for dir in "${DIRS[@]}"; do
    if [[ ! -d "$dir" ]]; then
        continue
    fi

    for ext in "cpp" "h"; do
        while IFS= read -r -d '' file; do
            # 跳过自动生成文件
            filename=$(basename "$file")
            if [[ "$filename" == moc_* || "$filename" == qrc_* || "$filename" == ui_* ]]; then
                continue
            fi

            result=$(count_file "$file")
            relative_path="${file#$SCRIPT_DIR/}"
            echo "${relative_path}|${result#*|}" >> "$RESULTS_FILE"

            # 解析结果
            IFS='|' read -r _ code comment blank file_total <<< "$result"
            ((total_files++))
            ((total_code += code))
            ((total_comment += comment))
            ((total_blank += blank))
            ((total_lines += file_total))

        done < <(find "$dir" -maxdepth 1 -name "*.$ext" -type f -print0 2>/dev/null)
    done
done

# 计算注释率
if [[ $total_lines -gt 0 ]]; then
    comment_rate=$(awk "BEGIN {printf \"%.2f\", $total_comment / $total_lines * 100}")
else
    comment_rate="0.00"
fi

# 输出报告
echo ""
echo -e "${CYAN}================================================================================${NC}"
echo -e "${CYAN}  SourceCounter 代码行统计报告${NC}"
echo -e "${CYAN}  生成时间: $(date '+%Y-%m-%d %H:%M:%S')${NC}"
echo -e "${CYAN}================================================================================${NC}"
echo ""

# 表头
printf "${YELLOW}%-45s %8s %8s %8s %8s${NC}\n" "文件" "代码行" "注释行" "空行" "总行数"
echo -e "${GRAY}--------------------------------------------------------------------------------${NC}"

# 文件明细
sort "$RESULTS_FILE" | while IFS='|' read -r file code comment blank file_total; do
    printf "%-45s %8s %8s %8s %8s\n" "$file" "$code" "$comment" "$blank" "$file_total"
done

echo -e "${GRAY}--------------------------------------------------------------------------------${NC}"

# 汇总
printf "${GREEN}%-45s %8s %8s %8s %8s${NC}\n" "【合计】" "$total_code" "$total_comment" "$total_blank" "$total_lines"

echo ""
echo -e "${CYAN}================================================================================${NC}"
echo -e "${CYAN}  统计汇总${NC}"
echo -e "${CYAN}================================================================================${NC}"
echo ""
echo "  文件总数:     $total_files"
echo "  代码行数:     $total_code"
echo "  注释行数:     $total_comment"
echo "  空行数:       $total_blank"
echo "  总行数:       $total_lines"
echo ""

# 判断是否达标
if (( $(echo "$comment_rate >= 20" | bc -l) )); then
    echo -e "  注释率:       ${GREEN}${comment_rate}% (>= 20% 符合规范)${NC}"
else
    echo -e "  注释率:       ${RED}${comment_rate}% (< 20% 不符合规范)${NC}"
fi
echo ""

# 确保 docs 目录存在
mkdir -p "$SCRIPT_DIR/docs"

# 生成 CSV 报告
CSV_PATH="$SCRIPT_DIR/docs/code_statistics.csv"
{
    echo '"File","Code","Comment","Blank","Total"'
    sort "$RESULTS_FILE" | while IFS='|' read -r file code comment blank file_total; do
        echo "\"$file\",\"$code\",\"$comment\",\"$blank\",\"$file_total\""
    done
} > "$CSV_PATH"

# 生成 Markdown 报告
MD_PATH="$SCRIPT_DIR/docs/code_statistics.md"
{
    echo "# 代码行统计报告"
    echo ""
    echo "**生成工具**: SourceCounter 格式统计脚本"
    echo "**生成时间**: $(date '+%Y-%m-%d %H:%M:%S')"
    echo ""
    echo "## 统计汇总"
    echo ""
    echo "| 指标 | 数值 |"
    echo "|------|------|"
    echo "| 文件总数 | $total_files |"
    echo "| 代码行数 | $total_code |"
    echo "| 注释行数 | $total_comment |"
    echo "| 空行数 | $total_blank |"
    echo "| 总行数 | $total_lines |"
    echo "| **注释率** | **${comment_rate}%** |"
    echo ""
    echo "## 文件明细"
    echo ""
    echo "| 文件 | 代码行 | 注释行 | 空行 | 总行数 |"
    echo "|------|--------|--------|------|--------|"
    sort "$RESULTS_FILE" | while IFS='|' read -r file code comment blank file_total; do
        echo "| $file | $code | $comment | $blank | $file_total |"
    done
    echo "| **合计** | **$total_code** | **$total_comment** | **$total_blank** | **$total_lines** |"
    echo ""
    echo "---"
    echo ""
    echo "> 注释率计算公式: 注释行数 / 总行数 × 100%"
    echo ">"
    echo "> 规范要求: 注释率 >= 20%"
} > "$MD_PATH"

echo -e "${YELLOW}  报告已生成:${NC}"
echo -e "${GRAY}    - CSV: $CSV_PATH${NC}"
echo -e "${GRAY}    - Markdown: $MD_PATH${NC}"
echo ""
