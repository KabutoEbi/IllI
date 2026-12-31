#!/bin/sh
set -eu

test_dir=$(mktemp -d "${TMPDIR:-/tmp}/illi-test.XXXXXX")
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM

expect_bytes() {
    program=$1
    expected=$2
    shift 2
    input=${1-}
    if [ "$#" -gt 0 ]; then
        shift
    fi
    printf '%s' "$program" > "$test_dir/program.illi"
    ./illi "$test_dir/program.illi" --input "$input" "$@" > "$test_dir/output"
    actual=$(od -An -tx1 "$test_dir/output" | tr -d ' \n')
    if [ "$actual" != "$expected" ]; then
        echo "FAIL: $program: expected $expected, got $actual" >&2
        exit 1
    fi
}

expect_error() {
    program=$1
    message=$2
    shift 2
    printf '%s' "$program" > "$test_dir/program.illi"
    if ./illi "$test_dir/program.illi" "$@" > /dev/null 2> "$test_dir/error"; then
        echo "FAIL: $program: expected an error" >&2
        exit 1
    fi
    if ! grep -F "$message" "$test_dir/error" > /dev/null; then
        echo "FAIL: $program: expected error containing: $message" >&2
        exit 1
    fi
}

expect_bytes 'iii!' '03'
expect_bytes 'I!' 'ff'
expect_bytes 'iii[li1I]l!' '03'
expect_bytes '|!' '41' 'A'
expect_bytes '1i!' '01'
expect_bytes 'i!!' '0101'
expect_bytes '[]!' '00'
expect_bytes "$(printf '\r\n\n\r')" ''
expect_bytes "$(printf '\nii\r\n[li1\rI]\n\nl!\n!')" '0202'
expect_bytes 'iiiiiiiiii[liiiiiiiliiiiiiiiiiliiili1111I]lii!li!iiiiiii!!iii!liiiiiiiiiiiiii!IIIIIIIIIIII!11iiiiiiiiiiiiiii!l!iii!IIIIII!IIIIIIII!li!l!' '48656c6c6f2c20576f726c64210a'
expect_error 'i i' "2: forbidden character ' '"
expect_error "$(printf 'i\r\n\t')" "4: forbidden character '\t'"
expect_error "$(printf '\ni\n[')" "4: unmatched '['"
expect_error "$(printf 'i\r\n]')" "4: unmatched ']'"
expect_error '[' "1: unmatched '['"
expect_error ']' "1: unmatched ']'"

expect_bytes '!!IiiI!!!' '41' '' --extended
expect_bytes "$(printf '!\n!I\r\niiI!\r!!')" '41' '' --extended
expect_bytes "$(printf 'i[\n]!')" '00' '' --extended
expect_bytes '!!1111!!!' 'ff' '' --extended
expect_bytes '!!Iiiii!!!' '00' '' --extended
expect_bytes '!!i!!!!1!!!' '03' '' --extended
expect_bytes '|[]|[]![]!' '4142' 'AB' --extended
expect_bytes '|[]l[]!' '41' 'A' --extended
expect_bytes 'i[[]]!' '00' '' --extended
expect_bytes '[!!IiiI!![]]i!' '01' '' --extended
expect_bytes '!!l!![li1I]l!' '02' '' --extended
expect_error '!!!!' '1: empty base-4 literal' --extended
expect_error "$(printf '\n!!\r\n!!')" '2: empty base-4 literal' --extended
expect_error "$(printf '!!I\r\n[!!')" '6: invalid base-4 digit' --extended
expect_error 'i!!I' '2: unterminated base-4 literal' --extended
expect_error '!!I[!!' '4: invalid base-4 digit' --extended
expect_error '!!I !!' "4: forbidden character ' '" --extended
expect_error '!!I!![' "6: unmatched '['" --extended
expect_error '[]]' "3: unmatched ']'" --extended

if [ "$(./illi --version)" != 'illi 0.3.0' ]; then
    echo 'FAIL: unexpected interpreter version' >&2
    exit 1
fi

actual=$(./illi examples/hello.illi | od -An -tx1 | tr -d ' \n')
if [ "$actual" != '48656c6c6f2c20576f726c64210a' ]; then
    echo "FAIL: examples/hello.illi: unexpected output" >&2
    exit 1
fi

expected_fizzbuzz="$test_dir/fizzbuzz.expected"
actual_fizzbuzz="$test_dir/fizzbuzz.actual"
: > "$expected_fizzbuzz"
n=1
while [ "$n" -le 100 ]; do
    if [ $((n % 15)) -eq 0 ]; then
        printf 'FizzBuzz\n' >> "$expected_fizzbuzz"
    elif [ $((n % 3)) -eq 0 ]; then
        printf 'Fizz\n' >> "$expected_fizzbuzz"
    elif [ $((n % 5)) -eq 0 ]; then
        printf 'Buzz\n' >> "$expected_fizzbuzz"
    else
        printf '%s\n' "$n" >> "$expected_fizzbuzz"
    fi
    n=$((n + 1))
done
./illi examples/fizzbuzz.illi > "$actual_fizzbuzz"
if ! cmp -s "$expected_fizzbuzz" "$actual_fizzbuzz"; then
    echo "FAIL: examples/fizzbuzz.illi: unexpected output" >&2
    exit 1
fi

make install DESTDIR="$test_dir/root" PREFIX=/usr > /dev/null
if [ ! -x "$test_dir/root/usr/bin/illi" ]; then
    echo 'FAIL: make install did not install an executable' >&2
    exit 1
fi
make uninstall DESTDIR="$test_dir/root" PREFIX=/usr > /dev/null
if [ -e "$test_dir/root/usr/bin/illi" ]; then
    echo 'FAIL: make uninstall did not remove the executable' >&2
    exit 1
fi

echo 'All tests passed.'
