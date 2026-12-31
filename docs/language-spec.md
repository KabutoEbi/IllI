# IllI Language Specification / IllI言語仕様

Version 1.2

[English](#english) | [日本語](#日本語)

## English

### 1. Source format

IllI uses eight instruction characters:

```text
i I l 1 ! | [ ]
```

Both modes ignore line breaks (LF, CRLF, or CR) before recognizing instructions.
They may appear anywhere, even between the characters of `!!` or `[]` or between digits in
extended mode. After removing line breaks, the default mode uses this grammar:

```ebnf
program = { "i" | "I" | "l" | "1" | "!" | "|" | "[" | "]" } ;
```

- Instructions are case-sensitive.
- Comments and all other whitespace, including spaces and tabs, are forbidden.
- An empty source file is a valid program that does nothing.
- `.illi` is the recommended file extension, but it has no effect on execution.
- Loop brackets must be paired and may be nested.
- The reference interpreter enables the extensions in section 8 with
  `--extended`. Mode selection does not consume any source bytes.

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

- Any byte other than the eight instruction characters, LF, or CR.
- An opening `[` without a matching closing bracket.
- A closing `]` without a matching opening bracket.

The reference interpreter reports source positions as one-based byte offsets
in the original file, counting both bytes of CRLF.
A valid program may still run forever; termination is not guaranteed.

### 7. Examples

Echo one input byte:

```text
|!
```

Output `@` (ASCII byte 64):

```text
iiiiiiii
[liiiiiiii1I]
l!
```

Copy input until a zero byte or end of input:

```text
|[!|]
```

### 8. Extended mode

The interpreter reads instructions left to right. When it reaches `!!` at an
instruction boundary, it reads a base-4 literal up to the next `!!`.
When it reaches `[]`, it reads one exchange instruction. All other instructions
use the rules above.

- A literal must contain at least one digit, from most to least significant.
  The digits `i`, `I`, `l`, and `1` represent 0, 1, 2, and 3. The
  instruction stores the value modulo 256 in the current cell. For example,
  `!!IiiI!!!` loads 65 and outputs `A`.
- `[]` exchanges the current cell with a separate unsigned 8-bit value
  initialized to 0 at the start of each run. It leaves the data pointer in
  place. For example, `|[]|[]![]!` outputs `AB` when given the input `AB`.
- Brackets consumed by an exchange instruction do not participate in loop
  matching. In `[[]]`, the inner pair exchanges values and the outer pair
  forms a loop.
- Empty and unterminated literals and bytes other than digits inside a
  literal are rejected before execution. Errors use one-based source byte
  offsets. In this mode a pair of consecutive `!` characters at an instruction
  boundary always starts a literal.

## 日本語

### 1. ソース形式

IllIでは、次の8文字を命令に使います。

```text
i I l 1 ! | [ ]
```

通常モードと拡張モードのどちらでも、命令を読み取る前に改行（LF、CRLF、CR）を
無視します。改行はどこにでも入れられます。拡張モードの `!!` や `[]` の2文字の間や、
4進数の桁の間も同様です。改行を除いた通常モードの文法は次のとおりです。

```ebnf
program = { "i" | "I" | "l" | "1" | "!" | "|" | "[" | "]" } ;
```

- 大文字と小文字を区別します。
- スペースやタブなど、改行以外の空白文字とコメントは使用できません。
- 空のソースファイルは、何もせず正常終了する有効なプログラムです。
- 拡張子には `.illi` を推奨しますが、実行には影響しません。
- ループの括弧は対応している必要があります。入れ子にできます。
- リファレンス処理系では `--extended` で第8節の拡張命令を有効にできます。
  モードの指定にソース内のバイトは使いません。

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

- 命令に使う8文字とLF、CR以外のバイトを含むプログラム。
- 対応する `]` がない `[` を含むプログラム。
- 対応する `[` がない `]` を含むプログラム。

リファレンス処理系は、元のファイルの先頭を1とするバイト位置でエラー箇所を報告します。
改行も位置に含め、CRLFは2バイトと数えます。
有効なプログラムでも無限に実行される場合があり、停止は保証されません。

### 7. 例

入力を1バイト出力するプログラム:

```text
|!
```

`@`（ASCII値64）を出力するプログラム:

```text
iiiiiiii
[liiiiiiii1I]
l!
```

値0または入力終端まで入力を複写するプログラム:

```text
|[!|]
```

### 8. 拡張モード

命令は左から順に読み取ります。命令の先頭で `!!` が現れたら、次の
`!!` までを4進数リテラルとして読み取ります。`[]` が現れたら、1つの交換命令として
読み取ります。それ以外の命令には通常モードと同じ規則が適用されます。

- リテラルには1桁以上必要で、上位桁から順に書きます。`i`、`I`、`l`、`1` は
  それぞれ0、1、2、3を表します。値を256で割った余りを現在のセルに格納します。
  たとえば `!!IiiI!!!` は65を格納し、`A` を出力します。
- `[]` は現在のセルと、実行開始時に0で初期化される符号なし8ビットの退避セルを
  交換します。データポインタは移動しません。たとえば `|[]|[]![]!` に
  `AB` を入力すると `AB` を出力します。
- 交換命令に使われる括弧は、ループの括弧の対応付けから除きます。
  `[[]]` では内側が交換命令、外側がループです。
- 空のリテラル、閉じていないリテラル、桁以外のバイトを含むリテラルは実行前に
  エラーになります。位置はソース先頭を1とするバイト位置で示します。
  命令の先頭に連続する2つの `!` がある場合は、常にリテラルの開始として扱います。
