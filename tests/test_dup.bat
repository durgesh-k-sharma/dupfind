@echo off
REM dupfind Windows Test Suite
REM Run from the dupfind directory

setlocal enabledelayedexpansion

set DUPFIND=dupfind.exe
set TESTDIR=test_tmp
set PASSED=0
set FAILED=0

echo === dupfind Test Suite (Windows) ===
echo.

REM Cleanup and setup
if exist %TESTDIR% rmdir /s /q %TESTDIR%
mkdir %TESTDIR%

REM Test 1: Help flag
echo Test 1: --help flag
%DUPFIND% --help >nul 2>&1
if %ERRORLEVEL%==0 (
    echo PASS: --help exits successfully
    set /a PASSED+=1
) else (
    echo FAIL: --help should exit with code 0
    set /a FAILED+=1
)

REM Test 2: Version flag
echo Test 2: --version flag
%DUPFIND% --version | findstr "dupfind" >nul 2>&1
if %ERRORLEVEL%==0 (
    echo PASS: --version prints program name
    set /a PASSED+=1
) else (
    echo FAIL: --version should print 'dupfind'
    set /a FAILED+=1
)

REM Test 3: Invalid flag
echo Test 3: Invalid flag handling
%DUPFIND% -z >nul 2>&1
if %ERRORLEVEL%==2 (
    echo PASS: Invalid flag exits with code 2
    set /a PASSED+=1
) else (
    echo FAIL: Invalid flag should exit with code 2 ^(got %ERRORLEVEL%^)
    set /a FAILED+=1
)

REM Test 4: Duplicate detection
echo Test 4: Duplicate detection
echo hello world> %TESTDIR%\file1.txt
echo hello world> %TESTDIR%\file2.txt
echo different> %TESTDIR%\file3.txt

%DUPFIND% %TESTDIR%\file1.txt %TESTDIR%\file2.txt %TESTDIR%\file3.txt > %TESTDIR%\out.txt 2>&1
findstr "file1.txt" %TESTDIR%\out.txt >nul 2>&1
if %ERRORLEVEL%==0 (
    findstr "file2.txt" %TESTDIR%\out.txt >nul 2>&1
    if !ERRORLEVEL!==0 (
        echo PASS: Correctly identified duplicates
        set /a PASSED+=1
    ) else (
        echo FAIL: Should find file2.txt as duplicate
        set /a FAILED+=1
    )
) else (
    echo FAIL: Should find file1.txt as duplicate
    set /a FAILED+=1
)

REM Test 5: Recursive mode
echo Test 5: Recursive mode
mkdir %TESTDIR%\subdir
echo nested content> %TESTDIR%\subdir\nested1.txt
echo nested content> %TESTDIR%\subdir\nested2.txt

%DUPFIND% -r %TESTDIR%\subdir > %TESTDIR%\out.txt 2>&1
findstr "nested1.txt" %TESTDIR%\out.txt >nul 2>&1
if %ERRORLEVEL%==0 (
    echo PASS: Recursive mode finds nested duplicates
    set /a PASSED+=1
) else (
    echo FAIL: Recursive mode should find nested duplicates
    set /a FAILED+=1
)

REM Test 6: No duplicates
echo Test 6: No duplicates case
echo unique1> %TESTDIR%\unique1.txt
echo unique2> %TESTDIR%\unique2.txt

%DUPFIND% %TESTDIR%\unique1.txt %TESTDIR%\unique2.txt > %TESTDIR%\out.txt 2>&1
for %%A in (%TESTDIR%\out.txt) do set SIZE=%%~zA
if %SIZE%==0 (
    echo PASS: No output when no duplicates
    set /a PASSED+=1
) else (
    echo FAIL: Should produce no output when no duplicates
    set /a FAILED+=1
)

REM Test 7: Quiet mode
echo Test 7: Quiet mode
%DUPFIND% -q %TESTDIR%\file1.txt %TESTDIR%\file2.txt > %TESTDIR%\out.txt 2>&1
for %%A in (%TESTDIR%\out.txt) do set SIZE=%%~zA
if %SIZE%==0 (
    echo PASS: Quiet mode produces no output
    set /a PASSED+=1
) else (
    echo FAIL: Quiet mode should produce no output
    set /a FAILED+=1
)

REM Test 8: Size-only mode
echo Test 8: Size-only mode
echo aaaa> %TESTDIR%\size1.txt
echo bbbb> %TESTDIR%\size2.txt

%DUPFIND% -s %TESTDIR%\size1.txt %TESTDIR%\size2.txt > %TESTDIR%\out.txt 2>&1
findstr "size1.txt" %TESTDIR%\out.txt >nul 2>&1
if %ERRORLEVEL%==0 (
    echo PASS: Size-only mode groups by size
    set /a PASSED+=1
) else (
    echo FAIL: Size-only mode should group files with same size
    set /a FAILED+=1
)

REM Test 9: Empty directory
echo Test 9: Empty directory
mkdir %TESTDIR%\empty
%DUPFIND% -r %TESTDIR%\empty > %TESTDIR%\out.txt 2>&1
for %%A in (%TESTDIR%\out.txt) do set SIZE=%%~zA
if %SIZE%==0 (
    echo PASS: Handles empty directory
    set /a PASSED+=1
) else (
    echo FAIL: Empty directory should produce no output
    set /a FAILED+=1
)

REM Test 10: Non-existent file
echo Test 10: Non-existent file handling
%DUPFIND% nonexistent_file.xyz 2>&1 | findstr "cannot" >nul
if %ERRORLEVEL%==0 (
    echo PASS: Warns about non-existent file
    set /a PASSED+=1
) else (
    echo FAIL: Should warn about non-existent file
    set /a FAILED+=1
)

echo.
echo === Results ===
echo Passed: %PASSED%
echo Failed: %FAILED%

REM Cleanup
rmdir /s /q %TESTDIR%

if %FAILED%==0 (
    echo.
    echo All tests passed!
    exit /b 0
) else (
    echo.
    echo Some tests failed.
    exit /b 1
)
