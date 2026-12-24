## ChangeLog

 This file keeps track of all the main changes for every version of the bismuth compiler project.

 ### Versioning rules

 Every bismuth version follow the same common pattern, `V x.x.x`.
 As for most of versioning models, the first number is the version major, the second one is the version minor and the last one is the debug patch.
  - The version-major number is bumped only for important changes that refactor, delete or add new modules or stepts in the compiling chain (not "only" for changes that makes a part program incompatible).
  - The version-minor number is bumped for every new feature adding something to the project capabilities.
  - The debug patch is bumped not only for debug actions and fixes, but also for changes that does not add a new feature to the compiler but still modifies and improves old code. It would be an example a reorganization of the code that just make the project cleaner, but does not fix or add anithing.


### Convention

Each entry starts with the version, formatted as `V x.x.x`, followed by the
committer in `<@username>` format and the date of the change.

Below the version header, each entry lists a set of fields in column form,
each written as `field_name:` followed by its value.         

---
 
 ### Bismuth Versions
 
 ---

 **V 0.20.4** &ensp; <@leonardo-bersellini> &emsp; 23 . 12 . 2026

 `commit:` Pointers dereferentiation *-o- (873c693)* 
 <br>
 `scope:` Codegen, Types, Parser
 <br>
 `features:` Unary operator* for dereferencing a pointer

 ---

 **V 0.20.3** &ensp; <@leonardo-bersellini> &emsp; 23 . 12 . 2026

 `commit:` Null value for pointers *-o- (d218e5b)* 
 <br>
 `scope:` All
 <br>
 `features:` Add nullptr

 ---

 **V 0.20.2** &ensp; <@leonardo-bersellini> &emsp; 22 . 12 . 2026

 `commit:` Pointers assignment *-o- (b00d85a)* 
 <br>
 `scope:` All
 <br>
 `features:` Assignment of values to pointer variables

 ---

 **V 0.20.1** &ensp; <@leonardo-bersellini> &emsp; 22 . 12 . 2026

 `commit:` Improve semantic control logic of print and read statements *-o- (d7d9332)* 
 <br>
 `scope:` Semantics
 <br>
 `features:` Better code of semantic control

 ---

 **V 0.20.0** &ensp; <@leonardo-bersellini> &emsp; 21 . 12 . 2026

 `commit:` Pointers declaration *-o- (85e9fe8)* 
 <br>
 `scope:` All
 <br>
 `features:` Declaration of a variable of pointer type

 ---

 **V 0.19.4** &ensp; <@leonardo-bersellini> &emsp; 21 . 12 . 2026

 `commit:` Introduce pointers in the type system *-o- (607e2b7)* 
 <br>
 `scope:` Types
 <br>
 `features:` New type: pointers (T*)

 ---

 **V 0.19.3** &ensp; <@leonardo-bersellini> &emsp; 21 . 12 . 2026

 `commit:` Globals in codegen scopestack are saved using varinfo *-o- (41b1996)* 
 <br>
 `scope:` Codegen
 <br>
 `features:` Also globals are stored as VarInfo

 ---

 **V 0.19.2** &ensp; <@leonardo-bersellini> &emsp; 20 . 12 . 2026

 `commit:` Improve some errors messages *-o- (9e0101c)* 
 <br>
 `scope:` Parser, Semantics
 <br>
 `features:` improve logs of errors

 ---

 **V 0.19.1** &ensp; <@leonardo-bersellini> &emsp; 20 . 12 . 2026

 `commit:` Short-circuit logical operators *-o- (62df8d2)* 
 <br>
 `scope:` Codegen
 <br>
 `features:` Makes logical operators short-circuit (&&, ||)

 ---

 **V 0.19.0** &ensp; <@leonardo-bersellini> &emsp; 19 . 12 . 2026

 `commit:` Assignment of arrays with different dimensions *-o- (37f2521)* 
 <br>
 `scope:` Codegen, Types promotion
 <br>
 `features:` Allow assignment of smaller arrays into bigger arrays

 ---

 **V 0.18.4** &ensp; <@leonardo-bersellini> &emsp; 15 . 12 . 2026

 `commit:` Ignore-exceptions option *-o- (2ed38df)* 
 <br>
 `scope:` CLi Options
 <br>
 `features:` Option that allow the compiler to ignore exceptions

 ---

 **V 0.18.3** &ensp; <@leonardo-bersellini> &emsp; 15 . 12 . 2026

 `commit:` Handle runtime exceptions *-o- (b6c0263)* 
 <br>
 `scope:` All
 <br>
 `features:` Handle exceptions and introduces bsm-exceptions

 ---

 **V 0.18.2** &ensp; <@leonardo-bersellini> &emsp; 14 . 12 . 2026

 `commit:` New warnings *-o- (00500a8)* 
 <br>
 `scope:` Semantics (errors)
 <br>
 `features:` Modify or add errors in the semantic analysis

 ---

 **V 0.18.1** &ensp; <@leonardo-bersellini> &emsp; 13 . 12 . 2026

 `commit:` Types refactor *-o- (e869415)* 
 <br>
 `scope:` Types
 <br>
 `features:` Refactor of the types promotion structure

 ---

 **V 0.18.0** &ensp; <@leonardo-bersellini> &emsp; 10 . 12 . 2026

 `commit:` Fix: array passed as parameters decay to pointers  *-o- (fc0f72b)* 
 <br>
 `scope:` Codegen
 <br>
 `features:` Array passed as function params becomes a pointer to the first element

 ---

 **V 0.17.5** &ensp; <@leonardo-bersellini> &emsp; 10 . 12 . 2026

 `commit:` Refactor: codegen scopestack holds VarInfo *-o- (fc0f72b)* 
 <br>
 `scope:` Codegen
 <br>
 `features:` Refactor of the codegen scopestack 

 ---

 **V 0.17.4** &ensp; <@leonardo-bersellini> &emsp; 09 . 12 . 2026

 `commit:` Semantic analysis fixes *-o- (6538532)* 
 <br>
 `scope:` Semantics
 <br>
 `features:` Different minor fixes

 ---

 **V 0.17.11** &ensp; <@leonardo-bersellini> &emsp; 08 . 12 . 2026

 `commit:` Handle void declarations in parser *-o- (58562c1)* 
 <br>
 `scope:` Parser
 <br>
 `features:` Declaration of void variables logs the correct error

 ---

 **V 0.17.10** &ensp; <@leonardo-bersellini> &emsp; 08 . 12 . 2026

 `commit:` Fix infinite loops in function parsing *-o- (d414445)* 
 <br>
 `scope:` Parser
 <br>
 `features:` Fix in a recovery algorithm producing a loop

 ---

 **V 0.17.9** &ensp; <@leonardo-bersellini> &emsp; 08 . 12 . 2026

 `commit:` Fix name resolution of variables in codegen *-o- (d1414b4)* 
 <br>
 `scope:` Codegen
 <br>
 `features:` correctly resolve the name of a variable

 ---

 **V 0.17.8** &ensp; <@leonardo-bersellini> &emsp; 07 . 12 . 2026

 `commit:` Some smart errors *-o- (402649f)* 
 <br>
 `scope:` Parser, Semantics
 <br>
 `features:` Add warnings that can be helpfull for the user

 ---

 **V 0.17.7** &ensp; <@leonardo-bersellini> &emsp; 07 . 12 . 2026

 `commit:` Fix parser bugs *-o- (7aeba88)* 
 <br>
 `scope:` Parser
 <br>
 `features:` fixed different bugs in parsing logic

 ---

 **V 0.17.2** &ensp; <@leonardo-bersellini> &emsp; 06 . 12 . 2026

 `commit:` Fix make_unique_stmt calls position in parser *-o- (0bdc306)* 
 <br>
 `scope:` Parser
 <br>
 `features:` Position of the logged errors more accurate

 ---

 **V 0.17.1** &ensp; <@leonardo-bersellini> &emsp; 05 . 12 . 2026

 `commit:` Fix crash on function parameters of struct type *-o- (35cda14)* 
 <br>
 `scope:` Parser, Semantics
 <br>
 `features:` Fix for struct type deduction

 ---

 **V 0.17.0** &ensp; <@leonardo-bersellini> &emsp; 05 . 12 . 2026

 `commit:` Struct instantiation *-o- (5703668)* 
 <br>
 `scope:` Parser, Semantics
 <br>
 `features:` Struct objects declaration

 ---

 **V 0.16.5** &ensp; <@leonardo-bersellini> &emsp; 03 . 12 . 2026

 `commit:` Structs type *-o- (8bec4a2)* 
 <br>
 `scope:`  Types, Codegen
 <br>
 `features:` Add a new type for structs

 ---

 **V 0.16.4** &ensp; <@leonardo-bersellini> &emsp; 03 . 12 . 2026

 `commit:` Singletone registry pattern for prototypes *-o- (765a794)* 
 <br>
 `scope:`  Semantics, Utils
 <br>
 `features:` Refactor of the struct table

 ---

 **V 0.16.3** &ensp; <@leonardo-bersellini> &emsp; 03 . 12 . 2026

 `commit:` Structs prototypes analysis *-o- (200ba1f)* 
 <br>
 `scope:`  Semantics, Utils
 <br>
 `features:` Struct table used by the semantic analysis

 ---

 **V 0.16.2** &ensp; <@leonardo-bersellini> &emsp; 02 . 12 . 2026

 `commit:` Structs declaration  *-o- (2d070ae)* 
 <br>
 `scope:`  Core, Parser
 <br>
 `features:` Struct prototypes definition (parser)

 ---

 **V 0.16.1** &ensp; <@leonardo-bersellini> &emsp; 02 . 12 . 2026

 `commit:` Fix render algorithm for diagnostic  *-o- (8b16ed6)* 
 <br>
 `scope:`  Errors
 <br>
 `features:` fix for the renderer algorithm

 ---

 **V 0.16.0** &ensp; <@leonardo-bersellini> &emsp; 01 . 12 . 2026

 `commit:` Error diagnostic *-o- (3e0b896)* 
 <br>
 `scope:`  Errors
 <br>
 `features:` Add a rendered error diagnostic

 ---

 **V 0.15.11** &ensp; <@leonardo-bersellini> &emsp; 01 . 12 . 2026

 `commit:` Extract sourcemanager from preprocessor *-o- (d331072)* 
 <br>
 `scope:`  All, sourcemanager
 <br>
 `features:` Makes the source manager a compiler module

 ---

 **V 0.15.10** &ensp; <@leonardo-bersellini> &emsp; 30 . 11 . 2026

 `commit:` Fix call instructions generation *-o- (70d7746)* 
 <br>
 `scope:`  Codegen
 <br>
 `features:` small fix for callexpr (function calls)

 ---

 **V 0.15.9** &ensp; <@leonardo-bersellini> &emsp; 30 . 11 . 2026

 `commit:` Fix nested namespaces rejected by semantic analyzer *-o- (72ff48a)* 
 <br>
 `scope:`  Semantics
 <br>
 `features:` allows nested namespaces

 ---

 **V 0.15.8** &ensp; <@leonardo-bersellini> &emsp; 29 . 11 . 2026

 `commit:` Fixed llvm bad-ir creation for non-void functions with no terminator  *-o- (f01f623)* 
 <br>
 `scope:`  Codegen
 <br>
 `features:` small fix for function generation

 ---

 **V 0.15.7** &ensp; <@leonardo-bersellini> &emsp; 29 . 11 . 2026

 `commit:` Handle switch stmt in allPathsReturn  *-o- (26fc077)* 
 <br>
 `scope:`  Semantics
 <br>
 `features:` flow control for return consider switch statements

 ---

 **V 0.15.6** &ensp; <@leonardo-bersellini> &emsp; 28 . 11 . 2026

 `commit:` TextPosition for warnings  *-o- (3ec1f4a)* 
 <br>
 `scope:`  Errors
 <br>
 `features:` flow control for return consider switch statements

 ---

 **V 0.15.5** &ensp; <@leonardo-bersellini> &emsp; 28 . 11 . 2026

 `commit:` Various corrections  *-o- (ea3a52e)* 
 <br>
 `scope:`  All
 <br>
 `features:` small corrections such as std::size_t for indexes

 ---

 **V 0.15.4** &ensp; <@leonardo-bersellini> &emsp; 28 . 11 . 2026

 `commit:` Pretty print for command-line  *-o- (d0e1928)* 
 <br>
 `scope:`  Utils, CLI
 <br>
 `features:` pretty print functions for help page of the cli

 ---

 **V 0.15.3** &ensp; <@leonardo-bersellini> &emsp; 02 . 11 . 2026

 `commit:` Added glibc libraries to linux linker  *-o- ()* 
 <br>
 `scope:`  Linker
 <br>
 `features:` stable lld linker with all the glibc needed libraries

 ---

 **V 0.15.2** &ensp; <@leonardo-bersellini> &emsp; 01 . 11 . 2026

 `commit:` Updated linux linker (glibc-based ld.lld) *-o- (563d2ae)* 
 <br>
 `scope:`  Linker
 <br>
 `features:` new lld linker for linux (differently built)

 ---

 **V 0.15.1** &ensp; <@leonardo-bersellini> &emsp; 30 . 10 . 2026

 `commit:` Added libc libraries to linux linker *-o- (8d2a964)* 
 <br>
 `scope:`  Linker
 <br>
 `features:` new libraries structure for the linux linker

 ---

 **V 0.15.0** &ensp; <@leonardo-bersellini> &emsp; 29 . 10 . 2026

 `commit:` Linux os support *-o- (9252239)* 
 <br>
 `scope:`  All
 <br>
 `features:` implemented support for linux os

 ---

 **V 0.14.0** &ensp; <@leonardo-bersellini> &emsp; 27 . 10 . 2026

 `commit:` Built-In input function *-o- (18db82b)* 
 <br>
 `scope:`  All
 <br>
 `features:` implemented a new stmt, that reads the user input from console

 ---

 **V 0.13.3** &ensp; <@leonardo-bersellini> &emsp; 12 . 10 . 2026

 `commit:` Fixed crash on empty file *-o- (6b6873b)* 
 <br>
 `scope:`  driver
 <br>
 `features:` small fix resolving a crash on an empty file as input

 ---

 **V 0.13.2** &ensp; <@leonardo-bersellini> &emsp; 10 . 10 . 2026

 `commit:` Include dirs in preprocessor *-o- (197e846)* 
 <br>
 `scope:`  preprocessor
 <br>
 `features:` added the include directories in the sourcemanager and preprocessor

 ---

 **V 0.13.1** &ensp; <@leonardo-bersellini> &emsp; 07 . 10 . 2026

 `commit:` Pretty-print utility module *-o- (9e84be6)* 
 <br>
 `scope:`  utility
 <br>
 `features:` reorganized the pretty-print logic inside a new utility file

 ---

 **V 0.13.0** &ensp; <@leonardo-bersellini> &emsp; 05 . 10 . 2026

 `commit:` Added Preprocessor *-o- (2ffbfa7)* 
 <br>
 `scope:`  Preprocessor, lexer, driver
 <br>
 `features:` new bismuth component: preprocessor

 ---

 **V 0.12.1** &ensp; <@leonardo-bersellini> &emsp; 03 . 10 . 2026

 `commit:` Refactored lexer structure *-o- (ea57832)* 
 <br>
 `scope:`  lexer
 <br>
 `features:` refactor of the internal lexer structure

 ---

 **V 0.12.0** &ensp; <@leonardo-bersellini> &emsp; 01 . 10 . 2026

 `commit:` Added modulo operator *-o- (b929d0a)* 
 <br>
 `scope:`  Feature
 <br>
 `features:` new operator: %

 ---

 **V 0.11.5** &ensp; <@leonardo-bersellini> &emsp; 27 . 09 . 2026

 `commit:` Fixed stack overflow from repeated allocations *-o- (a17494a)* 
 <br>
 `scope:`  Codegen
 <br>
 `features:` added an hoisting allocation method

 ---

 **V 0.11.4** &ensp; <@leonardo-bersellini> &emsp; 27 . 09 . 2026

 `commit:` Fixed qualified name resolution in identifier parsing *-o- (5e06917)* 
 <br>
 `scope:`  Parser, Codegen
 <br>
 `features:` corrected the qualified names controls in function parsing

 ---

 **V 0.11.3** &ensp; <@leonardo-bersellini> &emsp; 27 . 09 . 2026

 `commit:` Fixed constant variables handling in global scope *-o- (0b775f6)* 
 <br>
 `scope:`  Semantics, Codegen
 <br>
 `features:` reworked the global variables constant values handling

 ---

 **V 0.11.2** &ensp; <@leonardo-bersellini> &emsp; 26 . 09 . 2026

 `commit:` Cleaned Parser code *-o- (050434c)* 
 <br>
 `scope:`  Parser
 <br>
 `features:` reworked the code of parseFactor() in sub-functions

 ---

 **V 0.11.1** &ensp; <@leonardo-bersellini> &emsp; 26 . 09 . 2026

 `commit:` Implemented print for numeric values *-o- (29d6ae5)* 
 <br>
 `scope:`  Print, Codegen, Runtimes
 <br>
 `features:` added support for double and int values in print function

 ---

 **V 0.11.0** &ensp; <@leonardo-bersellini> &emsp; 26 . 09 . 2026

 `commit:` Built-in Print Function  *-o- (ed4bec1)* 
 <br>
 `scope:`  All
 <br>
 `features:` print function that works using bsm runtimes.

 ---

 **V 0.10.2** &ensp; <@leonardo-bersellini> &emsp; 21 . 09 . 2026

 `commit:` Added source position tracking to AST nodes *-o- (0b539ef)* 
 <br>
 `scope:`  Semantics, Parser, AST, ErrorLog
 <br>
 `features:` positions data for every ast node

 ---

 **V 0.10.1** &ensp; <@leonardo-bersellini> &emsp; 20 . 09 . 2026

 `commit:` Extracted Linker from Codegen *-o- (752cd09)* 
 <br>
 `scope:`  Codegen
 <br>
 `features:` extracted the link logic inside a separated header file

 ---

 **V 0.10.0** &ensp; <@leonardo-bersellini> &emsp; 20 . 09 . 2026

 `commit:` Compound Assignment Operators *-o- (793f5ee)* 
 <br>
 `scope:`  All
 <br>
 `features:` added new operators: +=, -=, *=, /=

