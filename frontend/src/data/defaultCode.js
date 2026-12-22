export const DEFAULT_CODE = `int main() {
    int a = 10;
    int b = 20;
    int result = a + b;

    if (result > 20) {
        result++;
    }

    return result;
}`;

export const FALLBACK_EXAMPLES = [
  {
    id: 'simple-declaration',
    label: 'Simple Declaration',
    filename: '01_declaration.src',
    code: 'int a = 5 + 3;'
  },
  {
    id: 'valid-program',
    label: 'Valid Program',
    filename: '02_valid_program.src',
    code: `/* Sample program: sum of the even numbers from 1 to 10.
   Block comments and line comments are removed by the lexer. */
int total = 0;          // running sum
float rate = 2.5e-1;
char grade = 'A';
string name = "mini compiler";
bool done = false;

int square(int n) {
    return n * n;
}

int main() {
    int i;
    for (i = 1; i <= 10; i++) {
        if (i % 2 == 0 && !done) {
            total += square(i);
        } else {
            continue;
        }
    }
    while (total > 100 || rate < 1.0) {
        total = total - (10 + 2) * 3;
        rate *= 2;
    }
    return 0;
}`
  },
  {
    id: 'lexical-errors',
    label: 'Lexical Errors',
    filename: '03_lexical_errors.src',
    code: `int count = 10;
int 2value = 5;          // identifier cannot start with a digit
float price = 3.14.15;   // malformed number
int total = count @ 2;   // invalid character
bool ok = count & 1;     // single '&' is not an operator
string msg = "hello;     // unterminated string
char c = 'xy';           // more than one character`
  },
  {
    id: 'syntax-errors',
    label: 'Syntax Errors',
    filename: '04_syntax_errors.src',
    code: `int a = 5 + ;
int b = 10
float c = (a + b * 2;
x = = 4;
if (a > b {
    a = b;
}
else b = a;
int while = 3;
5 + 3;`
  },
  {
    id: 'mixed-errors',
    label: 'Mixed Errors',
    filename: '05_mixed_errors.src',
    code: `int main() {
    int x = 12abc;
    if (x > 0) {
        x = x - 1
    }
    return x;`
  }
];
