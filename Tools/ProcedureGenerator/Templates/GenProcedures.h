#pragma once
#include "Types.h"
#include <windows.h>
#include "DBBind.h"
#include <algorithm>
#include <cwchar>
#include <string_view>

{%- macro gen_procedures() -%} {% include 'Procedure.h' %} {% endmacro %}

/*------------------------------------------------------------
    F<ProcName> : ONE struct per procedure (params + result columns)
     - spInsertAccount -> FInsertAccount, spGetAccount -> FGetAccount
     - params bound with In_Row, result columns with Out_Row
     - result (out) members are marked OUT
     - param / result column with the same name share one member
     - string / datetime members have Set<Column> / Get<Column>
     - datetime to string : ToString(row.GetCreateDate(), L"%Y-%m-%d") (DBBind.h)
-------------------------------------------------------------*/
namespace SP
{
    {%- for proc in procs if proc.row %}
    class {{proc.name}};
    {%- endfor %}
}
{% for proc in procs if proc.row%}
struct {{proc.row}}
{
    using SPType = SP::{{proc.name}};
{%- for field in proc.fields %}
  {%- if field.type == 'nvarchar' %}
    // truncated to fit the buffer, always null terminated
    void Set{{field.pascal}}(std::wstring_view sv)
    {
        const size_t len = (std::min)(sv.size(), _countof({{field.name}}) - 1);
        ::wmemcpy({{field.name}}, sv.data(), len);
        {{field.name}}[len] = L'\0';
    }
    const WCHAR* Get{{field.pascal}}() const { return {{field.name}}; }
  {%- elif field.type == 'TIMESTAMP_STRUCT' %}
    void Set{{field.pascal}}(const TIMESTAMP_STRUCT& v) { {{field.name}} = v; }
    void Set{{field.pascal}}(const SYSTEMTIME& st)
    {
        {{field.name}}.year = static_cast<SQLSMALLINT>(st.wYear);
        {{field.name}}.month = st.wMonth;
        {{field.name}}.day = st.wDay;
        {{field.name}}.hour = st.wHour;
        {{field.name}}.minute = st.wMinute;
        {{field.name}}.second = st.wSecond;
        {{field.name}}.fraction = static_cast<SQLUINTEGER>(st.wMilliseconds) * 1000000;   // ns
    }
    const TIMESTAMP_STRUCT& Get{{field.pascal}}() const { return {{field.name}}; }
    void Get{{field.pascal}}(OUT SYSTEMTIME& st) const
    {
        st = {};
        st.wYear = static_cast<WORD>({{field.name}}.year);
        st.wMonth = {{field.name}}.month;
        st.wDay = {{field.name}}.day;
        st.wHour = {{field.name}}.hour;
        st.wMinute = {{field.name}}.minute;
        st.wSecond = {{field.name}}.second;
        st.wMilliseconds = static_cast<WORD>({{field.name}}.fraction / 1000000);
    }
  {%- endif %}
{%- endfor %}

{%- for field in proc.fields %}
    {% if field.is_out %}OUT {% endif %}{{field.decl}}
{%- endfor %}
};
{% endfor %}


namespace SP
{
    {{gen_procedures() | indent}}
};