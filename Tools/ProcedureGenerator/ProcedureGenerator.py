import argparse
import os
import sys
import jinja2
import XmlDBParser

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.normpath(os.path.join(SCRIPT_DIR, '..', '..'))

# folder -> every *.xml in it (sorted by name, so the output order is stable)
def collect_xmls(paths):
    xmls = []
    for path in paths:
        if os.path.isdir(path):
            names = sorted(n for n in os.listdir(path) if n.lower().endswith('.xml'))
            xmls += [os.path.join(path, n) for n in names]
        else:
            xmls.append(path)
    return xmls

def main():
    arg_parser = argparse.ArgumentParser(description = 'StoredProcedure Generator')
    arg_parser.add_argument('--path', type=str, nargs='+', default=[os.path.join(ROOT_DIR, 'GameServer', 'DBSchema')], help='Xml file or folder (one or more)')
    arg_parser.add_argument('--output', type=str, default=os.path.join(ROOT_DIR, 'GameServer', 'GenProcedures.h'), help='Output File')
    args = arg_parser.parse_args()

    if args.path == None or args.output == None:
        print('[Error] --path --output required')
        return

    parser = XmlDBParser.XmlDBParser()
    xmls = collect_xmls(args.path)
    if len(xmls) == 0:          # do not overwrite the header with an empty one
        sys.exit('[Error] no xml found: %s' % ', '.join(args.path))
    for path in xmls:           # one xml per DB, all merged into one header
        print('  ' + path, file=sys.stderr)
        parser.parse_xml(path)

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