---

 **V 0.9.4** &ensp; <@leonardo-bersellini> &emsp; 17 . 09 . 2026

 `commit:` Implemented Break and Continue Instructions *-o- (caf5d76)* 
 <br>
 `scope:`  Codegen
 <br>
 `features:` finished continue and break implementeation at codegen level

 ---

 **V 0.9.2** &ensp; <@leonardo-bersellini> &emsp; 14 . 09 . 2026

 `commit:` Made Ansi output conditional *-o- (18530f5)* 
 <br>
 `scope:`  Utility: ansi
 <br>
 `features:` added new --no-ansi option for conditional ansi colors

 ---

 **V 0.9.1** &ensp; <@leonardo-bersellini> &emsp; 14 . 09 . 2026

 `commit:` Refactored Assignment Stmt *-o- (82d7ee1)*
 <br>
 `scope:` All
 <br>
 `features:` refactored AssignStmt to AssignExpr

 ---

 **V 0.9.0** &ensp; <@leonardo-bersellini> &emsp; 13 . 09 . 2026

 `commit:` Qualified Names *-o- (d8a89f0)*
 <br>
 `scope:` All
 <br>
 `features:` implemented qualified names for access to namespaces variables and functions

 ---

 **V 0.8.11** &ensp; <@leonardo-bersellini> &emsp; 13 . 09 . 2026

 `commit:` Build: Switch to static linking *-o- (238432a)*
 <br>
 `scope:` CMake, third-party
 <br>
 `features:` the executable now link statically all the mingw dependencies

 ---

 **V 0.8.10** &ensp; <@leonardo-bersellini> &emsp; 13 . 09 . 2026

 `commit:` Fixed memory bugs *-o- (0c03282)*
 <br>
 `scope:` scopeStack, namespaceTable
 <br>
 `features:` bug fixes that caused crashes at runtime

 ---

 **V 0.8.9** &ensp; <@leonardo-bersellini> &emsp; 12 . 09 . 2026

 `commit:` Namespace Declaration *-o- (a0123b1)*
 <br>
 `scope:` All
 <br>
 `features:` implemented namespaces declaration

 ---

 **V 0.8.8** &ensp; <@leonardo-bersellini> &emsp; 11 . 09 . 2026

 `commit:` Enabled global variables in Codegen *-o- (2c47087)*
 <br>
 `scope:` Codegen, Semantics
 <br>
 `features:` enabled global variables in semantics and codegeneration

 ---

 **V 0.8.7** &ensp; <@leonardo-bersellini> &emsp; 10 . 09 . 2026

 `commit:` Refactored Symbols Structure *-o- (d48573b)*
 <br>
 `scope:` Symbols, Semantics
 <br>
 `features:` refactored symbols structure and tables

 ---

 **V 0.8.6** &ensp; <@leonardo-bersellini> &emsp; 09 . 09 . 2026

 `commit:` Added Integration Test *-o- (65470ce)*
 <br>
 `scope:` Tests
 <br>
 `features:` new tests that run a whole bismuth source code

 ---

 **V 0.8.5** &ensp; <@leonardo-bersellini> &emsp; 07 . 09 . 2026

 `commit:` Stack templates *-o- (baf291b)*
 <br>
 `scope:` Utils, Codegen, Semantics
 <br>
 `features:` refactored stacks inside semanticAnalyzer and Codegen

 ---

 **V 0.8.4** &ensp; <@leonardo-bersellini> &emsp; 06 . 09 . 2026

 `commit:` Removed Strings *-o- (1781c12)*
 <br>
 `scope:` Types, Semantics
 <br>
 `features:` removed strings as a type

 ---
 
 **V 0.8.3**  &ensp; <@leonardo-bersellini> &emsp; 05 . 09 . 2026

 `commit:` Added Changelog *-o- (fb6df77)*
 <br>
 `scope:` All
 <br>
 `features:` implements this changelog to the project

 ---

 **V 0.8.2**  &ensp; <@leonardo-bersellini> &emsp; 05 . 09 . 2026

 `commit:` Tests for Bismuth *-o- (0a0a738)*
 <br>
 `scope:` Tests
 <br>
 `features:` added tests for all bismuth's components.

 ---

 **V 0.8.1**  &ensp; <@leonardo-bersellini> &emsp; 05 . 09 . 2026

 `commit:` Fixed void keyword *-o- (a771412)*
 <br>
 `scope:` Parser, Codegen
 <br>
 `features:` fixed an old bug preventing the void keyword from being used.

 ---

 **V 0.8.0**  &ensp; <@leonardo-bersellini> &emsp; 04 . 09 . 2026

 `commit:` Arrays: indexed access and parameters *-o- (9ba36eb)*
 <br>
 `scope:` Parser, Semantics, Codegen
 <br>
 `features:` finished arrays implementation adding access to a value inside an array.

 ---

 **V 0.7.7**  &ensp; <@leonardo-bersellini> &emsp; 04 . 09 . 2026

 `commit:` Expression-based Assignments *-o- (3283880)*
 <br>
 `scope:` Parser, Semantics, Codegen
 <br>
 `features:` refactored expression. now an expression works on an lvalue and rvalue.

 ---

 **V 0.7.5**  &ensp; <@leonardo-bersellini> &emsp; 02 . 09 . 2026

 `commit:` Refactored type structure *-o- (2b490b2)*
 <br>
 `scope:` Types
 <br>
 `features:` refator of types structure for complex types such as arrays, made implementing a variadic overloaded visitor.

 ---

 **V 0.7.4**  &ensp; <@leonardo-bersellini> &emsp; 01 . 09 . 2026

 `commit:` Arrays and new Primitive Types *-o- (a943c2c)*
 <br>
 `scope:` All
 <br>
 `features:` added first part of static-arrays implementation

 ---

 **V 0.7.2**  &ensp; <@leonardo-bersellini> &emsp; 31 . 08 . 2026

 `commit:` Fixed CliParser bug *-o- (fc596e8)*
 <br>
 `scope:` CLI
 <br>
 `features:` fixed bug inside the cli parser affecting the execution

 ---

 **V 0.7.1**  &ensp; <@leonardo-bersellini> &emsp; 31 . 08 . 2026

 `commit:` Implemented short utility flags *-o- (bba17b1)*
 <br>
 `scope:` Compiler Driver
 <br>
 `features:` added short flags as identifier for utility flags, updated cliparser logic

 ---

 **V 0.7.0**  &ensp; <@leonardo-bersellini> &emsp; 30 . 08 . 2026

 `commit:` Error Recovery *-o- (1ef402d)*
 <br>
 `scope:` Parser
 <br>
 `features:` recovery strategies for errors collected during parser execution

 ---
 
 **V 0.6.0**  &ensp; <@leonardo-bersellini> &emsp; 29 . 08 . 2026

 `commit:` Const keyword *-o- (2504a39)*
 <br>
 `scope:` All
 <br>
 `features:` const variables and declarations

 ---
 
 **V 0.5.0**  &ensp; <@leonardo-bersellini> &emsp; 28 . 08 . 2026

 `commit:` Switch Instruction *-o- (3de8bca)*
 <br>
 `scope:` All
 <br>
 `features:` added a new instrcution for bismuth language: switch

 ---
 
 **V 0.4.3**  &ensp; <@leonardo-bersellini> &emsp; 26 . 08 . 2026

 `commit:` Added new option: no generation *-o- (6ba99e0)*
 <br>
 `scope:` CLI
 <br>
 `features:` new flag: --no-generation

 ---
 
 **V 0.4.2**  &ensp; <@leonardo-bersellini> &emsp; 26 . 08 . 2026

 `commit:` Semantics: organized analyzer structure *-o- (0475a32)*
 <br>
 `scope:` Semantics
 <br>
 `features:` reworked function code structure for clarity

 ---
 
 **V 0.4.1**  &ensp; <@leonardo-bersellini> &emsp; 25 . 08 . 2026

 `commit:` Fixed codegen bugs *-o- (3f12f19)*
 <br>
 `scope:` Codegen
 <br>
 `features:` minor bugs fixed

 ---
 
 **V 0.4.0**  &ensp; <@leonardo-bersellini> &emsp; 25 . 08 . 2026

 `commit:` Codegen: scoped symbol table *-o- (8823719)*
 <br>
 `scope:` Codegen
 <br>
 `features:` added a symbol table for correct generation of shadowed variables

 ---

 **V 0.3.1**  &ensp; <@leonardo-bersellini> &emsp; 25 . 08 . 2026

 `commit:` Implemented top-level statements control *-o- (f685aaa)*
 <br>
 `scope:` Semantics
 <br>
 `features:` added top-level rules 

 ---

 **V 0.3.0**  &ensp; <@leonardo-bersellini> &emsp; 24 . 08 . 2026

 `commit:` Ansi console and messages *-o- (6d0d178)*
 <br>
 `scope:` Utils
 <br>
 `features:` compilation messages written using ansi colors

 ---

 **V 0.2.4**  &ensp; <@leonardo-bersellini> &emsp; 21 . 08 . 2026

 `commit:` Fixed codegen bug: linker include path *-o- (e60013a)*
 <br>
 `scope:` Codegen
 <br>
 `features:` updated arguments passed to lld-link execution 
 
 ---

 **V 0.2.3**  &ensp; <@leonardo-bersellini> &emsp; 20 . 08 . 2026

 `commit:` Fixed Lexer bug: ignored newline code *-o- (4828172)*
 <br>
 `scope:` Lexer
 <br>
 `features:` fixed lexer bug, the lexer was ingoring the \n sequence 
 
 ---

 **V 0.2.2**  &ensp; <@leonardo-bersellini> &emsp; 20 . 08 . 2026

 `commit:` Bug Fixes *-o- (52ae3d4)*
 <br>
 `scope:` All
 <br>
 `features:` fixed minor bugs
 
 ---

 **V 0.2.0**  &ensp; <@leonardo-bersellini> &emsp; 20 . 08 . 2026

 `commit:` refactor: migrate from Qt to standard C++ *-o- (84dff47)*
 <br>
 `scope:` All
 <br>
 `features:` all the code is written using std c++
 
 ---

 **V 0.1.0**  &ensp; <@leonardo-bersellini> &emsp; 20 . 07 . 2026
 
 `commit:`   Linker *-o- (09a75da)*
 <br>
 `scope:`    Codegen
 <br>
 `features:` implemented a linker for executable files generation