NTF_SUFFIX = 'ntf'          # 알림 패킷 접미사 (Ntf / NTF, 대소문자 무시)
NTF_PREFIX = 'SC'           # 접두사 없는 Ntf 의 방향 : Server -> Client

class ProtoParser():
    """
    Protocol.proto 의 message 를 패킷 이름의 접두사(Prefix)로 분류한다.
      - recv_prefix 로 시작 : 이 핸들러가 받는 패킷 (Handle_ 함수 생성)
      - send_prefix 로 시작 : 이 핸들러가 보내는 패킷 (MakeSendBuffer 생성)
      - 접두사가 없어도 Ntf 로 끝나면 : Server -> Client 패킷으로 취급
      - 그 외                : 경고를 출력하고 생성하지 않음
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
        f = open(path, 'r', encoding='latin-1')
        lines = f.readlines()

        for line in lines:
            if line.startswith('message') == False:
                continue

            pkt_name = line.split()[1]
            prefix = self.get_prefix(pkt_name)
            if prefix is None:
                print(f"[PacketGenerator] WARNING - {pkt_name} : '{self.recv_prefix}'/'{self.send_prefix}' 접두사가 없어 생성하지 않습니다")
                continue

            if prefix == self.recv_prefix:
                self.recv_pkt.append(Packet(pkt_name, self.id))
            else:
                self.send_pkt.append(Packet(pkt_name, self.id))

            self.total_pkt.append(Packet(pkt_name, self.id))
            self.id += 1

        f.close()

    def get_prefix(self, pkt_name):
        """패킷 방향을 나타내는 접두사를 반환한다. 패킷이 아니면 None."""
        prefixes = (self.recv_prefix, self.send_prefix)
        for prefix in prefixes:
            if pkt_name.startswith(prefix):
                return prefix
        # Ntf 는 접두사가 없어도 된다
        if pkt_name.lower().endswith(NTF_SUFFIX) and NTF_PREFIX in prefixes:
            return NTF_PREFIX
        return None

class Packet():
    def __init__(self, name, id):
        self.name = name
        self.id = id
