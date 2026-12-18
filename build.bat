@echo off
rem Build on Windows with MinGW g++ (the compiler that ships with Dev-C++).
rem Make sure g++ is on PATH, e.g.  set PATH=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin;%PATH%
g++ -std=c++11 -Wall -O2 -o minicc.exe src\Lexer.cpp src\Parser.cpp src\main.cpp || goto :error
g++ -std=c++11 -Wall -O2 -o tests\run_tests.exe tests\test_main.cpp src\Lexer.cpp src\Parser.cpp || goto :error
tests\run_tests.exe
echo.
echo Built minicc.exe   Try:  minicc.exe examples\02_valid_program.src
goto :eof
:error
echo Build failed.
exit /b 1
