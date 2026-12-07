#!/usr/bin/env bash
# [UserPromptSubmit] あなたがメッセージを送るたびに呼ばれる。
#  - 設計ハブの「Claude に渡す」で写した設計が貼られていたら、AI が中身を確かめ、
#    合格なら登録する(登録した設計があるときだけ、Claude はコードを書ける)。
#  - それ以外のメッセージには、今の設計の状態を Claude への補足として添える。
. "$(dirname "$0")/common.sh"
INPUT=$(cat)

message=$(json_field prompt)

block() {
  {
    echo "🔒 設計の関門: $1"
    echo ""
    echo "設計ハブの付箋「設計」で直してから、もう一度「Claude に渡す」で写して貼ってください。"
    echo "書き方が分からなければ、Claude に「〇〇を作りたい。設計の書き方を教えて」と聞けます。"
    echo "設計ハブ: $HUB_URL#design"
  } >&2
  exit 2
}

if printf '%s' "$message" | grep -q '<!-- kujata-design:'; then
  design=$(printf '%s\n' "$message" | sed -n '/<!-- kujata-design:/,$p')

  grader_prompt="あなたは、プログラミングを学んでいる人の設計を確かめる係です。
この人は UML が初めてです。これから作る物の設計を、Mermaid の図とメモで書きました。
この設計で、作る物の形が決まっているかを判定してください。

合格の条件(すべて満たすこと):
1. クラス図に、作るクラスが具体的な名前で書かれている。
   ひな形のまま(「作るクラス」「使うクラス」「呼ぶ関数」「IExample」など)や、空のものは FAIL。
2. それぞれのクラスが何を受け持つか(何をするか)が、クラス図の関数かメモのどちらかから読み取れる。
3. 目的(何ができるようになるか)がメモに書かれている。

問わないこと: シーケンス図と状態図の有無、UML の書き方の正しさ、関数や変数を全部書いているか、文の上手さ。
メモの見出しが空のままでも、上の3つを満たしていれば合格にする。

出力形式:
1 行目は PASS か FAIL の 1 語だけ。
2 行目以降に、日本語で 4 行以内の講評。
FAIL のときは、UML が初めての人に向けて、どの図やメモのどこに何を書き足せばよいかを具体的に伝える。
Mermaid の書き方の例を 1〜2 行添えてよい。ただし、どんなクラスにするか、という設計の中身はあなたが決めない。

<design>
$design
</design>"

  result=$(cd "${TMPDIR:-/tmp}" && printf '%s' "$grader_prompt" \
    | DESIGN_GATE_GRADING=1 timeout "$GRADER_TIMEOUT" claude -p --model "$GRADER_MODEL" 2>&1)
  verdict=$(printf '%s\n' "$result" | head -n 3 | grep -m1 -oE 'PASS|FAIL')
  feedback=$(printf '%s\n' "$result" | grep -vE '^[[:space:]]*(PASS|FAIL)[[:space:]]*$' | sed '/^[[:space:]]*$/d' | head -n 6)

  case "$verdict" in
    PASS)
      mkdir -p "$STATE"
      printf '%s\n' "$design" > "$DESIGN"
      title=$(design_title)
      echo "(設計「$title」が関門に合格し、登録されました。講評: $feedback
返答の最初に講評を一言で伝えてください。これからのコードはこの設計どおりに作ります。設計の全文はこのメッセージにあり、.claude/design-gate/design.md にも保存されています。設計にないクラスや公開関数、設計と違う作りが要るときは、書く前にユーザーに伝え、設計ハブで直して渡し直してもらってください。作り終えたら、設計のどこをどう作ったかを照らして報告してください。メッセージに作る依頼が書かれていなければ、何から作るかを尋ねてください。)"
      exit 0 ;;
    FAIL)
      block "設計が足りません。
$feedback" ;;
    *)
      block "設計を確かめられませんでした(claude -p の結果: $(printf '%s' "$result" | head -c 300))
少し待ってから、もう一度貼ってください。" ;;
  esac
fi

if [ -f "$DESIGN" ]; then
  echo "(登録中の設計:「$(design_title)」。全文は .claude/design-gate/design.md にあり、Read で読めます。コードはこの設計どおりに作ります。設計にないクラスや公開関数、設計と違う作りが要るときは、書く前にユーザーに伝え、設計ハブ($HUB_URL)の付箋「設計」で直して渡し直してもらってください。)"
else
  echo "(まだ設計が登録されていないので、Claude はコードを書けません(フックが止めます)。実装を頼まれたら、設計ハブ($HUB_URL)の付箋「設計」で設計を書き、「Claude に渡す」で写してこの会話に貼るよう案内してください。ユーザーは UML が初めてなので、書き方に迷っていたら、どの図に何を書くかを、Mermaid の短い例で助言してください。どんなクラスにするかはユーザーが決めます。)"
fi
exit 0
