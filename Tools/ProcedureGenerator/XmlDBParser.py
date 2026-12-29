import re
import xml.etree.ElementTree as ET

class XmlDBParser:
    def __init__(self):
        self.tables = {}
        self.procedures = []
        self.proc_names = set()     # shared by every xml (all go into namespace SP)

    # can be called once per xml (DB), procedures are accumulated
    def parse_xml(self, path):
        self.tables = {}            # tables belong to one DB
        tree = ET.parse(path)
        root = tree.getroot()
        for child in root:
            if child.tag == 'Table':
                 self.tables[child.attrib['name']] = Table(child)
        for child in root:
            if child.tag == 'Procedure':
                proc = Procedure(child, self.tables)
                if proc.name in self.proc_names:
                    raise Exception('[%s] duplicate procedure name: %s' % (child.attrib['name'], path))
                self.proc_names.add(proc.name)
                self.procedures.append(proc)

class Table:
    def __init__(self, node):
        self.name = node.attrib['name']
        self.columns = {}       # column name -> binding type (int32, nvarchar ...)
        self.sql_types = {}     # column name -> sql type as written (varchar(255) ...)
        for child in node:
            if child.tag == 'Column':
                column = child.attrib['name']
                self.columns[column] = ReplaceType(child.attrib['type'])
                self.sql_types[column] = child.attrib['type']

# ------------------------------------------------------------------
#  Field : one member of struct F<ProcName>
#   naming : m_ + type prefix + ColumnName
#     int32 m_i / int64 m_i64 / bool m_b / TIMESTAMP_STRUCT m_c
#     (n)varchar(N) -> WCHAR m_sz[N+1] / varbinary(N) -> BYTE m_arr[N]
#   nvarchar / TIMESTAMP_STRUCT also get Set<Column> / Get<Column>
# ------------------------------------------------------------------

STRING_MAX_LEN = 4000
BINARY_MAX_LEN = 8000

class Field:
    def __init__(self, column, sql_type):
        self.column = column
        self.is_in = False      # bound as procedure param (In_Row)
        self.is_out = False     # bound as result column (Out_Row) -> marked OUT
        self.type = ReplaceType(sql_type)
        pascal = column[0].upper() + column[1:]
        self.pascal = pascal

        if self.type == 'nvarchar':
            self.name = 'm_sz' + pascal
            self.decl = 'WCHAR %s[%d] = {};' % (self.name, TypeLength(sql_type, STRING_MAX_LEN) + 1)
        elif self.type == 'varbinary':
            self.name = 'm_arr' + pascal
            self.decl = 'BYTE %s[%d] = {};' % (self.name, TypeLength(sql_type, BINARY_MAX_LEN))
        else:
            prefix = { 'int32' : 'm_i', 'int64' : 'm_i64', 'bool' : 'm_b', "float" : "m_f", 'TIMESTAMP_STRUCT' : 'm_c' }.get(self.type, 'm_')
            self.name = prefix + pascal
            init = '{}' if self.type == 'TIMESTAMP_STRUCT' else ('false' if self.type == 'bool' else '0')
            self.decl = '%s %s = %s;' % (self.type, self.name, init)

def TypeLength(sql_type, max_len):
    match = re.search(r'\(\s*(\d+|max)\s*\)', sql_type, re.I)
    if match is None or match.group(1).lower() == 'max':
        return max_len
    return int(match.group(1))

class Procedure:
    def __init__(self, node, tables):
        name = node.attrib['name']
        if name.startswith('sp'):
            self.name = name[2:]
        else:
            self.name = name
        self.params = []
        self.columns = []
        for child in node:
            if child.tag == 'Param':
                self.params.append(Param(child))
            elif child.tag == 'Body':
                self.columns, _ = ParseColumns(child, tables, name)
        self.questions = MakeQuestions(self.params)

        # F<Name> : ONE struct per procedure (params + result columns)
        #   spInsertAccount -> FInsertAccount / spGetAccount -> FGetAccount
        #   param and result column with the same name share one field
        #   result columns are marked OUT
        #   member order : in-only params (param order) -> result columns (SELECT order)
        self.row = None
        self.fields = []
        out_fields = []
        for column in self.columns:
            field = Field(column.name, column.sql_type)
            field.is_out = True
            column.field = field.name
            out_fields.append(field)
        for param in self.params:
            field = next((f for f in out_fields if f.column.lower() == param.name.lower()), None)
            if field is None:
                field = Field(param.name, param.sql_type)
                self.fields.append(field)
            elif field.type != param.type:
                raise Exception('[%s] param / column type mismatch: %s' % (name, param.name))
            field.is_in = True
            param.field = field.name
        self.fields += out_fields
        if len(self.fields) > 0:
            self.row = 'F' + self.name

    def find_field(self, column_name):
        for field in self.fields:
            if field.column.lower() == column_name.lower():
                return field
        return None

class Param:
    def __init__(self, node):
        name = node.attrib['name'].replace('@', '')
        self.name = name[0].upper() + name[1:]
        self.sql_type = node.attrib['type']
        self.type = ReplaceType(self.sql_type)
        self.field = None

