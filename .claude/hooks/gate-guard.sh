#!/usr/bin/env bash
# [PreToolUse] Claude がファイル編集やコマンドを実行する直前に呼ばれる。
#  1. 関門の状態ファイルは、Claude には触らせない。
#  2. 設計が登録されていなければ、Claude にコードを書かせない。
. "$(dirname "$0")/common.sh"
INPUT=$(cat)

NO_DESIGN="設計がまだ登録されていないので、コードは書けません。コードを書かずに、ユーザーに設計ハブ($HUB_URL)の付箋「設計」で設計を書き、「Claude に渡す」で写してこの会話に貼るよう案内してください。ユーザーは UML が初めてなので、書き方に迷っていれば、どの図に何を書くかを例で助言してください。"

tool=$(json_field tool_name)

case "$tool" in
  Bash|PowerShell)
    cmd=$(json_field command)
    if printf '%s' "$cmd" | grep -q 'design-gate'; then
      echo "関門の状態ファイル(.claude/design-gate)には触れないでください。" >&2
      exit 2
    fi
    # コマンドでコードのファイルを書く抜け道も、設計がなければ止める
    if [ ! -f "$DESIGN" ] \
       && printf '%s' "$cmd" | grep -Eqi "(>|tee |sed -i|cp |mv |Set-Content|Add-Content|Out-File|New-Item|Copy-Item|Move-Item|WriteAllText).*\.($CODE_EXT)([^A-Za-z]|$)"; then
      echo "$NO_DESIGN" >&2
      exit 2
    fi
    exit 0
    ;;
esac

file=$(json_field file_path)
[ -z "$file" ] && file=$(json_field notebook_path)

case "$file" in
  *design-gate*)
    echo "関門の状態ファイル(.claude/design-gate)には触れないでください。" >&2
    exit 2
    ;;
esac

if is_code_file "$file" && [ ! -f "$DESIGN" ]; then
  echo "$NO_DESIGN" >&2
  exit 2
fi
exit 0
