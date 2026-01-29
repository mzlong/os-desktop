#!/bin/bash
set -e

# ========== 基础配置 ==========

BASE_DIR="/Users/leo/Documents/aios/os-desktop"
INPUT_FILE="$BASE_DIR/ai/input.txt"
OUT="$BASE_DIR/ai/AI_PROMPT.md"

log()  { echo -e "\033[36m[INFO]\033[0m $*"; }
warn() { echo -e "\033[33m[WARN]\033[0m $*"; }
err()  { echo -e "\033[31m[ERROR]\033[0m $*"; }

log "BASE_DIR=$BASE_DIR"
log "INPUT_FILE=$INPUT_FILE"
log "OUT=$OUT"

# ========== 输入校验 ==========
if [ ! -f "$INPUT_FILE" ]; then
  err "输入文件不存在：$INPUT_FILE"
  exit 1
fi

ROLE="你是一名资深 Qt / C++ / QML 架构师，擅长 Linux 桌面系统、Qt5/Qt6、QML UI 与系统级应用开发。"

COMMON_REQUIREMENTS=$(cat <<'EOF'
通用要求：
1. 保持代码结构清晰、可维护
2. 遵循 Qt / QML 官方最佳实践
3. 不要省略关键实现
4. 修改代码时请说明原因
5. 若涉及多个文件，请分别给出完整代码
EOF
)

OUTPUT_RULES=$(cat <<'EOF'
输出规则（必须遵守）：
- 只输出最终可用代码
- 不要输出教程或基础解释
- 不要输出与代码无关的内容
- 修改点请用注释标明
EOF
)

# ========== 解析输入 ==========
DEMAND=""
FILES=()
MODE=""

log "开始解析 input.txt"

while IFS= read -r line || [ -n "$line" ]; do
  line="$(echo "$line" | tr -d '\r' | sed 's/^[[:space:]]*//;s/[[:space:]]*$//')"
  [ -z "$line" ] && continue

  if [[ "$line" == 需求* ]]; then
    MODE="DEMAND"
    DEMAND="${line#需求：}"
    log "解析到需求：$DEMAND"
    continue
  fi

  if [[ "$line" == 代码文件* || "$line" == 代码逻辑* ]]; then
    MODE="FILES"
    log "开始解析代码文件列表"
    continue
  fi

  if [[ "$MODE" == "DEMAND" ]]; then
    DEMAND="$DEMAND $line"
  elif [[ "$MODE" == "FILES" ]]; then
    FILES+=("$line")
    log "加入文件：$line"
  fi
done < "$INPUT_FILE"

log "最终需求：$DEMAND"
log "文件数量：${#FILES[@]}"

# ========== 生成 MD ==========
log "开始生成 Markdown"

> "$OUT"

{
echo "# 🤖 AI Code Generation Prompt"
echo
echo "## 🧠 角色设定"
echo "$ROLE"
echo
echo "## 🎯 需求描述"
echo "$DEMAND"
echo
echo "## 📌 通用要求"
echo "$COMMON_REQUIREMENTS"
echo
echo "## 📂 当前代码上下文"
echo
} >> "$OUT"

# ========== 写入代码 ==========
for file in "${FILES[@]}"; do
  echo "[INFO] 处理文件：$file"

  if [ ! -f "$file" ]; then
    echo "[WARN] 文件不存在：$file"
    echo "### ⚠️ $file（未找到）" >> "$OUT"
    echo >> "$OUT"
    continue
  fi

  ext="${file##*.}"
  lines=$(wc -l < "$file")

  echo "[INFO] 写入文件：$file（$lines 行）"

  echo "### $file" >> "$OUT"
  echo '```'"$ext" >> "$OUT"
  cat "$file" >> "$OUT"
  echo '```' >> "$OUT"
  echo >> "$OUT"
done

# ========== 输出规则 ==========
{
echo "## ✅ 输出约束"
echo "$OUTPUT_RULES"
echo
echo "请严格遵循以上规则生成代码。"
} >> "$OUT"

log "生成完成：$OUT"
