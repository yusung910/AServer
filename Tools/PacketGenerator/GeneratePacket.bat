protoc.exe -I=./ --cpp_out=../../Common/SCCommon/ ../../Common/SCCommon/Enum.proto
protoc.exe -I=./ --cpp_out=../../Common/SCCommon/ ../../Common/SCCommon/Struct.proto
protoc.exe -I=./ --cpp_out=../../Common/SCCommon/ ../../Common/SCCommon/Protocol.proto

GenPackets.exe --path=../../Common/SCCommon/Protocol.proto --output=ClientPacketHandler --recv=ACK --send=REQ
GenPackets.exe --path=../../Common/SCCommon/Protocol.proto --output=ServerPacketHandler --recv=REQ --send=ACK


IF ERRORLEVEL 1 PAUSE

MOVE /Y PacketHandler.h "../../Common/SCCommon/"

PAUSE