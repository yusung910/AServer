#include "pch.h"
#include "DBModel.h"
using namespace DBModel;
#include <regex>

/*-------------
	Column
--------------*/

String Column::CreateText()
{
	return DBModel::Helpers::Format(
		L"[%s] %s %s %s",
		m_strName.c_str(),
		m_strTypeText.c_str(),
		m_bNullable ? L"NULL" : L"NOT NULL",
		m_bIdentity ? DBModel::Helpers::Format(L"IDENTITY(%d, %d)", m_i64SeedValue, m_i64IncrementValue).c_str() : L"");
}

/*-----------
	Index
------------*/

String Index::GetUniqueName()
{
	String strRet;

	strRet += m_bPrimaryKey ? L"PK " : L" ";
	strRet += m_bUniqueConstraint ? L"UK " : L" ";
	strRet += (m_eType == IndexType::Clustered ? L"C " : L"NC ");

	for (const ColumnRef& pColumn : m_vColumns)
	{
		strRet += L"*";
		strRet += pColumn->m_strName;
		strRet += L" ";
	}

	return strRet;
}

String Index::CreateName(const String& strTableName)
{
	String strRet = L"IX_" + strTableName;

	for (const ColumnRef& pColumn : m_vColumns)
	{
		strRet += L"_";
		strRet += pColumn->m_strName;
	}

	return strRet;
}

String Index::GetTypeText()
{
	return (m_eType == IndexType::Clustered ? L"CLUSTERED" : L"NONCLUSTERED");
}

String Index::GetKeyText()
{
	if (m_bPrimaryKey)
		return L"PRIMARY KEY";

	if (m_bUniqueConstraint)
		return L"UNIQUE";

	return L"";
}

String Index::CreateColumnsText()
{
	String strRet;

	const int32 iSize = static_cast<int32>(m_vColumns.size());
	for (int32 i = 0; i < iSize; i++)
	{
		if (i > 0)
			strRet += L", ";

		strRet += DBModel::Helpers::Format(L"[%s]", m_vColumns[i]->m_strName.c_str());
	}

	return strRet;
}

bool Index::DependsOn(const String& strColumnName)
{
	auto itFind = std::find_if(m_vColumns.begin(), m_vColumns.end(),
		[&](const ColumnRef& pColumn) { return pColumn->m_strName == strColumnName; });

	return itFind != m_vColumns.end();
}

/*-----------
	Table
------------*/

ColumnRef Table::FindColumn(const String& strColumnName)
{
	auto itFind = std::find_if(m_vColumns.begin(), m_vColumns.end(),
		[&](const ColumnRef& pColumn) { return pColumn->m_strName == strColumnName; });

	if (itFind != m_vColumns.end())
		return *itFind;

	return nullptr;
}

/*----------------
	Procedures
-----------------*/

String Procedure::GenerateCreateQuery()
{
	const WCHAR* szQuery = L"CREATE PROCEDURE [dbo].[%s] %s AS BEGIN %s END";

	String strParam = GenerateParamString();
	return DBModel::Helpers::Format(szQuery, m_strName.c_str(), strParam.c_str(), m_strBody.c_str());
}

String Procedure::GenerateAlterQuery()
{
	const WCHAR* szQuery = L"ALTER PROCEDURE [dbo].[%s] %s AS	BEGIN %s END";

	String strParam = GenerateParamString();
	return DBModel::Helpers::Format(szQuery, m_strName.c_str(), strParam.c_str(), m_strBody.c_str());
}

String Procedure::GenerateParamString()
{
	String strRet;

	const int32 iSize = static_cast<int32>(m_vParameters.size());
	for (int32 i = 0; i < iSize; i++)
	{
		if (i < iSize - 1)
			strRet += DBModel::Helpers::Format(L"\t%s %s,\n", m_vParameters[i].m_strName.c_str(), m_vParameters[i].m_strType.c_str());
		else
			strRet += DBModel::Helpers::Format(L"\t%s %s", m_vParameters[i].m_strName.c_str(), m_vParameters[i].m_strType.c_str());
	}

	return strRet;
}


/*-------------
	Helpers
--------------*/

String Helpers::Format(const WCHAR* szFormat, ...)
{
	WCHAR szBuffer[4096];

	va_list vaArgs;
	va_start(vaArgs, szFormat);
	::vswprintf_s(szBuffer, 4096, szFormat, vaArgs);
	va_end(vaArgs);

	return String(szBuffer);
}

String Helpers::DataType2String(DataType eType)
{
	switch (eType)
	{
	case DataType::TinyInt:		return L"TinyInt";
	case DataType::SmallInt:	return L"SmallInt";
	case DataType::Int:			return L"Int";
	case DataType::Real:		return L"Real";
	case DataType::DateTime:	return L"DateTime";
	case DataType::Float:		return L"Float";
	case DataType::Bit:			return L"Bit";
	case DataType::Numeric:		return L"Numeric";
	case DataType::BigInt:		return L"BigInt";
	case DataType::VarBinary:	return L"VarBinary";
	case DataType::Varchar:		return L"Varchar";
	case DataType::Binary:		return L"Binary";
	case DataType::NVarChar:	return L"NVarChar";
	default:					return L"None";
	}
}

String Helpers::RemoveWhiteSpace(const String& strSrc)
{
	String strRet = strSrc;

	strRet.erase(
		std::remove_if(strRet.begin(), strRet.end(), [=](WCHAR chValue) { return ::iswspace(chValue); }),
		strRet.end());

	return strRet;
}

DataType Helpers::String2DataType(const WCHAR* szSrc, OUT int32& iMaxLen)
{
	std::wregex cRegex(L"([a-z]+)(\\((max|\\d+)\\))?");
	std::wcmatch cMatch;

	if (std::regex_match(szSrc, OUT cMatch, cRegex) == false)
		return DataType::None;

	if (cMatch[3].matched)
		iMaxLen = ::_wcsicmp(cMatch[3].str().c_str(), L"max") == 0 ? -1 : _wtoi(cMatch[3].str().c_str());
	else
		iMaxLen = 0;

	if (::_wcsicmp(cMatch[1].str().c_str(), L"TinyInt") == 0) return DataType::TinyInt;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"SmallInt") == 0) return DataType::SmallInt;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"Int") == 0) return DataType::Int;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"Real") == 0) return DataType::Real;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"DateTime") == 0) return DataType::DateTime;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"Float") == 0) return DataType::Float;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"Bit") == 0) return DataType::Bit;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"Numeric") == 0) return DataType::Numeric;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"BigInt") == 0) return DataType::BigInt;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"VarBinary") == 0) return DataType::VarBinary;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"Varchar") == 0) return DataType::Varchar;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"Binary") == 0) return DataType::Binary;
	if (::_wcsicmp(cMatch[1].str().c_str(), L"NVarChar") == 0) return DataType::NVarChar;

	return DataType::None;
}