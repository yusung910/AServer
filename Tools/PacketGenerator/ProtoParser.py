class ProtoParser():
    """
    Protocol.proto 의 message 를 패킷 이름의 접두사(Prefix)로 분류한다.
      - recv_prefix 로 시작 : 이 핸들러가 받는 패킷 (Handle_ 함수 생성)
      - send_prefix 로 시작 : 이 핸들러가 보내는 패킷 (MakeSendBuffer 생성)
    예) 서버 : recv=CS, send=SC  /  클라이언트 : recv=SC, send=CS
    """
    def __init__(self, start_id, recv_prefix, send_prefix):
        self.recv_pkt = [] # List of received packets
        self.send_pkt = [] # List of sent packets
        self.total_pkt = [] # List of all packets
        self.start_id = start_id
        self.id = start_id
        self.recv_prefix = recv_prefix
        self.send_prefix = send_prefix

    def parse_proto(self, path):
        f = open(path, 'r')
        lines = f.readlines()

        for line in lines:
            if line.startswith('message') == False:
                continue

            pkt_name = line.split()[1]
            if pkt_name.startswith(self.recv_prefix):
                self.recv_pkt.append(Packet(pkt_name, self.id))
            elif pkt_name.startswith(self.send_prefix):
                self.send_pkt.append(Packet(pkt_name, self.id))
            else:
                continue

            self.total_pkt.append(Packet(pkt_name, self.id))
            self.id += 1

        f.close()

class Packet():
    def __init__(self, name, id):
        self.name = name
        self.id = id
