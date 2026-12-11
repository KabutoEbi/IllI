# IllI Language Specification / IllI言語仕様

Version 1.0

[English](#english) | [日本語](#日本語)

## English

### 1. Source format

An IllI program is a byte sequence containing only these eight instructions:

```text
i I l 1 ! | [ ]
```

The spaces above are for readability and are not part of the language. Formally:

```ebnf
program = { "i" | "I" | "l" | "1" | "!" | "|" | "[" | "]" } ;
```

- Instructions are case-sensitive.
- Whitespace, line breaks, and comments are not permitted.
- An empty source file is a valid program that does nothing.
- `.illi` is the recommended file extension, but it has no effect on execution.
- Each `[` must have one matching `]`; pairs may be nested.

### 2. Execution model

An IllI program runs on a machine with the following state:

- A tape of cells indexed by all integers, including negative integers.
- An 8-bit unsigned value in each cell, initially zero.
- A data pointer, initially at cell 0.
- An instruction pointer, initially at the first instruction.
- A byte input stream and a byte output stream.

The tape is unbounded in both directions at the language level. An implementation
may stop when its available resources are exhausted.

### 3. Instructions

“Current cell” means the cell selected by the data pointer.

| Instruction | Operation | Brainfuck |
|---|---|---|
| `i` | Add 1 to the current cell | `+` |
| `I` | Subtract 1 from the current cell | `-` |
| `l` | Move the data pointer one cell to the right | `>` |
| `1` | Move the data pointer one cell to the left | `<` |
| `!` | Append the current cell to the output | `.` |
| `\|` | Read one input byte into the current cell | `,` |
| `[` | If the current cell is 0, continue after the matching `]` | `[` |
| `]` | If the current cell is not 0, continue after the matching `[` | `]` |

After an instruction completes, execution continues with the next instruction
unless a loop instruction changes the instruction pointer. Execution ends
successfully when the instruction pointer passes the end of the program.

### 4. Arithmetic

Cell arithmetic is performed modulo 256:

```text
255 + 1 = 0
0 - 1 = 255
```

Overflow and underflow are not errors.

### 5. Input and output

Input and output operate on bytes, not characters.

- `!` writes the current cell value as one byte.
- `|` consumes the next input byte and stores it in the current cell.
- If no input remains, `|` stores 0.

IllI does not define a character encoding. Programs and users decide whether
bytes represent ASCII, UTF-8, binary data, or something else.

### 6. Validation and errors

Before execution, an implementation must reject a program containing:

- Any byte other than the eight instructions.
- An opening `[` without a matching closing bracket.
- A closing `]` without a matching opening bracket.

The reference interpreter reports source positions as one-based byte offsets.
A valid program may still run forever; termination is not guaranteed.

### 7. Examples

Echo one input byte:

```text
|!
```

Output `@` (ASCII byte 64):

```text
iiiiiiii[liiiiiiii1I]l!
```

Copy input until a zero byte or end of input:

```text
|[!|]
```

## 日本語

### 1. ソース形式

IllIプログラムは、次の8命令だけで構成されるバイト列です。

```text
i I l 1 ! | [ ]
```

上の空白は読みやすさのためのもので、言語には含まれません。形式的には次のように表せます。

```ebnf
program = { "i" | "I" | "l" | "1" | "!" | "|" | "[" | "]" } ;
```

- 大文字と小文字を区別します。
- 空白、改行、コメントは使用できません。
- 空のソースファイルは、何もせず正常終了する有効なプログラムです。
- 拡張子には `.illi` を推奨しますが、実行には影響しません。
- すべての `[` には対応する `]` が必要です。入れ子にできます。

### 2. 実行モデル

IllIプログラムは、次の状態を持つ機械上で動作します。

- 負の整数を含む、すべての整数で番号付けされたセルのテープ。
- 各セルに格納された符号なし8ビット値。初期値はすべて0。
- セル0を初期位置とするデータポインタ。
- 先頭の命令を初期位置とする命令ポインタ。
- バイト単位の入力ストリームと出力ストリーム。

言語仕様上、テープは左右へ無制限に伸びます。実装は、利用可能な資源を使い切った場合に
実行を停止できます。

### 3. 命令

「現在のセル」は、データポインタが選択しているセルを意味します。

| 命令 | 動作 | Brainfuck |
|---|---|---|
| `i` | 現在のセルへ1を加える | `+` |
| `I` | 現在のセルから1を引く | `-` |
| `l` | データポインタを右へ1セル移動する | `>` |
| `1` | データポインタを左へ1セル移動する | `<` |
| `!` | 現在のセルを出力へ追加する | `.` |
| `\|` | 入力を1バイト読み、現在のセルへ格納する | `,` |
| `[` | 現在のセルが0なら、対応する `]` の直後へ移動する | `[` |
| `]` | 現在のセルが0以外なら、対応する `[` の直後へ移動する | `]` |

ループ命令が命令ポインタを変更した場合を除き、命令の実行後は次の命令へ進みます。
命令ポインタがプログラムの末尾を越えると正常終了します。

### 4. 算術

セルの算術は256を法として行います。

```text
255 + 1 = 0
0 - 1 = 255
```

オーバーフローとアンダーフローはエラーになりません。

### 5. 入出力

入出力の単位は文字ではなくバイトです。

- `!` は現在のセルの値を1バイト出力します。
- `|` は次の入力バイトを現在のセルへ格納します。
- 入力が残っていない場合、`|` は0を格納します。

IllIは文字コードを定めません。バイトをASCII、UTF-8、バイナリデータなどの
どれとして扱うかは、プログラムと利用者に委ねられます。

### 6. 検証とエラー

実装は、実行前に次のプログラムをエラーとして拒否しなければなりません。

- 8命令以外のバイトを含むプログラム。
- 対応する `]` がない `[` を含むプログラム。
- 対応する `[` がない `]` を含むプログラム。

リファレンス処理系は、ソース先頭を1とするバイト位置でエラー箇所を報告します。
有効なプログラムでも無限に実行される場合があり、停止は保証されません。

### 7. 例

入力を1バイト出力するプログラム:

```text
|!
```

`@`（ASCII値64）を出力するプログラム:

```text
iiiiiiii[liiiiiiii1I]l!
```

値0または入力終端まで入力を複写するプログラム:

```text
|[!|]
```
