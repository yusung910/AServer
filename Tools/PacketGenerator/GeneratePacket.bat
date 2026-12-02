@ECHO OFF
REM ------------------------------------------------------------------
REM  Proto compile + PacketHandler generation (no pyinstaller needed)
REM   1) protoc.exe : Common\*.proto -> Common\*.pb.h / *.pb.cc
REM   2) PacketGenerator.py : Client/ServerPacketHandler.h/.cpp
REM      -> DummyClient\, GameServer\ (.cpp keeps existing code)
REM ------------------------------------------------------------------
SETLOCAL

SET SCRIPT_DIR=%~dp0
PUSHD "%SCRIPT_DIR%..\.."
SET ROOT_DIR=%CD%
POPD
SET PROTO_DIR=%ROOT_DIR%\Common
SET PROTOC=%SCRIPT_DIR%protoc.exe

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

REM --- 1) protoc ---
ECHO == protoc ==
PUSHD "%PROTO_DIR%"
"%PROTOC%" -I=. --cpp_out=. Enum.proto Struct.proto Protocol.proto
IF ERRORLEVEL 1 ( POPD & GOTO :ERROR )
POPD

REM --- 2) PacketGenerator.py ---
REM  .h   : always regenerated
REM  .cpp : created if missing, otherwise new handlers appended / removed handlers deleted
ECHO == PacketGenerator.py ==
PUSHD "%SCRIPT_DIR%"
%PYTHON% PacketGenerator.py --path="%PROTO_DIR%\Protocol.proto" --output=ServerPacketHandler --out-dir="%ROOT_DIR%\DummyClient" --recv=SC --send=CS
IF ERRORLEVEL 1 ( POPD & GOTO :ERROR )
%PYTHON% PacketGenerator.py --path="%PROTO_DIR%\Protocol.proto" --output=ClientPacketHandler --out-dir="%ROOT_DIR%\GameServer" --recv=CS --send=SC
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
