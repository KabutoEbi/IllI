#!/bin/sh
set -eu

test_dir=$(mktemp -d "${TMPDIR:-/tmp}/illi-test.XXXXXX")
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM

expect_bytes() {
    program=$1
    expected=$2
    input=${3-}
    printf '%s' "$program" > "$test_dir/program.illi"
    actual=$(./illi "$test_dir/program.illi" --input "$input" | od -An -tx1 | tr -d ' \n')
    if [ "$actual" != "$expected" ]; then
        echo "FAIL: $program: expected $expected, got $actual" >&2
        exit 1
    fi
}

expect_error() {
    program=$1
    message=$2
    printf '%s' "$program" > "$test_dir/program.illi"
    if ./illi "$test_dir/program.illi" > /dev/null 2> "$test_dir/error"; then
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
expect_bytes 'iiiiiiiiii[liiiiiiiliiiiiiiiiiliiili1111I]lii!li!iiiiiii!!iii!liiiiiiiiiiiiii!IIIIIIIIIIII!11iiiiiiiiiiiiiii!l!iii!IIIIII!IIIIIIII!li!l!' '48656c6c6f2c20576f726c64210a'
expect_error 'i i' "2: forbidden character ' '"
expect_error '[' "1: unmatched '['"
expect_error ']' "1: unmatched ']'"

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
