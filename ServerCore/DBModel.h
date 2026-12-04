#pragma once
#include "Types.h"

NAMESPACE_BEGIN(DBModel)

USING_SHARED_PTR(Column);
USING_SHARED_PTR(Index);
USING_SHARED_PTR(Table);
USING_SHARED_PTR(Procedure);

/*-------------
    DataType
--------------*/

enum class DataType
{
    None = 0,
    TinyInt = 48,
    SmallInt = 52,
    Int = 56,
    Real = 59,
    DateTime = 61,
    Float = 62,
    Bit = 104,
    Numeric = 108,
    BigInt = 127,
    VarBinary = 165,
    Varchar = 167,
    Binary = 173,
    NVarChar = 231,
};

/*-------------
    Column
--------------*/

class Column
{
public:
    String				CreateText();

public:
    String				m_strName;
    int32				m_iColumnId = 0; // DB
    DataType			m_eType = DataType::None;
    String				m_strTypeText;
    int32				m_iMaxLength = 0;
    bool				m_bNullable = false;
    bool				m_bIdentity = false;
    int64				m_i64SeedValue = 0;
    int64				m_i64IncrementValue = 0;
    String				m_strDefault;
    String				m_strDefaultConstraintName; // DB
};

/*-----------
    Index
------------*/

enum class IndexType
{
    Clustered = 1,
    NonClustered = 2
};

class Index
{
public:
    String				GetUniqueName();
    String				CreateName(const String& strTableName);
    String				GetTypeText();
    String				GetKeyText();
    String				CreateColumnsText();
    bool				DependsOn(const String& strColumnName);

public:
    String				m_strName; // DB
    int32				m_iIndexId = 0; // DB
    IndexType			m_eType = IndexType::NonClustered;
    bool				m_bPrimaryKey = false;
    bool				m_bUniqueConstraint = false;
    Vector<ColumnRef>	m_vColumns;
};

/*-----------
    Table
------------*/

class Table
{
public:
    ColumnRef			FindColumn(const String& strColumnName);

public:
    int32				m_iObjectId = 0; // DB
    String				m_strName;
    Vector<ColumnRef>	m_vColumns;
    Vector<IndexRef>	m_vIndexes;
};

/*----------------
    Procedures
-----------------*/

struct Param
{
    String				m_strName;
    String				m_strType;
};

class Procedure
{
public:
    String				GenerateCreateQuery();
    String				GenerateAlterQuery();
    String				GenerateParamString();

public:
    String				m_strName;
    String				m_strFullBody; // DB
    String				m_strBody; // XML
    Vector<Param>		m_vParameters;  // XML
};

/*-------------
    Helpers
--------------*/

class Helpers
{
public:
    static String		Format(const WCHAR* szFormat, ...);
    static String		DataType2String(DataType eType);
    static String		RemoveWhiteSpace(const String& strSrc);
    static DataType		String2DataType(const WCHAR* szSrc, OUT int32& iMaxLen);
};

NAMESPACE_END