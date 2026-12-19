@ECHO OFF
REM ------------------------------------------------------------------
REM  StoredProcedure binding generation (python script, no exe build needed)
REM   ProcedureGenerator.py : GameServer\DBSchema\*.xml -> GameServer\GenProcedures.h
REM   New DB : just put its xml into GameServer\DBSchema
REM
REM  Usage:
REM   GenerateProcedure.bat                      (DBSchema\*.xml -> GenProcedures.h)
REM   GenerateProcedure.bat <xml or folder> <output>  (custom input / output)
REM ------------------------------------------------------------------
SETLOCAL

SET SCRIPT_DIR=%~dp0
PUSHD "%SCRIPT_DIR%..\.."
SET ROOT_DIR=%CD%
POPD

SET XML_PATH=%ROOT_DIR%\GameServer\DBSchema
IF NOT "%~1"=="" SET XML_PATH=%~f1
IF NOT EXIST "%XML_PATH%" (
    ECHO [ERROR] Xml not found: %XML_PATH%
    GOTO :ERROR
)

SET OUTPUT_PATH=%ROOT_DIR%\GameServer\GenProcedures.h
IF NOT "%~2"=="" SET OUTPUT_PATH=%~f2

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
REM --- jinja2 missing -> install it once (user site) ---
%PYTHON% -c "import jinja2" >NUL 2>&1
IF ERRORLEVEL 1 (
    ECHO == jinja2 not installed, installing ==
    %PYTHON% -m pip install --user jinja2
    %PYTHON% -c "import jinja2" >NUL 2>&1
    IF ERRORLEVEL 1 (
        ECHO [ERROR] jinja2 install failed:  %PYTHON% -m pip install jinja2
        GOTO :ERROR
    )
)

REM --- ProcedureGenerator.py (run the script directly, GenProcs.exe not needed) ---
ECHO == ProcedureGenerator.py ==
ECHO  input  : %XML_PATH%
ECHO  output : %OUTPUT_PATH%
%PYTHON% "%SCRIPT_DIR%ProcedureGenerator.py" --path "%XML_PATH%" --output="%OUTPUT_PATH%" >NUL
IF ERRORLEVEL 1 GOTO :ERROR

ECHO == Done ==
ENDLOCAL
EXIT /B 0

:ERROR
ECHO == Failed ==
PAUSE
ENDLOCAL
EXIT /B 1
