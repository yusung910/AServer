@ECHO OFF
REM ------------------------------------------------------------------
REM  StoredProcedure binding generation (no pyinstaller needed)
REM   ProcedureGenerator.py : GameServer\Account.xml -> GameServer\GenProcedures.h
REM
REM  Usage:
REM   GenerateProcedure.bat                      (Account.xml -> GenProcedures.h)
REM   GenerateProcedure.bat <xml path> <output>  (custom input / output)
REM ------------------------------------------------------------------
SETLOCAL

SET SCRIPT_DIR=%~dp0
PUSHD "%SCRIPT_DIR%..\.."
SET ROOT_DIR=%CD%
POPD

SET XML_PATH=%ROOT_DIR%\GameServer\Account.xml
SET OUTPUT_PATH=%ROOT_DIR%\GameServer\GenProcedures.h
IF NOT "%~1"=="" SET XML_PATH=%~f1
IF NOT "%~2"=="" SET OUTPUT_PATH=%~f2

IF NOT EXIST "%XML_PATH%" (
    ECHO [ERROR] Xml not found: %XML_PATH%
    GOTO :ERROR
)

REM --- find python (python > py) ---
SET PYTHON=
python -c "import sys" >NUL 2>&1 && SET PYTHON=python
IF NOT DEFINED PYTHON (
    py -3 -c "import sys" >NUL 2>&1 && SET PYTHON=py -3
)
IF NOT DEFINED PYTHON (
    ECHO [ERROR] Python not found.
    GOTO :ERROR
)
%PYTHON% -c "import jinja2" >NUL 2>&1
IF ERRORLEVEL 1 (
    ECHO [ERROR] jinja2 not installed:  %PYTHON% -m pip install jinja2
    GOTO :ERROR
)

REM --- ProcedureGenerator.py (Templates folder is relative -> run in script dir) ---
ECHO == ProcedureGenerator.py ==
ECHO  input  : %XML_PATH%
ECHO  output : %OUTPUT_PATH%
PUSHD "%SCRIPT_DIR%"
%PYTHON% ProcedureGenerator.py --path="%XML_PATH%" --output="%OUTPUT_PATH%" >NUL
IF ERRORLEVEL 1 ( POPD & GOTO :ERROR )
POPD

ECHO == Done ==
ENDLOCAL
EXIT /B 0

:ERROR
ECHO == Failed ==
PAUSE
ENDLOCAL
EXIT /B 1
