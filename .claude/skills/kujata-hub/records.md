# 設計ハブの記録

slug `6be26c45-dcbd-40bc-a83f-22a2abeb26c5`。書き込みは admin 以上。
時刻は ISO（例 `2026-12-07T09:00:00Z`）。`by` は Claude が書いた物は `"Claude"`、ページから書いた物は `"ページ"`。

## コレクション

| 名前 | 付箋 | 中身 | status |
|---|---|---|---|
| `cards` | ボード | Claude の作業記録 | 未着手 / 着手中 / 確認待ち / 完了 |
| `constraints` | AIの制約 | Claude が動いてよい範囲。有効な物はルールより強い | 有効 / 廃止 |
| `rules` | ルール | 作業とコードの決まり | 有効 / 廃止 |
| `knowledge` | ナレッジ | 調べて分かったこと | 要確認 / 有効 / 廃止 |
| `designs` | 設計 | 人が書く設計（title・cls・seq・state・memo、Mermaid） | なし |
| `products` / `specs` | プロダクト | 仕様書の表紙と節（specs は product で表紙に結び付く） | |

## cards

```json
{
  "title": "短い名前",
  "area": "エンジン | ゲーム | AI | その他",
  "status": "着手中",
  "by": "Claude",
  "created": "2026-12-07T09:00:00Z",
  "updated": "2026-12-07T09:00:00Z",
  "body": "【作る物】…\n【決めること】…\n【できたと言える条件】…\n【進捗】\n・2026-12-07 …"
}
```

- id は英小文字とハイフン。領域の頭を付ける（`eng-`・`game-`・`ai-`・`tool-`、続き物は `anim-3-clips` のように番号）。
- 順番があるカードは本文の頭に「X の後。」と書く。
- 進捗を足すときは `db_get` で今の本文と version を読み、`merge` で `body` と `updated` を書く（`ifVersion` を付ける）。

## rules / knowledge

`title`・`area`（knowledge のみ）・`status`・`body`・`by`・`created`・`updated`。
本文は短く、理由を1つ添える。古くなった物は消さず `廃止` にする。

## 設計の関門との約束

ページの「Claude に渡す」で写す文は `<!-- kujata-design: 題 -->` で始まる。
関門 `.claude/hooks/gate-check.sh` はこの印を探すので、ページか関門の片方だけを変えない。

## リファレンスを書き直すとき

1. `read_artifact` で今の HTML を読む（前のセッションの写しを当てにしない）。
2. 小さい直しは `edit_version`、大きい直しは全文を `publish_version`。どちらも `base_version` に今の版を渡す。
3. 「このノート」の `<!-- LOG-APPEND -->` の直下に、日付と何を変えたかを1行足す。
