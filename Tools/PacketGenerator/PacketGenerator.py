
import argparse
import jinja2
import ProtoParser

def main():

    arg_parser = argparse.ArgumentParser(description='PacketGenerator')
    arg_parser.add_argument('--path', type=str, default='E:\Workspace\AProject\Common\SCCommon\Protocol.proto', help='Proto Path')
    arg_parser.add_argument('--output', type=str, default='TestPacketHandler', help='Output File')
    arg_parser.add_argument('--recv', type=str, default='REQ', help='recv convention')
    arg_parser.add_argument('--send', type=str, default='ACK', help='send convention')
    args = arg_parser.parse_args()
    
    parser = ProtoParser.ProtoParser(1000, args.recv, args.send)
    parser.parse_proto(args.path)

    file_loader = jinja2.FileSystemLoader('Templates')
    env = jinja2.Environment(loader=file_loader)

    template = env.get_template('PacketHandler.h')
    output = template.render(parser = parser, output=args.output)

    f = open(args.output + '.h', 'w+')
    f.write(output)
    f.close()
    print(output)

    template = env.get_template('PacketHandler.cpp')
    output = template.render(parser = parser, output=args.output)
    f = open(args.output + '.cpp', 'w+')
    f.write(output)
    f.close()

    print(output)

    return


if __name__ == '__main__':
    main()