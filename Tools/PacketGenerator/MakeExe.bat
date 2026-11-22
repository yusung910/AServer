pushd %~dp0
pyinstaller --onefile PacketGenerator.py --add-data "Templates;Templates" --hidden-import ProtoParser

IF ERRORLEVEL 1 PAUSE

MOVE .\dist\PacketGenerator.exe .\GenPackets.exe
@RD /S /Q .\build
@RD /S /Q .\dist
DEL /S /F /Q .\PacketGenerator.spec