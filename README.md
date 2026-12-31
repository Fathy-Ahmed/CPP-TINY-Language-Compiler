# C++ TINY Language Compiler

A Windows desktop application that implements the **lexical and syntax analysis phases** of a compiler for the TINY programming language.

The project provides:

- A scanner that converts TINY source code into a structured token stream.
- A recursive-descent parser that constructs a textual abstract syntax tree (AST).
- Lexical and syntax error detection with source line information.
- A native Win32 graphical interface for editing, loading, scanning, and reviewing source code.
- A console test harness for running scanner and parser examples without the GUI.
- NFA and DFA diagrams plus supporting project documents.

![Full Scanner NFA](<diagrams/nfa/full scanner.png>)

> The diagram above summarizes the complete scanner NFA. DFA and NFA collections are available under `diagrams/`.

---

## Table of Contents

- [Project Overview](#project-overview)
- [Features](#features)
- [Supported TINY Language](#supported-tiny-language)
- [Example Program](#example-program)
- [GUI Application](#gui-application)
- [Scanner and Parser Output](#scanner-and-parser-output)
- [Error Handling](#error-handling)
- [Project Structure](#project-structure)
- [Requirements](#requirements)
- [Build Instructions](#build-instructions)
- [Running the Application](#running-the-application)
- [Console Test Mode](#console-test-mode)
- [Development Notes](#development-notes)
- [Documentation and Diagrams](#documentation-and-diagrams)
- [Known Limitations](#known-limitations)
- [Future Improvements](#future-improvements)
- [License](#license)

---

## Project Overview

TINY is a small educational programming language commonly used to teach compiler construction. This repository implements the front end of a TINY compiler:

1. **Lexical analysis** reads source characters and produces tokens.
2. **Syntax analysis** reads tokens and verifies that they follow the TINY grammar.
3. **AST generation** organizes valid syntax into a parse tree.
4. **Report generation** combines source text, token tables, statistics, AST output, and errors.

The implementation is written in C++ and uses the native Windows API for its graphical interface. It does not generate machine code or execute TINY programs.

---

## Features

### Lexical Analysis

- Recognizes reserved words.
- Recognizes identifiers and integer numbers.
- Recognizes arithmetic, comparison, and assignment operators.
- Recognizes punctuation and separators.
- Supports string literals.
- Supports `{ ... }` comments.
- Reports nested comments.
- Reports unterminated comments and strings.
- Rejects identifiers that begin with a digit.
- Reports unknown characters.
- Tracks the source line for every token.

### Syntax Analysis

- Implements a recursive-descent parser.
- Parses statement lists and nested statements.
- Parses `if`, `repeat`, `read`, `write`, and assignment statements.
- Parses arithmetic expressions with operator precedence.
- Parses comparison conditions.
- Produces a textual parse tree.
- Recovers from some syntax errors and continues scanning subsequent input.

### Graphical Interface

- Displays a source editor.
- Loads source files through a native Windows file dialog.
- Clears the editor and report.
- Displays a complete analysis report.
- Selects and focuses the source line associated with the first syntax error.
- Resizes controls automatically as the window changes size.

---

## Supported TINY Language

### Reserved Words

| Reserved word | Token |
|---|---|
| `if` | `IF_KW` |
| `then` | `THEN_KW` |
| `else` | `ELSE_KW` |
| `end` | `END_KW` |
| `repeat` | `REPEAT_KW` |
| `until` | `UNTIL_KW` |
| `read` | `READ_KW` |
| `write` | `WRITE_KW` |

Reserved-word matching is case-insensitive, while the original lexeme is preserved in the token table.

### Token Categories

| Category | Lexemes or examples |
|---|---|
| Identifier | `x`, `factor`, `result1` |
| Number | `0`, `42`, `1000` |
| String literal | `"hello"` |
| Assignment | `:=` |
| Arithmetic operators | `+`, `-`, `*`, `/` |
| Comparison operators | `=`, `<` |
| Separator | `;`, `,` |
| Punctuation | `(`, `)` |
| Comment | `{ comment text }` |

### Identifier Rules

- An identifier starts with a letter.
- Following characters may be letters or digits.
- An identifier cannot start with a digit.
- Reserved words are recognized before identifiers.

For example, `2abc` is reported as an invalid identifier, while `abc2` is valid.

### Expression Grammar

The parser implements the following precedence:

```text
expression -> term ((+ | -) term)*
term       -> factor ((* | /) factor)*
factor     -> NUMBER | ID | STRING_LITERAL | (expression)
condition  -> expression COMPARISON_OPERATOR expression
```

As a result, multiplication and division have higher precedence than addition and subtraction.

### Statement Grammar

```text
program        -> statement_list
statement_list -> statement (; statement)*

statement      -> if_stmt
                 | repeat_stmt
                 | read_stmt
                 | write_stmt
                 | assign_stmt

if_stmt        -> if condition then statement_list
                   (else statement_list)?
                   end

repeat_stmt    -> repeat statement_list until condition
read_stmt      -> read ID (, ID)*
write_stmt     -> write expression (, expression)*
assign_stmt    -> ID := expression
```

---

## Example Program

```tiny
read x;
if x < 10 then
  fact := 1;
  repeat
    fact := fact * x;
    x := x - 1
  until x = 0;
  write fact
else
  write "input too large"
end
```

The generated report includes a token table, token statistics, parse tree, and an error section.

---

## GUI Application

### Main Controls

| Control | Description |
|---|---|
| **Scanner Input** | Editable multiline source-code area. |
| **Scan Source** | Runs lexical analysis and recursive-descent parsing. |
| **Load File** | Opens a text, `.tiny`, `.tny`, `.cpp`, or `.h` file. |
| **Clear** | Clears the source and output areas. |
| **Scanner Output** | Read-only multiline report. |

### Basic Workflow

1. Start `scanner_gui.exe`.
2. Type or paste TINY source code into the input area.
3. Alternatively, click **Load File** and select a source file.
4. Click **Scan Source**.
5. Review the token table, statistics, parse tree, and errors.
6. When a syntax error is detected, the source editor selects the relevant line.

---

## Scanner and Parser Output

The report has this structure:

```text
TINY Language Scanner Report
============================================================

Source Code
-----------
[Original source code]

Token Table
-----------
Line  Lexeme                  Token Type
...

Statistics
----------
Keywords
Identifiers
Numbers
Operators
Symbols
Unknown tokens
Lexical Errors
Syntax Errors
Total tokens

Parse Tree
----------
[Indented AST representation]

Syntax Errors
-------------
[Syntax error messages or success message]

Lexical Errors
--------------
[Lexical error messages or success message]
```

Each AST node contains a kind, optional value, optional source line, and child nodes.

---

## Error Handling

### Lexical Errors

The scanner reports errors such as:

- Unterminated `{ ... }` comments.
- Unterminated string literals.
- Identifiers that begin with digits.
- Invalid characters.
- Unexpected `:` characters not followed by `=`.
- Nested comments.

Example:

```text
Line 1: Invalid identifier '2abc' (identifiers cannot start with digits).
```

### Syntax Errors

The parser reports:

- Missing `then` or `end` keywords.
- Missing comparison operators in conditions.
- Unexpected factors or statements.
- Missing parentheses.
- Unexpected tokens at the end of a program.
- Assignment operators that are missing or misplaced.

Example:

```text
Syntax Error (Line 1): Expected THEN_KW (reserved word) in if statement but found 'write'.
```

The parser includes synchronization logic for semicolons, `end`, and `until` to continue after selected syntax errors.

---

## Project Structure

```text
CPP-Compiler/
├── README.md
├── scanner_gui.exe              # Prebuilt GUI executable
├── new_scanner_gui.exe          # Updated/prebuilt GUI executable
├── test.pdf                     # Test or project reference PDF
├── source_code/
│   ├── main.cpp                 # Scanner, parser, AST, report, and Win32 GUI
│   ├── tiny.exe                 # Existing executable build
│   └── tiny_test.exe            # Existing console test build
├── diagrams/
│   ├── nfa/                     # NFA diagrams for language patterns
│   └── dfa/                     # DFA diagrams for language patterns
└── documents/
    ├── Full Scanner.docx
    ├── full scanner.pdf
    ├── NFA & DFA Document.pdf
    ├── NFA TO DFA TABLES.xlsx
    ├── tiny language regex.docx
    └── tiny language regex.pdf
```

The `source_code` directory is tracked by the parent repository as a nested Git repository entry. When editing or committing source changes, perform Git operations inside `source_code` first, then update the parent repository entry if appropriate.

---

## Requirements

### To Run

- Windows 10 or Windows 11.
- A graphical Windows session.
- No external runtime library should be required for the prebuilt executables.

### To Build

Choose one of the following C++ toolchains:

- **MinGW-w64 with g++** (recommended for the commands below).
- Microsoft Visual C++ Build Tools or Visual Studio with C++ desktop support.

The source uses:

- C++17 standard library features.
- Native Win32 APIs.
- Windows common controls and file dialogs.
- `windows.h` and `commdlg.h`.

---

## Build Instructions

Open **PowerShell** or **Command Prompt** at the repository root.

### Build the GUI with MinGW-w64

```powershell
g++ -std=c++17 -O2 -DUNICODE -D_UNICODE `
  source_code/main.cpp `
  -o scanner_gui.exe `
  -mwindows -lcomdlg32 -lcomctl32 -lgdi32 -luser32 -lkernel32
```

PowerShell continuation is shown with backticks. For Command Prompt, remove the line continuations and place the command on one line:

```bat
g++ -std=c++17 -O2 -DUNICODE -D_UNICODE source_code/main.cpp -o scanner_gui.exe -mwindows -lcomdlg32 -lcomctl32 -lgdi32 -luser32 -lkernel32
```

### Build the GUI with Microsoft C++

Open a **Developer Command Prompt for VS**, then run:

```bat
cl /nologo /std:c++17 /DUNICODE /D_UNICODE /EHsc source_code\main.cpp user32.lib gdi32.lib comdlg32.lib comctl32.lib /link /SUBSYSTEM:WINDOWS
```

Microsoft Visual C++ may require project-generated resource or entry-point adjustments if this command is adapted to a specific Visual Studio version.

### Build from the `source_code` Directory

```powershell
Set-Location source_code
g++ -std=c++17 -O2 -DUNICODE -D_UNICODE main.cpp -o tiny.exe -mwindows -lcomdlg32 -lcomctl32 -lgdi32 -luser32 -lkernel32
```

---

## Running the Application

Double-click:

```text
scanner_gui.exe
```

or run it from PowerShell:

```powershell
.\scanner_gui.exe
```

If you rebuild the application into `source_code`, run:

```powershell
.\source_code\tiny.exe
```

---

## Console Test Mode

The same source file contains a console test harness controlled by the `TEST_CONSOLE` macro.

Build it with MinGW-w64:

```powershell
g++ -std=c++17 -O2 -DUNICODE -D_UNICODE -DTEST_CONSOLE `
  source_code/main.cpp `
  -o tiny_test.exe `
  -lcomdlg32 -lgdi32 -luser32 -lkernel32
```

Run it:

```powershell
.\tiny_test.exe
```

The current harness tests:

1. A valid TINY program.
2. An `if` statement missing `then`.
3. An unterminated string literal.
4. An identifier that begins with a digit.

The console report is written to standard output.

---

## Development Notes

- `scan(...)` performs lexical analysis and appends an `ENDOFFILE` token.
- `Parser` implements recursive-descent parsing over the complete token vector.
- `ASTNode` is the in-memory node representation for the parse tree.
- `buildReport(...)` combines scanning, parsing, token counts, AST formatting, and diagnostics.
- `windowProc(...)` is the Win32 message handler.
- `resizeControls(...)` recalculates the layout for the source and output panels.
- `highlightErrorLine(...)` uses Win32 edit-control selection APIs to highlight the first source line associated with an error.
- UTF-8 and UTF-16 conversion helpers bridge C++ strings with Win32 wide-string APIs.

The parser uses source line numbers in error messages and AST nodes to help locate problems.

---

## Documentation and Diagrams

The repository includes additional project material:

- `diagrams/nfa/` — NFA diagrams for reserved words and language constructs.
- `diagrams/dfa/` — DFA diagrams for numbers, identifiers, operators, comments, and punctuation.
- `documents/NFA & DFA Document.pdf` — combined automata documentation.
- `documents/NFA TO DFA TABLES.xlsx` — transition-table workbook.
- `documents/tiny language regex.pdf` — TINY language regex documentation.
- `documents/full scanner.pdf` — full scanner report/documentation.
- `documents/*.docx` — editable Word versions of the project documents.

These assets complement the source implementation and are useful for studying how regular expressions are converted into NFAs and DFAs.

---

## Known Limitations

- The compiler does not perform semantic analysis or code generation.
- TINY programs are not executed.
- String literals are accepted by the factor parser and token scanner, although TINY language specifications may vary by course or assignment.
- Comparison parsing currently recognizes `=` and `<`.
- The syntax parser has limited error recovery.
- The GUI has no built-in syntax highlighting or source search.
- The project is Windows-specific because it uses the Win32 API.
- Comment syntax is restricted to `{ ... }`.
- Case-insensitive reserved-word lookup does not forbid matching substrings inside identifiers.

---

## Future Improvements

Potential extensions include:

- Semantic analysis and symbol-table construction.
- Intermediate-code generation.
- Syntax highlighting and line numbers in the editor.
- Configurable themes and font settings.
- Exporting token and AST reports to text or JSON.
- Additional comparison operators and language constructs.
- Better parser recovery and diagnostic suggestions.
- Cross-platform GUI support.
- Automated unit tests for scanner and parser rules.
- A formal grammar file or parser-generator integration.

---

## License

No license file is currently included in this repository. Copyright and redistribution terms should be confirmed with the repository owner before reuse or distribution.
