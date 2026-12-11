/*
 * Advanced Calculator in C
 * - Recursive descent expression parser (correct operator precedence)
 * - Operators: + - * / % ^ (power, right-associative), unary minus, ( )
 * - Functions: sin cos tan asin acos atan sqrt abs ln log exp floor ceil fact
 * - Constants: pi, e, ans (previous result)
 * - Commands: history, deg, rad, help, clear, quit
 *
 * Compile: gcc calculator.c -o calculator -lm
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define MAX_HISTORY 100
#define LINE_SIZE   256
#define PI          3.14159265358979323846

static const char *p;            /* current parse position */
static int  error_flag = 0;
static char error_msg[128];
static double ans = 0.0;
static int use_degrees = 0;

static char history[MAX_HISTORY][LINE_SIZE];
static double history_result[MAX_HISTORY];
static int history_count = 0;

static double parse_expr(void);

static void fail(const char *msg) {
    if (!error_flag) {
        error_flag = 1;
        snprintf(error_msg, sizeof error_msg, "%s", msg);
    }
}

static void skip_spaces(void) {
    while (isspace((unsigned char)*p)) p++;
}

static double factorial(double x) {
    if (x < 0 || x != floor(x)) { fail("fact needs a non-negative integer"); return 0; }
    if (x > 170)                { fail("fact argument too large");           return 0; }
    double r = 1;
    for (int i = 2; i <= (int)x; i++) r *= i;
    return r;
}

static double apply_function(const char *name, double x) {
    double to_rad = use_degrees ? PI / 180.0 : 1.0;
    double to_out = use_degrees ? 180.0 / PI : 1.0;

    if (!strcmp(name, "sin"))   return sin(x * to_rad);
    if (!strcmp(name, "cos"))   return cos(x * to_rad);
    if (!strcmp(name, "tan"))   return tan(x * to_rad);
    if (!strcmp(name, "asin")) {
        if (x < -1 || x > 1) { fail("asin domain is [-1, 1]"); return 0; }
        return asin(x) * to_out;
    }
    if (!strcmp(name, "acos")) {
        if (x < -1 || x > 1) { fail("acos domain is [-1, 1]"); return 0; }
        return acos(x) * to_out;
    }
    if (!strcmp(name, "atan"))  return atan(x) * to_out;
    if (!strcmp(name, "sqrt")) {
        if (x < 0) { fail("sqrt of a negative number"); return 0; }
        return sqrt(x);
    }
    if (!strcmp(name, "abs"))   return fabs(x);
    if (!strcmp(name, "ln")) {
        if (x <= 0) { fail("ln needs a positive number"); return 0; }
        return log(x);
    }
    if (!strcmp(name, "log")) {
        if (x <= 0) { fail("log needs a positive number"); return 0; }
        return log10(x);
    }
    if (!strcmp(name, "exp"))   return exp(x);
    if (!strcmp(name, "floor")) return floor(x);
    if (!strcmp(name, "ceil"))  return ceil(x);
    if (!strcmp(name, "fact"))  return factorial(x);

    fail("unknown function");
    return 0;
}

/* number | constant | function(expr) | ( expr ) */
static double parse_primary(void) {
    skip_spaces();

    if (*p == '(') {
        p++;
        double v = parse_expr();
        skip_spaces();
        if (*p != ')') { fail("missing ')'"); return 0; }
        p++;
        return v;
    }

    if (isdigit((unsigned char)*p) || *p == '.') {
        char *end;
        double v = strtod(p, &end);
        p = end;
        return v;
    }

    if (isalpha((unsigned char)*p)) {
        char name[16];
        int i = 0;
        while (isalnum((unsigned char)*p) && i < 15) name[i++] = *p++;
        name[i] = '\0';
        skip_spaces();

        if (*p == '(') {
            p++;
            double arg = parse_expr();
            skip_spaces();
            if (*p != ')') { fail("missing ')'"); return 0; }
            p++;
            return apply_function(name, arg);
        }

        if (!strcmp(name, "pi"))  return PI;
        if (!strcmp(name, "e"))   return exp(1.0);
        if (!strcmp(name, "ans")) return ans;

        fail("unknown name");
        return 0;
    }

    fail("unexpected character or missing operand");
    return 0;
}

