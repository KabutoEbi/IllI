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
expect_error 'i i' "2: forbidden character ' '"
expect_error '[' "1: unmatched '['"
expect_error ']' "1: unmatched ']'"

echo 'All tests passed.'
