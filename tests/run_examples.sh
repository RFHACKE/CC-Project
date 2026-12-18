#!/usr/bin/env bash
# Runs minicc on every example and checks the exit status and final verdict.
cd "$(dirname "$0")/.." || exit 2
fail=0
check() {   # file expected-exit expected-text
    out=$(./minicc "$1"); code=$?
    if [ "$code" -ne "$2" ] || ! grep -qF -- "$3" <<<"$out"; then
        echo "  FAIL: $1 (exit $code, expected $2 and \"$3\")"; fail=1
    else
        echo "  ok:   $1"
    fi
}
echo "Examples:"
check examples/01_declaration.src     0 ">>> Syntax Valid"
check examples/02_valid_program.src   0 ">>> Syntax Valid"
check examples/03_lexical_errors.src  1 ">>> Lexical Error: the source contains invalid tokens (6 lexical, 0 syntax errors)"
check examples/04_syntax_errors.src   1 ">>> Syntax Error: the source does not follow the grammar (0 lexical, 7 syntax errors)"
check examples/05_mixed_errors.src    1 ">>> Syntax Error: the source does not follow the grammar (1 lexical, 2 syntax errors)"
exit $fail
