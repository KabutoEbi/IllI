# IllI

[![CI](https://github.com/KabutoEbi/IllI/actions/workflows/ci.yml/badge.svg)](https://github.com/KabutoEbi/IllI/actions/workflows/ci.yml)

IllI is a tiny esoteric programming language with eight instruction characters:

```text
i I l 1 ! | [ ]
```

The deliberately similar-looking `i`, `I`, `l`, and `1` are part of the language.
Its execution model is similar to Brainfuck.

Interpreter version 0.3.0 implements language specification 1.2.

[English](#english) | [日本語](#日本語)

## English

### Instructions

| IllI | Operation | Brainfuck |
|---|---|---|
| `i` | Increment the current cell | `+` |
| `I` | Decrement the current cell | `-` |
| `l` | Move the pointer right | `>` |
| `1` | Move the pointer left | `<` |
| `!` | Output the current cell as one byte | `.` |
| `\|` | Read one byte into the current cell | `,` |
| `[` | Jump past the matching `]` if the current cell is zero | `[` |
| `]` | Jump after the matching `[` if the current cell is nonzero | `]` |

### Build and run

A C11 compiler and `make` are required. No external libraries are used.

```console
$ make
$ ./illi examples/hello.illi
Hello, World!
$ ./illi examples/fizzbuzz.illi
1
2
Fizz
...
$ make test
```

To install the interpreter:

```console
$ sudo make install
```

Use `PREFIX` to choose another installation location, for example
`make install PREFIX="$HOME/.local"`.

### Example

The following program prints `Hello, World!` followed by a newline:

```text
iiiiiiiiii
[liiiiiiiliiiiiiiiiiliiili1111I]
lii!li!iiiiiii!!iii!
liiiiiiiiiiiiii!IIIIIIIIIIII!
11iiiiiiiiiiiiiii!l!iii!IIIIII!IIIIIIII!li!l!
```

### Extensions

Use `--extended` to enable the two instructions below. The default mode uses
the original eight single-byte instructions.

- `!!digits!!` stores a base-4 literal in the current cell. The digits `i`,
  `I`, `l`, and `1` stand for 0, 1, 2, and 3. Values wrap modulo 256.
- `[]` exchanges the current cell with a separate 8-bit value that starts at 0
  and is shared across all tape positions.

```console
$ printf '!!IiiI!!!' > letter.illi
$ ./illi letter.illi --extended
A
$ printf '|[]|[]![]!' > exchange.illi
$ ./illi exchange.illi --extended --input AB
AB
```

### Language rules

See the [full language specification](docs/language-spec.md) for the execution
model, validation rules, and examples.

- You can insert line breaks (LF, CRLF, or CR) anywhere, including at the end of the file.
  Both modes ignore them. Spaces, tabs, and comments are invalid.
- `.illi` is the recommended file extension.
- Cells are unsigned 8-bit values and wrap between 0 and 255.
- The zero-initialized tape grows in both directions.
- Reading after the end of input stores zero.
- Every `[` must have a matching `]`.
- Input and output are raw bytes; `--input` supplies the command-line argument's bytes.

This two-line program echoes one input byte:

```console
$ printf '|\n!\n' > echo.illi
$ ./illi echo.illi --input A
A
```

## 日本語

IllI（イリー）は、`i I l 1 ! | [ ]` の8文字を命令に使う極小言語です。
よく似た `i`、`I`、`l`、`1` を意図的に採用しており、実行モデルは Brainfuck に似ています。

処理系のバージョンは 0.3.0、言語仕様は 1.2 です。

### 命令

| IllI | 動作 | Brainfuck |
|---|---|---|
| `i` | 現在のセルを1増やす | `+` |
| `I` | 現在のセルを1減らす | `-` |
| `l` | ポインタを右へ移動する | `>` |
| `1` | ポインタを左へ移動する | `<` |
| `!` | 現在のセルを1バイト出力する | `.` |
| `\|` | 1バイト読み、現在のセルへ格納する | `,` |
| `[` | 現在値が0なら、対応する `]` の直後へ移動する | `[` |
| `]` | 現在値が0以外なら、対応する `[` の直後へ戻る | `]` |

### ビルドと実行

C11対応コンパイラと `make` が必要です。外部ライブラリは使用しません。

```console
$ make
$ ./illi examples/hello.illi
Hello, World!
$ ./illi examples/fizzbuzz.illi
1
2
Fizz
...
$ make test
```

インストールする場合は `sudo make install` を実行します。インストール先を変更する場合は、
`make install PREFIX="$HOME/.local"` のように `PREFIX` を指定してください。

### 拡張命令

`--extended` を指定すると、次の2命令を使えます。通常モードでは従来どおり、
1文字ずつ8種類の命令として読みます。

- `!!桁列!!` は4進数を現在のセルに格納します。`i`、`I`、`l`、`1` は順に
  0、1、2、3を表し、値は256で割った余りになります。
- `[]` は現在のセルと退避セルの値を交換します。退避セルは初期値が0で、
  テープ上のどの位置からも同じセルにアクセスできます。

```console
$ printf '!!IiiI!!!' > letter.illi
$ ./illi letter.illi --extended
A
$ printf '|[]|[]![]!' > exchange.illi
$ ./illi exchange.illi --extended --input AB
AB
```

### 言語の規則

実行モデル、検証規則、例を含む詳細は[言語仕様](docs/language-spec.md)を参照してください。

- ソースの好きな位置に改行（LF、CRLF、CR）を入れられます。どちらのモードでも
  空行や末尾の改行を含めて無視します。スペース、タブ、コメントは使えません。
- 拡張子には `.illi` を推奨します。
- セルは符号なし8ビット値で、0と255の間を循環します。
- すべて0で初期化されたテープは左右へ伸びます。
- 入力終了後に読み込むと0を格納します。
- すべての `[` と `]` は対応している必要があります。
- 入出力は生のバイトです。`--input` でコマンドライン引数のバイト列を渡せます。

次の例では、入力を1バイト読み取って出力するプログラムを2行に分けて書いています。

```console
$ printf '|\n!\n' > echo.illi
$ ./illi echo.illi --input A
A
```

## License / ライセンス

[MIT License](LICENSE)
