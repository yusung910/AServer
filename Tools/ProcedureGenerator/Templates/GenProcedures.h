#pragma once
#include "Types.h"
#include <windows.h>
#include "DBBind.h"

{%- macro gen_procedures() -%} {% include 'Procedure.h' %} {% endmacro %}

/*------------------------------------------------------------
    DBRow : table columns as struct (generated from <Table>)
     - fill the struct and pass it with In_Row / Out_Row
-------------------------------------------------------------*/
namespace DBRow
{
{%- for table in tables %}
    struct {{table.name}}
    {
    {%- for field in table.fields %}
        {{field.decl}}
    {%- endfor %}
    };
{% endfor %}
};

namespace SP
{
	{{gen_procedures() | indent}}
};