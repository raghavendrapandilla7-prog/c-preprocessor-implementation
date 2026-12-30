#!/bin/sh
# Runs the preprocessor and checks its output.
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
failed=0

# check "test name" "input" "expected output"
check() {
    printf '%s\n' "$2" > "$dir/in.c"
    actual=$(./preprocessor "$dir/in.c" 2>&1)
    if [ "$actual" = "$3" ]; then
        echo "PASS: $1"
    else
        echo "FAIL: $1"
        echo "  expected: $3"
        echo "  actual:   $actual"
        failed=1
    fi
}

# check_error "test name" "input"
check_error() {
    printf '%s\n' "$2" > "$dir/in.c"
    ./preprocessor "$dir/in.c" > /dev/null 2>&1
    if [ $? -eq 1 ]; then
        echo "PASS: $1"
    else
        echo "FAIL: $1"
        failed=1
    fi
}

check "line comment"      'int a;// note'            'int a;'
check "block comment"     'int/* note */a;'          'int a;'
check "comment in string" 'char *s = "/* no */";'    'char *s = "/* no */";'
check "macro"             '#define MAX 10
int a = MAX;'                                        'int a = 10;'
check "macro in macro"    '#define A B
#define B 3
int a = A;'                                          'int a = 3;'
check "whole words only"  '#define MAX 10
int MAXIMUM;'                                        'int MAXIMUM;'
check "macro in string"   '#define MAX 10
char *s = "MAX";'                                    'char *s = "MAX";'
check "self reference"    '#define X X + 1
int a = X;'                                          'int a = X + 1;'

echo 'int from_header;' > "$dir/my.h"
check "include"           '#include "my.h"'          'int from_header;'
check "system include"    '#include <stdio.h>'       '#include <stdio.h>'

check_error "missing header"       '#include "missing.h"'
check_error "file includes itself" '#include "in.c"'
check_error "unclosed comment"     '/* open'
check_error "macro with arguments" '#define SQUARE(x) x'

# The sample program must behave the same before and after preprocessing.
./preprocessor sample/main.c > "$dir/sample_out.c" &&
gcc sample/main.c -o "$dir/before" &&
gcc "$dir/sample_out.c" -o "$dir/after" &&
"$dir/before" > "$dir/before.txt" &&
"$dir/after" > "$dir/after.txt" &&
cmp "$dir/before.txt" "$dir/after.txt"
if [ $? -eq 0 ]; then
    echo "PASS: sample program"
else
    echo "FAIL: sample program"
    failed=1
fi

exit $failed