class Column:
    def __init__(self, name, type, source=None, sql_type=None):
        self.name = name[0].upper() + name[1:]
        self.type = type
        self.sql_type = sql_type if sql_type is not None else type   # length info for WCHAR[N] / BYTE[N]
        self.source = source if source is not None else name    # column name in the table
        self.field = None

# ------------------------------------------------------------------
#  Result column parsing
#   - only the LAST top-level SELECT (paren depth 0) is the result set
#     (SELECTs inside IF EXISTS(...), sub queries are ignored)
#   - comments / string literals are ignored
#   - [bracket] names, alias.Column, [Db].[dbo].[Table] supported
#   - "expr AS Alias" / "expr Alias" uses Alias as the column name
# ------------------------------------------------------------------

def StripComments(query):
    query = re.sub(r'/\*.*?\*/', ' ', query, flags=re.S)
    query = re.sub(r'--[^\n]*', ' ', query)
    query = re.sub(r"N?'(?:[^']|'')*'", "''", query)
    return query

def TopLevelKeywordPositions(query, keyword):
    positions = []
    depth = 0
    pattern = re.compile(r'\b' + keyword + r'\b', re.I)
    idx = 0
    while idx < len(query):
        ch = query[idx]
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        elif depth == 0:
            match = pattern.match(query, idx)
            if match and (idx == 0 or not (query[idx-1].isalnum() or query[idx-1] in '_@#')):
                positions.append(idx)
                idx = match.end()
                continue
        idx += 1
    return positions

def SplitTopLevel(text, sep=','):
    parts = []
    depth = 0
    current = ''
    for ch in text:
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        if ch == sep and depth == 0:
            parts.append(current)
            current = ''
        else:
            current += ch
    if current.strip():
        parts.append(current)
    return parts

def StripName(name):
    return name.strip().replace('[', '').replace(']', '')

def LastNamePart(name):
    return StripName(name).split('.')[-1]

def ParseColumns(node, tables, proc_name):
    columns = []
    query = StripComments(node.text or '')

    select_positions = TopLevelKeywordPositions(query, 'SELECT')
    if len(select_positions) == 0:
        return columns, None

    select_idx = select_positions[-1]
    rest = query[select_idx + len('SELECT'):]

    from_positions = TopLevelKeywordPositions(rest, 'FROM')
    if len(from_positions) == 0:
        word = rest.strip().split()[0] if rest.strip() else ''
        upper = word.upper()
        alias_match = re.match(r'\s*(?:@@\w+|\w+\s*\(\s*\))\s+AS\s+(\[[^\]]+\]|\w+)', rest, re.I)
        alias = StripName(alias_match.group(1)) if alias_match else None
        if upper.startswith('@@ROWCOUNT'):
            columns.append(Column(alias or 'RowCount', 'int64'))
        elif upper.startswith('@@IDENTITY') or upper.startswith('SCOPE_IDENTITY'):
            columns.append(Column(alias or 'Identity', 'int64'))
        return columns, None

    from_idx = from_positions[0]
    select_list = rest[:from_idx]
    from_words = rest[from_idx + len('FROM'):].strip().split()
    if len(from_words) == 0:
        raise Exception('[%s] FROM without table' % proc_name)

    table_name = LastNamePart(from_words[0])
    table = tables.get(table_name)
    if table is None:
        raise Exception('[%s] unknown table: %s' % (proc_name, table_name))

    select_list = re.sub(r'^\s*(DISTINCT\s+)?(TOP\s*(\(\s*\d+\s*\)|\d+)\s+)?', '', select_list, flags=re.I)

    for item in SplitTopLevel(select_list):
        item = item.strip()
        if item == '':
            continue

        alias_match = re.match(r'^(.*?)\s+(?:AS\s+)?(\[[^\]]+\]|\w+)$', item, re.I | re.S)
        if alias_match:
            expr = alias_match.group(1).strip()
            column_name = StripName(alias_match.group(2))
        else:
            expr = item
            column_name = LastNamePart(item)

        source_name = LastNamePart(expr)
        column_type = table.columns.get(source_name)
        if column_type is None:
            raise Exception('[%s] column type unknown: %s (table %s)' % (proc_name, item, table.name))

        columns.append(Column(column_name, column_type, source_name, table.sql_types[source_name]))

    return columns, table

def MakeQuestions(params):
    questions = ''
    if len(params) != 0:
        questions = '('
        for idx, item in enumerate(params):
            questions += '?'
            if idx != (len(params)-1):
                questions += ','
        questions += ')'
    return questions

def ReplaceType(type):
    lower = type.strip().lower()
    if lower == 'bool' or lower == 'bit':
        return 'bool'
    if lower == 'int':
        return 'int32'
    if lower == 'bigint':
        return 'int64'
    if lower == 'datetime':
        return 'TIMESTAMP_STRUCT'
    if re.match(r'^n?(var)?char\b', lower):
        return 'nvarchar'
    if re.match(r'^varbinary\b', lower):
        return 'varbinary'
    return type
