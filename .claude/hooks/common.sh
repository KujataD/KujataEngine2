#!/usr/bin/env bash
# 設計の関門: フックで共通に使う設定と関数

# 採点のために裏で起動した Claude の中では、関門を働かせない
[ -n "$DESIGN_GATE_GRADING" ] && exit 0

ROOT="${CLAUDE_PROJECT_DIR:-.}"
STATE="$ROOT/.claude/design-gate"   # 関門の状態(PC ごと。git には入れない)
DESIGN="$STATE/design.md"           # 合格して登録された設計
HUB_URL="https://claude.ai/artifact/EKgKdFMU1GFC47sGeWQti8"
GRADER_MODEL="haiku"                # 設計を確かめるモデル
GRADER_TIMEOUT=100                  # 確かめるのを待つ秒数

# フックに渡される JSON から、文字列の項目を 1 つ取り出す(jq なしで動かすため簡易版)
# 改行(\n)や " などのエスケープも元に戻す
json_field() {
  printf '%s' "$INPUT" | tr -d '\r\n' \
    | grep -oE "\"$1\"[[:space:]]*:[[:space:]]*\"(\\\\.|[^\"\\\\])*\"" \
    | head -n1 \
    | sed -E 's/^[^:]*:[[:space:]]*"//; s/"$//' \
    | sed -E 's/\\\\/\x01/g; s/\\n/\n/g; s/\\t/\t/g; s/\\r//g; s/\\"/"/g; s/\\\//\//g; s/\x01/\\/g'
}

# 設計が要るファイル(ソース、シェーダー、プロジェクトの設定)かどうか
CODE_EXT='cpp|c|cc|cxx|h|hpp|hxx|inl|ixx|hlsl|hlsli|fx|cs|vcxproj|filters|props'
is_code_file() {
  case "$1" in
    *\\.claude\\*|*/.claude/*|.claude/*|.claude\\*) return 1 ;;
  esac
  printf '%s' "$1" | grep -Eqi "\.($CODE_EXT)$"
}

# 登録中の設計の名前
design_title() {
  sed -n 's/^<!-- kujata-design: \(.*\) -->.*/\1/p' "$DESIGN" 2>/dev/null | head -n1
}
