# c-scientific-calculator
scientific calculator written in C supporting arithmetic and trigonometric expressions, degree/radian mode switching, ans memory, and calculation history.
# Advanced CLI Calculator in C

A command-line scientific calculator written in C (`calculator.c`) that evaluates mathematical expressions and tracks calculation history.

## Features
- Evaluates arithmetic and scientific expressions (such as `sin(...)`, `sqrt(...)`, etc.)
- Supports both **radians** (`rad`) and **degrees** (`deg`) angle modes
- Stores the previous result in `ans` for reuse in follow-up expressions
- Built-in command support: `help`, `history`, `clear`, `deg`, `rad`, `quit` / `exit`

## Compile & Run

### Windows (PowerShell / MinGW GCC)
```powershell
gcc calculator.c -lm -o calc.exe
.\calc.exe
