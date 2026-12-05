import argparse
import os
import jinja2
import XmlDBParser

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, '..', '..'))

def main():
    arg_parser = argparse.ArgumentParser(description = 'StoredProcedure Generator')
    arg_parser.add_argument('--path', type=str, default=os.path.join(ROOT_DIR, 'GameServer', 'Account.xml'), help='Xml Path')
    arg_parser.add_argument('--output', type=str, default=os.path.join(ROOT_DIR, 'GameServer', 'GenProcedures.h'), help='Output File')
    args = arg_parser.parse_args()

    if args.path == None or args.output == None:
        print('[Error] --path --output required')
        return

    parser = XmlDBParser.XmlDBParser()
    parser.parse_xml(args.path)

    file_loader = jinja2.FileSystemLoader(os.path.join(SCRIPT_DIR, 'Templates'))   # works from any cwd
    env = jinja2.Environment(loader=file_loader)
    template = env.get_template('GenProcedures.h')

    output = template.render(procs=parser.procedures)
    f = open(args.output, 'w+')
    f.write(output)
    f.close()

    print(output)

if __name__ == '__main__':
    main()