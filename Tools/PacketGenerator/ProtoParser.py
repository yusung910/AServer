class ProtoParser():
    def __init__(self, start_id, recv_suffix, send_suffix):
        self.recv_pkt = [] # List of received packets
        self.send_pkt = [] # List of sent packets
        self.total_pkt = [] # List of all packets
        self.start_id = start_id
        self.id = start_id
        self.recv_suffix = recv_suffix
        self.send_suffix = send_suffix

    def parse_proto(self, path):
        f = open(path, 'r')
        lines = f.readlines()

        for line in lines:
            if line.startswith('message') == False:
                continue
            
            pkt_name = line.split()[1]
            if pkt_name.endswith(self.recv_suffix):
                self.recv_pkt.append(Packet(pkt_name, self.id))
            elif pkt_name.endswith(self.send_suffix):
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