static double parse_unary(void);

/* primary [ ^ unary ]   (right-associative, so 2^3^2 = 2^9) */
static double parse_power(void) {
    double base = parse_primary();
    skip_spaces();
    if (*p == '^') {
        p++;
        double exponent = parse_unary();
        if (base == 0 && exponent < 0) { fail("zero to a negative power"); return 0; }
        double r = pow(base, exponent);
        if (isnan(r)) { fail("invalid power"); return 0; }
        return r;
    }
    return base;
}

/* [+|-] unary | power   (so -2^2 = -4, like in maths) */
static double parse_unary(void) {
    skip_spaces();
    if (*p == '-') { p++; return -parse_unary(); }
    if (*p == '+') { p++; return  parse_unary(); }
    return parse_power();
}

/* unary { (*|/|%) unary } */
static double parse_term(void) {
    double left = parse_unary();
    for (;;) {
        skip_spaces();
        char op = *p;
        if (op != '*' && op != '/' && op != '%') return left;
        p++;
        double right = parse_unary();
        if (op == '*') {
            left *= right;
        } else {
            if (right == 0) { fail("division by zero"); return 0; }
            left = (op == '/') ? left / right : fmod(left, right);
        }
    }
}

/* term { (+|-) term } */
static double parse_expr(void) {
    double left = parse_term();
    for (;;) {
        skip_spaces();
        char op = *p;
        if (op != '+' && op != '-') return left;
        p++;
        double right = parse_term();
        left = (op == '+') ? left + right : left - right;
    }
}

static int evaluate(const char *text, double *out) {
    p = text;
    error_flag = 0;
    double v = parse_expr();
    skip_spaces();
    if (!error_flag && *p != '\0') fail("unexpected trailing input");
    if (!error_flag && (isinf(v) || isnan(v))) fail("result is out of range");
    if (error_flag) return 0;
    *out = v;
    return 1;
}

static void print_help(void) {
    puts("\nOperators : + - * / % ^  and parentheses, e.g. 2*(3+4)^2");
    puts("Functions : sin cos tan asin acos atan sqrt abs ln log exp floor ceil fact");
    puts("Constants : pi  e  ans (previous result)");
    puts("Commands  : history  deg  rad  clear  help  quit");
    puts("Examples  : sqrt(16) + 2^3^2   |   sin(pi/2)   |   fact(5) / ans\n");
}

static void print_history(void) {
    if (history_count == 0) { puts("No history yet."); return; }
    for (int i = 0; i < history_count; i++)
        printf("%3d: %s = %.10g\n", i + 1, history[i], history_result[i]);
}

int main(void) {
    char line[LINE_SIZE];

    puts("=== Advanced Calculator ===");
    puts("Type 'help' for usage, 'quit' to exit.");

    for (;;) {
        printf("\n[%s] > ", use_degrees ? "DEG" : "RAD");
        if (!fgets(line, sizeof line, stdin)) break;

        line[strcspn(line, "\r\n")] = '\0';

        /* trim leading spaces */
        char *cmd = line;
        while (isspace((unsigned char)*cmd)) cmd++;
        if (*cmd == '\0') continue;

        if (!strcmp(cmd, "quit") || !strcmp(cmd, "exit")) break;
        if (!strcmp(cmd, "help"))    { print_help();    continue; }
        if (!strcmp(cmd, "history")) { print_history(); continue; }
        if (!strcmp(cmd, "clear"))   { history_count = 0; ans = 0; puts("Cleared."); continue; }
        if (!strcmp(cmd, "deg"))     { use_degrees = 1; puts("Angle mode: degrees"); continue; }
        if (!strcmp(cmd, "rad"))     { use_degrees = 0; puts("Angle mode: radians"); continue; }

        double result;
        if (evaluate(cmd, &result)) {
            printf("= %.10g\n", result);
            ans = result;
            if (history_count < MAX_HISTORY) {
                snprintf(history[history_count], LINE_SIZE, "%s", cmd);
                history_result[history_count++] = result;
            }
        } else {
            printf("Error: %s\n", error_msg);
        }
    }

    puts("Goodbye!");
    return 0;
}
