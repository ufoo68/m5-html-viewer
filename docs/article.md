# M5Stackで軽量HTML Viewerを自作する

M5HtmlViewerは、M5Stackの画面に小さなHTMLサブセットを描画するためのArduinoライブラリです。目的は「ESP32上でブラウザを作る」ことではありません。M5Stackの小さな画面に、ヘルプ、設定説明、状態表示、簡単なドキュメントを扱いやすいテキスト形式で出すことです。

## なぜHTML風にするのか

組み込み画面のUIは、最初は `drawString()` を並べるだけで十分に見えます。ただ、少し情報量が増えると、見出し、本文、箇条書き、強調、リンク風の表現がほしくなります。

HTMLのよいところは、人間が読み書きしやすいことです。

```html
<h1>Wi-Fi Setup</h1>
<p>Connect to the access point and open the setup page.</p>
<ul>
  <li><b>SSID</b> is shown on the screen.</li>
  <li>Press C to scroll.</li>
</ul>
```

これをそのままM5Stack上に描ければ、画面表示の内容をコードから少し分離できます。説明文を増やすたびに座標を手で調整する作業も減ります。

## ブラウザ互換を目指さない

このライブラリはCSSとJavaScriptを今後も扱いません。スタイルシートを解釈したり、スクリプトを実行したりする方向には広げず、M5Stackの画面に静的なHTML風ドキュメントを描くことに集中します。

画像、テーブル、フォームも現時点では扱いません。M5Stackの情報表示に必要な範囲を、段階的に増やす方針です。

最初に対応しているのは以下のようなタグです。

- 見出し: `<h1>`, `<h2>`, `<h3>`
- ブロック: `<p>`, `<div>`
- 改行と罫線: `<br>`, `<hr>`
- 強調: `<b>`, `<strong>`, `<small>`
- リンク風表示: `<a>`
- リスト: `<ul>`, `<ol>`, `<li>`

`<a>` はリンク色と下線で描画しますが、まだクリックイベントはありません。`<ol>` も今は番号付きではなく箇条書きとして扱います。この割り切りで、まずは小さく動くViewerにしています。

## 使い方

M5Unifiedと一緒に使います。

```cpp
#include <M5Unified.h>
#include <M5HtmlViewer.h>

M5HtmlViewer viewer(M5.Display);

const char* html = R"HTML(
<h1>M5 HTML Viewer</h1>
<p>This is a lightweight HTML subset rendering test for Arduino.</p>
<hr>
<ul>
  <li><b>Headings</b> and paragraphs</li>
  <li><a href="https://m5stack.com">Links</a> with underline</li>
</ul>
)HTML";

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);

  viewer.setViewport(0, 0, M5.Display.width(), M5.Display.height());
  viewer.setPadding(8);
  viewer.render(html);
}

void loop() {
  M5.update();
}
```

描画先には `M5.Display` を渡します。`setViewport()` で描画領域を決め、`render()` にHTML文字列を渡すだけです。

## スクロールの考え方

M5HtmlViewerは内部でスクロール状態を持っていますが、ボタン入力までは管理しません。アプリ側でボタンを読み、スクロール量を更新して再描画します。

```cpp
int16_t scrollY = 0;

void loop() {
  M5.update();

  if (M5.BtnA.wasPressed()) {
    scrollY -= 20;
    if (scrollY < 0) scrollY = 0;
  }

  if (M5.BtnC.wasPressed()) {
    scrollY += 20;
    if (scrollY > viewer.contentHeight()) {
      scrollY = viewer.contentHeight();
    }
  }

  viewer.setScrollY(scrollY);
  viewer.render(html);
}
```

実際のサンプルでは、ボタンが押されたときだけ再描画しています。毎ループ描画しないほうが画面のちらつきや無駄な処理を抑えられます。

## 実装の流れ

内部では大きなDOMツリーを作りません。HTML文字列を先頭から読み、`<` と `>` でタグを拾い、タグ以外のテキストを単語単位で描画します。

大まかな流れはこうです。

1. viewportを背景色で塗る
2. HTML文字列を1文字ずつ読む
3. タグならスタイルや改行状態を更新する
4. テキストなら単語単位で幅を測る
5. viewport右端を超えそうなら改行する
6. 見えているY座標だけ描画する
7. 最終的な高さを `contentHeight()` 用に保持する

この方式はHTMLとしては単純ですが、ESP32上では扱いやすいです。巨大な構造をメモリ上に持たず、短い説明文やヘルプ画面なら十分に軽く描けます。

## テーマを変える

色は `M5HtmlViewerTheme` でまとめて変えられます。

```cpp
M5HtmlViewerTheme theme;
theme.background = TFT_BLACK;
theme.text = TFT_WHITE;
theme.heading = TFT_YELLOW;
theme.link = TFT_CYAN;
theme.rule = TFT_DARKGREY;

viewer.setTheme(theme);
viewer.render(html);
```

テーマ変更後は `render()` で再描画します。viewportは毎回背景色で塗り直されるため、画面の古い内容は残りません。

## いまの制限

このViewerはまだ初期段階です。特に以下は未対応です。

- 画像表示
- テーブル
- フォーム
- リンク選択とクリックイベント
- 日本語表示のためのフォント設定
- 長い単語の途中折り返し

CSSとJavaScriptは制限事項ではなく、意図的なスコープ外です。M5Stack上で小さなドキュメントを出す土台としてはもう使えます。今後はボタン要素、リンク選択、静的な装飾タグの追加あたりを入れると、設定画面や端末内マニュアルとしてかなり育てやすくなります。

## ビルド例

Arduino CLIを使う場合、M5Core向けには次のようにビルドできます。

```powershell
arduino-cli compile --fqbn esp32:esp32:m5stack_core --library . examples\BasicViewer
```

書き込みまで行う場合はポートを指定します。

```powershell
arduino-cli compile --fqbn esp32:esp32:m5stack_core --library . --upload -p COM11 examples\BasicViewer
```
