import argparse
import os
import re
import sys
import jinja2
import ProtoParser

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
TEMPLATE_DIR = os.path.join(SCRIPT_DIR, 'Templates')

# 핸들러 함수명 접두어 (enum MessageID 열거자와 이름 충돌 방지)
HANDLER_PREFIX = 'Handle_'

# 'bool Handle_XXX(PacketSessionRef& ...' 형태의 패킷 핸들러 정의/선언을 찾는 패턴
# (INVALID 등 접두어가 없는 함수는 대상이 아니다)
HANDLER_FUNC_PATTERN = re.compile(r'\bbool\s+(' + re.escape(HANDLER_PREFIX) + r'\w+)\s*\(\s*PacketSessionRef\s*&')


def write_file(path, text, newline):
    with open(path, 'w', encoding='utf-8', newline=newline) as f:
        f.write(text)


def detect_newline(text):
    return '\r\n' if '\r\n' in text else '\n'


def generate_header(env, parser, output, out_dir):
    """헤더는 순수 자동 생성물이므로 매번 덮어쓴다."""
    path = os.path.join(out_dir, output + '.h')
    text = env.get_template('PacketHandler.h').render(parser=parser, output=output)
    write_file(path, text, '\r\n')
    print(f'[PacketGenerator] {path} : generated')


def find_definition_end(text, pos):
    """
    pos(함수 시그니처 '(' 이후)부터 탐색해서
      - 선언이면 ';' 다음 위치
      - 정의면 본문의 짝이 맞는 '}' 다음 위치
    를 반환한다. 주석과 문자열/문자 리터럴 안의 괄호는 무시한다.
    """
    i, n, depth = pos, len(text), 0
    while i < n:
        if text.startswith('//', i):
            j = text.find('\n', i)
            i = n if j < 0 else j
            continue
        if text.startswith('/*', i):
            j = text.find('*/', i + 2)
            i = n if j < 0 else j + 2
            continue
        c = text[i]
        if c == '"' or c == "'":
            i += 1
            while i < n and text[i] != c:
                i += 2 if text[i] == '\\' else 1
            i += 1
            continue
        if c == ';' and depth == 0:
            return i + 1
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return None


def remove_definition(text, match, newline):
    """match 위치의 핸들러 함수(선언/정의)를 앞쪽 빈 줄 하나와 함께 제거한다."""
    end = find_definition_end(text, match.end())
    if end is None:
        return None

    start = text.rfind('\n', 0, match.start()) + 1      # 시그니처 줄 시작
    line_end = text.find('\n', end)                     # 닫는 '}' 줄 끝까지
    end = len(text) if line_end < 0 else line_end + 1
    if text[:start].endswith(newline + newline):        # 함수 사이 빈 줄 정리
        start -= len(newline)
    return text[:start] + text[end:]


def generate_cpp(env, parser, output, out_dir):
    """
    cpp 는 사용자가 핸들러 구현을 작성하는 파일이므로 통째로 덮어쓰지 않는다.
      - 파일이 없으면             : 전체 생성
      - proto 에 새 패킷이 있으면  : 해당 핸들러만 파일 끝에 추가
      - proto 에서 사라진 패킷     : 해당 Handle_ 함수를 본문까지 삭제
        (이름이 바뀐 패킷은 삭제 + 추가로 처리된다)
    """
    path = os.path.join(out_dir, output + '.cpp')
    func_template = env.get_template('PacketHandlerFunc.cpp')

    if not os.path.exists(path):
        handlers = ''.join(func_template.render(pkt=pkt) for pkt in parser.recv_pkt)
        text = env.get_template('PacketHandler.cpp').render(output=output, handlers=handlers)
        write_file(path, text, '\r\n')
        print(f'[PacketGenerator] {path} : generated ({len(parser.recv_pkt)} handlers)')
        return

    # 기존 파일의 인코딩(UTF-8 / CP949 등)을 그대로 유지하기 위해 latin-1 로 읽고 쓴다.
    # (latin-1 은 바이트 <-> 문자가 1:1 이라 원본 바이트가 변하지 않는다)
    with open(path, 'rb') as f:
        text = f.read().decode('latin-1')
    original = text
    newline = detect_newline(text)

    recv_names = {HANDLER_PREFIX + pkt.name for pkt in parser.recv_pkt}

    # 1) proto 에서 사라진 패킷 핸들러 삭제 (뒤에서부터 지워야 위치가 안 밀린다)
    removed = []
    for m in reversed(list(HANDLER_FUNC_PATTERN.finditer(text))):
        name = m.group(1)
        if name in recv_names:
            continue
        result = remove_definition(text, m, newline)
        if result is None:
            print(f'[PacketGenerator] {path} : WARNING - {name} 의 끝을 찾지 못해 삭제하지 못했습니다')
            continue
        text = result
        removed.append(name)

    # 2) 새 패킷 핸들러 추가
    existing = set(HANDLER_FUNC_PATTERN.findall(text))
    new_pkts = [pkt for pkt in parser.recv_pkt if HANDLER_PREFIX + pkt.name not in existing]
    if new_pkts:
        appended = ''.join(func_template.render(pkt=pkt) for pkt in new_pkts)
        appended = appended.replace('\r\n', '\n').replace('\n', newline)
        if text and not text.endswith('\n'):
            appended = newline + appended
        text += appended

    if text == original:
        print(f'[PacketGenerator] {path} : up to date')
        return

    with open(path, 'wb') as f:
        f.write(text.encode('latin-1'))

    for name in reversed(removed):
        print(f'[PacketGenerator] {path} : removed {name}')
    for pkt in new_pkts:
        print(f'[PacketGenerator] {path} : added {HANDLER_PREFIX}{pkt.name}')


def main():

    arg_parser = argparse.ArgumentParser(description='PacketGenerator')
    arg_parser.add_argument('--path', type=str, default=os.path.join(SCRIPT_DIR, '..', '..', 'Common', 'Protocol.proto'), help='Proto Path')
    arg_parser.add_argument('--output', type=str, default='TestPacketHandler', help='Output File')
    arg_parser.add_argument('--out-dir', type=str, default='.', help='Output Directory')
    # 패킷 방향은 이름의 접두사로 판단한다. (C: Client, S: Server)
    #   CS : Client -> Server   /   SC : Server -> Client
    arg_parser.add_argument('--recv', type=str, default='CS', help='recv packet prefix (server: CS, client: SC)')
    arg_parser.add_argument('--send', type=str, default='SC', help='send packet prefix (server: SC, client: CS)')
    args = arg_parser.parse_args()

    parser = ProtoParser.ProtoParser(1000, args.recv, args.send)
    parser.parse_proto(args.path)

    # 안전장치: recv 패킷이 하나도 없으면 접두사(--recv/--send) 설정 오류일 가능성이 높다.
    # 이 상태로 진행하면 cpp 의 핸들러가 전부 삭제되므로 중단한다.
    if not parser.recv_pkt:
        print(f'[PacketGenerator] ERROR - {args.path} 에서 \'{args.recv}\' 로 시작하는 recv 패킷을 찾지 못했습니다.')
        print(f'[PacketGenerator]         --recv/--send 접두사(대소문자 구분)를 확인하세요. 파일은 변경하지 않았습니다.')
        sys.exit(1)

    env = jinja2.Environment(loader=jinja2.FileSystemLoader(TEMPLATE_DIR), keep_trailing_newline=True)

    os.makedirs(args.out_dir, exist_ok=True)
    generate_header(env, parser, args.output, args.out_dir)
    generate_cpp(env, parser, args.output, args.out_dir)

    return


if __name__ == '__main__':
    main()
