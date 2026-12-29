#include "pch.h"
#include "DBSynchronizer.h"
#include "DBBind.h"
#include "CoreGlobal.h"
#include "XmlParser.h"
#include <regex>

/*---------------------
	StoredProcedures
----------------------*/

namespace SP
{
	const WCHAR* szQueryTablesAndColumns =
		L"	SELECT c.object_id, t.name AS tableName, c.name AS columnName, c.column_id, c.user_type_id, c.max_length,"
		"		c.is_nullable, c.is_identity, CAST(ic.seed_value AS BIGINT) AS seedValue, CAST(ic.increment_value AS BIGINT) AS incValue,"
		"		c.default_object_id, dc.definition as defaultDefinition, dc.name as defaultConstraintName"
		"	FROM sys.columns AS c"
		"	JOIN sys.tables AS t"
		"		ON c.object_id = t.object_id"
		"	LEFT JOIN sys.default_constraints AS dc"
		"		ON c.default_object_id = dc.object_id"
		"	LEFT JOIN sys.identity_columns AS ic"
		"		ON c.object_id = ic.object_id AND c.column_id = ic.column_id"
		"	WHERE t.type = 'U'"
		"	ORDER BY object_id ASC, column_id ASC;";

	class GetDBTables : public DBBind<0, 13>
	{
	public:
		GetDBTables(DBConnection& cDBConnection) : DBBind(cDBConnection, szQueryTablesAndColumns) {}

		void Out_ObjectId(OUT int32& iValue) { BindCol(0, iValue); }
		template<int32 N> void Out_TableName(OUT WCHAR(&szValue)[N]) { BindCol(1, szValue); }
		template<int32 N> void Out_ColumnName(OUT WCHAR(&szValue)[N]) { BindCol(2, szValue); }
		void Out_ColumnId(OUT int32& iValue) { BindCol(3, iValue); }
		void Out_UserType(OUT int32& iValue) { BindCol(4, iValue); }
		void Out_MaxLength(OUT int32& iValue) { BindCol(5, iValue); }
		void Out_IsNullable(OUT bool& bValue) { BindCol(6, bValue); }
		void Out_IsIdentity(OUT bool& bValue) { BindCol(7, bValue); }
		void Out_SeedValue(OUT int64& i64Value) { BindCol(8, i64Value); }
		void Out_IncrementValue(OUT int64& i64Value) { BindCol(9, i64Value); }
		void Out_DefaultObjectId(OUT int32& iValue) { BindCol(10, iValue); }
		template<int32 N> void Out_DefaultDefinition(OUT WCHAR(&szValue)[N]) { BindCol(11, szValue); }
		template<int32 N> void Out_DefaultConstraintName(OUT WCHAR(&szValue)[N]) { BindCol(12, szValue); }
	};

	const WCHAR* szQueryIndexes =
		L"	SELECT i.object_id, i.name as indexName, i.index_id, i.type, i.is_primary_key,"
		"		i.is_unique_constraint, ic.column_id, COL_NAME(ic.object_id, ic.column_id) as columnName"
		"	FROM sys.indexes AS i"
		"	JOIN sys.index_columns AS ic"
		"		ON i.object_id = ic.object_id AND i.index_id = ic.index_id"
		"	WHERE i.type > 0 AND i.object_id IN(SELECT object_id FROM sys.tables WHERE type = 'U')"
		"	ORDER BY i.object_id ASC, i.index_id ASC;";

	class GetDBIndexes : public DBBind<0, 8>
	{
	public:
		GetDBIndexes(DBConnection& cDBConnection) : DBBind(cDBConnection, szQueryIndexes) {}

		void Out_ObjectId(OUT int32& iValue) { BindCol(0, iValue); }
		template<int32 N> void Out_IndexName(OUT WCHAR(&szValue)[N]) { BindCol(1, szValue); }
		void Out_IndexId(OUT int32& iValue) { BindCol(2, iValue); }
		void Out_IndexType(OUT int32& iValue) { BindCol(3, iValue); }
		void Out_IsPrimaryKey(OUT bool& bValue) { BindCol(4, bValue); }
		void Out_IsUniqueConstraint(OUT bool& bValue) { BindCol(5, bValue); }
		void Out_ColumnId(OUT int32& iValue) { BindCol(6, iValue); }
		template<int32 N> void Out_ColumnName(OUT WCHAR(&szValue)[N]) { BindCol(7, szValue); }
	};

	const WCHAR* szQueryStoredProcedures =
		L"	SELECT name, OBJECT_DEFINITION(object_id) AS body FROM sys.procedures;";

	class GetDBStoredProcedures : public DBBind<0, 2>
	{
	public:
		GetDBStoredProcedures(DBConnection& cDBConnection) : DBBind(cDBConnection, szQueryStoredProcedures) {}

		template<int32 N> void Out_Name(OUT WCHAR(&szValue)[N]) { BindCol(0, szValue); }
		void Out_Body(OUT WCHAR* szValue, int32 iLen) { BindCol(1, szValue, iLen); }
	};
}

/*--------------------
	DBSynchronizer
---------------------*/

DBSynchronizer::~DBSynchronizer()
{
}

bool DBSynchronizer::Synchronize(const WCHAR* szPath)
{
	ParseXmlDB(szPath);

	GatherDBTables();
	GatherDBIndexes();
	GatherDBStoredProcedures();

	CompareDBModel();
	ExecuteUpdateQueries();

	return true;
}

void DBSynchronizer::ParseXmlDB(const WCHAR* szPath)
{
	XmlNode cRoot;
	XmlParser cParser;
	ASSERT_CRASH(cParser.ParseFromFile(szPath, OUT cRoot));

	Vector<XmlNode> vTables = cRoot.FindChildren(L"Table");
	for (XmlNode& cTableNode : vTables)
	{
		DBModel::TableRef pTable = MakeShared<DBModel::Table>();
		pTable->m_strName = cTableNode.GetStringAttr(L"name");

		Vector<XmlNode> vColumns = cTableNode.FindChildren(L"Column");
		for (XmlNode& cColumnNode : vColumns)
		{
			DBModel::ColumnRef pColumn = MakeShared<DBModel::Column>();
			pColumn->m_strName = cColumnNode.GetStringAttr(L"name");
			pColumn->m_strTypeText = cColumnNode.GetStringAttr(L"type");
			pColumn->m_eType = DBModel::Helpers::String2DataType(pColumn->m_strTypeText.c_str(), OUT pColumn->m_iMaxLength);
			ASSERT_CRASH(pColumn->m_eType != DBModel::DataType::None);
			pColumn->m_bNullable = !cColumnNode.GetBoolAttr(L"notnull", false);

			const WCHAR* szIdentity = cColumnNode.GetStringAttr(L"identity");
			if (::wcslen(szIdentity) > 0)
			{
				// raw string literal: in a normal literal "\d" becomes "d" (C4129)
				std::wregex cPattern(LR"(\s*(\d+)\s*,\s*(\d+)\s*)");
				std::wcmatch cMatch;
				if (std::regex_match(szIdentity, OUT cMatch, cPattern) == false)
				{
					std::wcout << L"Invalid identity format: " << pTable->m_strName << L"." << pColumn->m_strName
						<< L" = \"" << szIdentity << L"\"" << std::endl;
					CRASH("INVALID_IDENTITY");
				}
				pColumn->m_bIdentity = true;
				pColumn->m_i64SeedValue = _wtoi64(cMatch[1].str().c_str());
				pColumn->m_i64IncrementValue = _wtoi64(cMatch[2].str().c_str());
			}

			pColumn->m_strDefault = cColumnNode.GetStringAttr(L"default");
			pTable->m_vColumns.push_back(pColumn);
		}

		Vector<XmlNode> vIndexes = cTableNode.FindChildren(L"Index");
		for (XmlNode& cIndexNode : vIndexes)
		{
			DBModel::IndexRef pIndex = MakeShared<DBModel::Index>();
			const WCHAR* szType = cIndexNode.GetStringAttr(L"type");
			if (::_wcsicmp(szType, L"clustered") == 0)
				pIndex->m_eType = DBModel::IndexType::Clustered;
			else if (::_wcsicmp(szType, L"nonclustered") == 0)
				pIndex->m_eType = DBModel::IndexType::NonClustered;
			else
				CRASH("Invalid Index Type");

			pIndex->m_bPrimaryKey = cIndexNode.FindChild(L"PrimaryKey").IsValid();
			pIndex->m_bUniqueConstraint = cIndexNode.FindChild(L"UniqueKey").IsValid();

			Vector<XmlNode> vIndexColumns = cIndexNode.FindChildren(L"Column");
			for (XmlNode& cIndexColumnNode : vIndexColumns)
			{
				const WCHAR* szColumnName = cIndexColumnNode.GetStringAttr(L"name");
				DBModel::ColumnRef pColumn = pTable->FindColumn(szColumnName);
				ASSERT_CRASH(pColumn != nullptr);
				pIndex->m_vColumns.push_back(pColumn);
			}

			pTable->m_vIndexes.push_back(pIndex);
		}

		m_vXmlTables.push_back(pTable);
	}

	Vector<XmlNode> vProcedures = cRoot.FindChildren(L"Procedure");
	for (XmlNode& cProcedureNode : vProcedures)
	{
		DBModel::ProcedureRef pProcedure = MakeShared<DBModel::Procedure>();
		pProcedure->m_strName = cProcedureNode.GetStringAttr(L"name");
		pProcedure->m_strBody = cProcedureNode.FindChild(L"Body").GetStringValue();

		Vector<XmlNode> vParams = cProcedureNode.FindChildren(L"Param");
		for (XmlNode& cParamNode : vParams)
		{
			DBModel::Param cParam;
			cParam.m_strName = cParamNode.GetStringAttr(L"name");
			cParam.m_strType = cParamNode.GetStringAttr(L"type");
			pProcedure->m_vParameters.push_back(cParam);
		}

		m_vXmlProcedures.push_back(pProcedure);
	}

	Vector<XmlNode> vRemovedTables = cRoot.FindChildren(L"RemovedTable");
	for (XmlNode& cRemovedTableNode : vRemovedTables)
	{
		m_setXmlRemovedTables.insert(cRemovedTableNode.GetStringAttr(L"name"));
	}
}

bool DBSynchronizer::GatherDBTables()
{
	int32 iObjectId;
	WCHAR szTableName[101] = { 0 };
	WCHAR szColumnName[101] = { 0 };
	int32 iColumnId;
	int32 iUserTypeId;
	int32 iMaxLength;
	bool bIsNullable;
	bool bIsIdentity;
	int64 i64SeedValue;
	int64 i64IncValue;
	int32 iDefaultObjectId;
	WCHAR szDefaultDefinition[101] = { 0 };
	WCHAR szDefaultConstraintName[101] = { 0 };

	SP::GetDBTables cGetDBTables(m_cDBConnection);
	cGetDBTables.Out_ObjectId(OUT iObjectId);
	cGetDBTables.Out_TableName(OUT szTableName);
	cGetDBTables.Out_ColumnName(OUT szColumnName);
	cGetDBTables.Out_ColumnId(OUT iColumnId);
	cGetDBTables.Out_UserType(OUT iUserTypeId);
	cGetDBTables.Out_MaxLength(OUT iMaxLength);
	cGetDBTables.Out_IsNullable(OUT bIsNullable);
	cGetDBTables.Out_IsIdentity(OUT bIsIdentity);
	cGetDBTables.Out_SeedValue(OUT i64SeedValue);
	cGetDBTables.Out_IncrementValue(OUT i64IncValue);
	cGetDBTables.Out_DefaultObjectId(OUT iDefaultObjectId);
	cGetDBTables.Out_DefaultDefinition(OUT szDefaultDefinition);
	cGetDBTables.Out_DefaultConstraintName(OUT szDefaultConstraintName);

	if (cGetDBTables.Execute() == false)
		return false;

	while (cGetDBTables.Fetch())
	{
		DBModel::TableRef pTable;

		auto itTable = std::find_if(m_vDBTables.begin(), m_vDBTables.end(), [=](const DBModel::TableRef& pTable) { return pTable->m_iObjectId == iObjectId; });
		if (itTable == m_vDBTables.end())
		{
			pTable = MakeShared<DBModel::Table>();
			pTable->m_iObjectId = iObjectId;
			pTable->m_strName = szTableName;
			m_vDBTables.push_back(pTable);
		}
		else
		{
			pTable = *itTable;
		}

		DBModel::ColumnRef pColumn = MakeShared<DBModel::Column>();
		{
			pColumn->m_strName = szColumnName;
			pColumn->m_iColumnId = iColumnId;
			pColumn->m_eType = static_cast<DBModel::DataType>(iUserTypeId);
			pColumn->m_strTypeText = DBModel::Helpers::DataType2String(pColumn->m_eType);
			pColumn->m_iMaxLength = (pColumn->m_eType == DBModel::DataType::NVarChar ? iMaxLength / 2 : iMaxLength);
			pColumn->m_bNullable = bIsNullable;
			pColumn->m_bIdentity = bIsIdentity;
			pColumn->m_i64SeedValue = (bIsIdentity ? i64SeedValue : 0);
			pColumn->m_i64IncrementValue = (bIsIdentity ? i64IncValue : 0);

			if (iDefaultObjectId > 0)
			{
				pColumn->m_strDefault = szDefaultDefinition;
				uint64 i64Pos = pColumn->m_strDefault.find_first_not_of('(');
				pColumn->m_strDefault = pColumn->m_strDefault.substr(i64Pos, pColumn->m_strDefault.size() - i64Pos * 2);
				pColumn->m_strDefaultConstraintName = szDefaultConstraintName;
			}
		}

		pTable->m_vColumns.push_back(pColumn);
	}

	return true;
}

bool DBSynchronizer::GatherDBIndexes()
{
	int32 iObjectId;
	WCHAR szIndexName[101] = { 0 };
	int32 iIndexId;
	int32 iIndexType;
	bool bIsPrimaryKey;
	bool bIsUniqueConstraint;
	int32 iColumnId;
	WCHAR szColumnName[101] = { 0 };

	SP::GetDBIndexes cGetDBIndexes(m_cDBConnection);
	cGetDBIndexes.Out_ObjectId(OUT iObjectId);
	cGetDBIndexes.Out_IndexName(OUT szIndexName);
	cGetDBIndexes.Out_IndexId(OUT iIndexId);
	cGetDBIndexes.Out_IndexType(OUT iIndexType);
	cGetDBIndexes.Out_IsPrimaryKey(OUT bIsPrimaryKey);
	cGetDBIndexes.Out_IsUniqueConstraint(OUT bIsUniqueConstraint);
	cGetDBIndexes.Out_ColumnId(OUT iColumnId);
	cGetDBIndexes.Out_ColumnName(OUT szColumnName);

	if (cGetDBIndexes.Execute() == false)
		return false;

	while (cGetDBIndexes.Fetch())
	{
		auto itTable = std::find_if(m_vDBTables.begin(), m_vDBTables.end(), [=](const DBModel::TableRef& pTable) { return pTable->m_iObjectId == iObjectId; });
		ASSERT_CRASH(itTable != m_vDBTables.end());
		Vector<DBModel::IndexRef>& vecIndexes = (*itTable)->m_vIndexes;
		auto itIndex = std::find_if(vecIndexes.begin(), vecIndexes.end(), [iIndexId](DBModel::IndexRef& pIndex) { return pIndex->m_iIndexId == iIndexId; });
		if (itIndex == vecIndexes.end())
		{
			DBModel::IndexRef pIndex = MakeShared<DBModel::Index>();
			{
				pIndex->m_strName = szIndexName;
				pIndex->m_iIndexId = iIndexId;
				pIndex->m_eType = static_cast<DBModel::IndexType>(iIndexType);
				pIndex->m_bPrimaryKey = bIsPrimaryKey;
				pIndex->m_bUniqueConstraint = bIsUniqueConstraint;
			}
			vecIndexes.push_back(pIndex);
			itIndex = vecIndexes.end() - 1;
		}

		// 인덱스가 걸린 column 찾아서 매핑해준다.
		Vector<DBModel::ColumnRef>& vecColumns = (*itTable)->m_vColumns;
		auto itColumn = std::find_if(vecColumns.begin(), vecColumns.end(), [iColumnId](DBModel::ColumnRef& pColumn) { return pColumn->m_iColumnId == iColumnId; });
		ASSERT_CRASH(itColumn != vecColumns.end());
		(*itIndex)->m_vColumns.push_back(*itColumn);
	}

	return true;
}

bool DBSynchronizer::GatherDBStoredProcedures()
{
	WCHAR szName[101] = { 0 };
	Vector<WCHAR> vecBody(PROCEDURE_MAX_LEN);

	SP::GetDBStoredProcedures cGetDBStoredProcedures(m_cDBConnection);
	cGetDBStoredProcedures.Out_Name(OUT szName);
	cGetDBStoredProcedures.Out_Body(OUT & vecBody[0], PROCEDURE_MAX_LEN);

	if (cGetDBStoredProcedures.Execute() == false)
		return false;

	while (cGetDBStoredProcedures.Fetch())
	{
		DBModel::ProcedureRef pProcedure = MakeShared<DBModel::Procedure>();
		{
			pProcedure->m_strName = szName;
			pProcedure->m_strFullBody = String(vecBody.begin(), std::find(vecBody.begin(), vecBody.end(), 0));
		}
		m_vDBProcedures.push_back(pProcedure);
	}

	return true;
}

void DBSynchronizer::CompareDBModel()
{
	// 업데이트 목록 초기화.
	m_setDependentIndexes.clear();
	for (Vector<String>& vecQueries : m_arrUpdateQueries)
		vecQueries.clear();

	// XML에 있는 목록을 우선 갖고 온다.
	Map<String, DBModel::TableRef> mapXmlTable;
	for (DBModel::TableRef& pXmlTable : m_vXmlTables)
		mapXmlTable[pXmlTable->m_strName] = pXmlTable;

	// DB에 실존하는 테이블들을 돌면서 XML에 정의된 테이블들과 비교한다.
	for (DBModel::TableRef& pDBTable : m_vDBTables)
	{
		auto itTable = mapXmlTable.find(pDBTable->m_strName);
		if (itTable != mapXmlTable.end())
		{
			DBModel::TableRef pXmlTable = itTable->second;
			CompareTables(pDBTable, pXmlTable);
			mapXmlTable.erase(itTable);
		}
		else
		{
			if (m_setXmlRemovedTables.find(pDBTable->m_strName) != m_setXmlRemovedTables.end())
			{
				g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Removing Table : [dbo].[%s]\n", pDBTable->m_strName.c_str());
				m_arrUpdateQueries[UpdateStep::DropTable].push_back(DBModel::Helpers::Format(L"DROP TABLE [dbo].[%s]", pDBTable->m_strName.c_str()));
			}
		}
	}

	// 맵에서 제거되지 않은 XML 테이블 정의는 새로 추가.
	for (auto& cPair : mapXmlTable)
	{
		DBModel::TableRef& pXmlTable = cPair.second;

		String strColumns;
		const int32 iSize = static_cast<int32>(pXmlTable->m_vColumns.size());
		for (int32 i = 0; i < iSize; i++)
		{
			if (i != 0)
				strColumns += L",";
			strColumns += L"\n\t";
			strColumns += pXmlTable->m_vColumns[i]->CreateText();
		}

		g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Creating Table : [dbo].[%s]\n", pXmlTable->m_strName.c_str());
		m_arrUpdateQueries[UpdateStep::CreateTable].push_back(DBModel::Helpers::Format(L"CREATE TABLE [dbo].[%s] (%s)", pXmlTable->m_strName.c_str(), strColumns.c_str()));

		for (DBModel::ColumnRef& pXmlColumn : pXmlTable->m_vColumns)
		{
			if (pXmlColumn->m_strDefault.empty())
				continue;

			m_arrUpdateQueries[UpdateStep::DefaultConstraint].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] ADD CONSTRAINT [%s] DEFAULT (%s) FOR [%s]",
				pXmlTable->m_strName.c_str(),
				DBModel::Helpers::Format(L"DF_%s_%s", pXmlTable->m_strName.c_str(), pXmlColumn->m_strName.c_str()).c_str(),
				pXmlColumn->m_strDefault.c_str(),
				pXmlColumn->m_strName.c_str()));
		}

		for (DBModel::IndexRef& pXmlIndex : pXmlTable->m_vIndexes)
		{
			g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Creating Index : [%s] %s %s [%s]\n", pXmlTable->m_strName.c_str(), pXmlIndex->GetKeyText().c_str(), pXmlIndex->GetTypeText().c_str(), pXmlIndex->GetUniqueName().c_str());
			if (pXmlIndex->m_bPrimaryKey || pXmlIndex->m_bUniqueConstraint)
			{
				m_arrUpdateQueries[UpdateStep::CreateIndex].push_back(DBModel::Helpers::Format(
					L"ALTER TABLE [dbo].[%s] ADD CONSTRAINT [%s] %s %s (%s)",
					pXmlTable->m_strName.c_str(),
					pXmlIndex->CreateName(pXmlTable->m_strName).c_str(),
					pXmlIndex->GetKeyText().c_str(),
					pXmlIndex->GetTypeText().c_str(),
					pXmlIndex->CreateColumnsText().c_str()));
			}
			else
			{
				m_arrUpdateQueries[UpdateStep::CreateIndex].push_back(DBModel::Helpers::Format(
					L"CREATE %s INDEX [%s] ON [dbo].[%s] (%s)",
					pXmlIndex->GetTypeText().c_str(),
					pXmlIndex->CreateName(pXmlTable->m_strName).c_str(),
					pXmlTable->m_strName.c_str(),
					pXmlIndex->CreateColumnsText().c_str()));
			}
		}
	}

	CompareStoredProcedures();
}

void DBSynchronizer::ExecuteUpdateQueries()
{
	for (int32 iStep = 0; iStep < UpdateStep::Max; iStep++)
	{
		for (String& strQuery : m_arrUpdateQueries[iStep])
		{
			m_cDBConnection.Unbind();
            if (m_cDBConnection.Execute(strQuery.c_str()) == false)
            {
                g_pConsoleLog->WriteStdOut(Color::RED, L"DB Sync Failed : %s\n", strQuery.c_str());
                CRASH("DB_SYNC_FAILED");
            }
		}
	}
}

void DBSynchronizer::CompareTables(DBModel::TableRef pDBTable, DBModel::TableRef pXmlTable)
{
	// XML에 있는 컬럼 목록을 갖고 온다.
	Map<String, DBModel::ColumnRef> mapXmlColumn;
	for (DBModel::ColumnRef& pXmlColumn : pXmlTable->m_vColumns)
		mapXmlColumn[pXmlColumn->m_strName] = pXmlColumn;

	// DB에 실존하는 테이블 컬럼들을 돌면서 XML에 정의된 컬럼들과 비교한다.
	for (DBModel::ColumnRef& pDBColumn : pDBTable->m_vColumns)
	{
		auto itColumn = mapXmlColumn.find(pDBColumn->m_strName);
		if (itColumn != mapXmlColumn.end())
		{
			DBModel::ColumnRef& pXmlColumn = itColumn->second;
			CompareColumns(pDBTable, pDBColumn, pXmlColumn);
			mapXmlColumn.erase(itColumn);
		}
		else
		{
			g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Dropping Column : [%s].[%s]\n", pDBTable->m_strName.c_str(), pDBColumn->m_strName.c_str());
			if (pDBColumn->m_strDefaultConstraintName.empty() == false)
				m_arrUpdateQueries[UpdateStep::DropColumn].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] DROP CONSTRAINT [%s]", pDBTable->m_strName.c_str(), pDBColumn->m_strDefaultConstraintName.c_str()));

			m_arrUpdateQueries[UpdateStep::DropColumn].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] DROP COLUMN [%s]", pDBTable->m_strName.c_str(), pDBColumn->m_strName.c_str()));
		}
	}

	// 맵에서 제거되지 않은 XML 컬럼 정의는 새로 추가.
	for (auto& cPair : mapXmlColumn)
	{
		DBModel::ColumnRef& pXmlColumn = cPair.second;
		DBModel::Column cNewColumn = *pXmlColumn;
		cNewColumn.m_bNullable = true;

		g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Adding Column : [%s].[%s]\n", pDBTable->m_strName.c_str(), pXmlColumn->m_strName.c_str());
		m_arrUpdateQueries[UpdateStep::AddColumn].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] ADD %s %s",
			pDBTable->m_strName.c_str(), pXmlColumn->m_strName.c_str(), pXmlColumn->m_strTypeText.c_str()));

		if (pXmlColumn->m_bNullable == false && pXmlColumn->m_strDefault.empty() == false)
		{
			m_arrUpdateQueries[UpdateStep::AddColumn].push_back(DBModel::Helpers::Format(L"SET NOCOUNT ON; UPDATE [dbo].[%s] SET [%s] = %s WHERE [%s] IS NULL",
				pDBTable->m_strName.c_str(), pXmlColumn->m_strName.c_str(), pXmlColumn->m_strDefault.c_str(), pXmlColumn->m_strName.c_str()));
		}

		if (pXmlColumn->m_bNullable == false)
		{
			m_arrUpdateQueries[UpdateStep::AddColumn].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] ALTER COLUMN %s",
				pDBTable->m_strName.c_str(), pXmlColumn->CreateText().c_str()));
		}

		if (pXmlColumn->m_strDefault.empty() == false)
		{
			m_arrUpdateQueries[UpdateStep::AddColumn].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] ADD CONSTRAINT [DF_%s_%s] DEFAULT (%s) FOR [%s]",
				pDBTable->m_strName.c_str(), pDBTable->m_strName.c_str(), pXmlColumn->m_strName.c_str(), pXmlColumn->m_strDefault.c_str(), pXmlColumn->m_strName.c_str()));
		}
	}

	// XML에 있는 인덱스 목록을 갖고 온다.
	Map<String, DBModel::IndexRef> mapXmlIndex;
	for (DBModel::IndexRef& pXmlIndex : pXmlTable->m_vIndexes)
		mapXmlIndex[pXmlIndex->GetUniqueName()] = pXmlIndex;

	// DB에 실존하는 테이블 인덱스들을 돌면서 XML에 정의된 인덱스들과 비교한다.
	for (DBModel::IndexRef& pDBIndex : pDBTable->m_vIndexes)
	{
		auto itIndex = mapXmlIndex.find(pDBIndex->GetUniqueName());
		if (itIndex != mapXmlIndex.end() && m_setDependentIndexes.find(pDBIndex->GetUniqueName()) == m_setDependentIndexes.end())
		{
			DBModel::IndexRef pXmlIndex = itIndex->second;
			mapXmlIndex.erase(itIndex);
		}
		else
		{
			g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Dropping Index : [%s] [%s] %s %s\n", pDBTable->m_strName.c_str(), pDBIndex->m_strName.c_str(), pDBIndex->GetKeyText().c_str(), pDBIndex->GetTypeText().c_str());
			if (pDBIndex->m_bPrimaryKey || pDBIndex->m_bUniqueConstraint)
				m_arrUpdateQueries[UpdateStep::DropIndex].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] DROP CONSTRAINT [%s]", pDBTable->m_strName.c_str(), pDBIndex->m_strName.c_str()));
			else
				m_arrUpdateQueries[UpdateStep::DropIndex].push_back(DBModel::Helpers::Format(L"DROP INDEX [%s] ON [dbo].[%s]", pDBIndex->m_strName.c_str(), pDBTable->m_strName.c_str()));
		}
	}

	// 맵에서 제거되지 않은 XML 인덱스 정의는 새로 추가.
	for (auto& cPair : mapXmlIndex)
	{
		DBModel::IndexRef pXmlIndex = cPair.second;
		g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Creating Index : [%s] %s %s [%s]\n", pDBTable->m_strName.c_str(), pXmlIndex->GetKeyText().c_str(), pXmlIndex->GetTypeText().c_str(), pXmlIndex->GetUniqueName().c_str());
		if (pXmlIndex->m_bPrimaryKey || pXmlIndex->m_bUniqueConstraint)
		{
			m_arrUpdateQueries[UpdateStep::CreateIndex].push_back(DBModel::Helpers::Format(L"ALTER TABLE [dbo].[%s] ADD CONSTRAINT [%s] %s %s (%s)",
				pDBTable->m_strName.c_str(), pXmlIndex->CreateName(pDBTable->m_strName).c_str(), pXmlIndex->GetKeyText().c_str(), pXmlIndex->GetTypeText().c_str(), pXmlIndex->CreateColumnsText().c_str()));
		}
		else
		{
			m_arrUpdateQueries[UpdateStep::CreateIndex].push_back(DBModel::Helpers::Format(L"CREATE %s INDEX [%s] ON [dbo].[%s] (%s)",
				pXmlIndex->GetTypeText(), pXmlIndex->CreateName(pDBTable->m_strName).c_str(), pDBTable->m_strName.c_str(), pXmlIndex->CreateColumnsText().c_str()));
		}
	}
}

void DBSynchronizer::CompareColumns(DBModel::TableRef pDBTable, DBModel::ColumnRef pDBColumn, DBModel::ColumnRef pXmlColumn)
{
	uint8 iFlag = 0;

	if (pDBColumn->m_eType != pXmlColumn->m_eType)
		iFlag |= ColumnFlag::Type;
	if (pDBColumn->m_iMaxLength != pXmlColumn->m_iMaxLength && pXmlColumn->m_iMaxLength > 0)
		iFlag |= ColumnFlag::Length;
	if (pDBColumn->m_bNullable != pXmlColumn->m_bNullable)
		iFlag |= ColumnFlag::Nullable;
	if (pDBColumn->m_bIdentity != pXmlColumn->m_bIdentity || (pDBColumn->m_bIdentity && pDBColumn->m_i64IncrementValue != pXmlColumn->m_i64IncrementValue))
		iFlag |= ColumnFlag::Identity;
	if (pDBColumn->m_strDefault != pXmlColumn->m_strDefault)
		iFlag |= ColumnFlag::Default;

	if (iFlag)
	{
		g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Updating Column [%s] : (%s) -> (%s)\n", pDBTable->m_strName.c_str(), pDBColumn->CreateText().c_str(), pXmlColumn->CreateText().c_str());
	}

	// 연관된 인덱스가 있으면 나중에 삭제하기 위해 기록한다.
	if (iFlag & (ColumnFlag::Type | ColumnFlag::Length | ColumnFlag::Nullable))
	{
		for (DBModel::IndexRef& pDBIndex : pDBTable->m_vIndexes)
			if (pDBIndex->DependsOn(pDBColumn->m_strName))
				m_setDependentIndexes.insert(pDBIndex->GetUniqueName());

		iFlag |= ColumnFlag::Default;
	}

	if (iFlag & ColumnFlag::Default)
	{
		if (pDBColumn->m_strDefaultConstraintName.empty() == false)
		{
			m_arrUpdateQueries[UpdateStep::AlterColumn].push_back(DBModel::Helpers::Format(
				L"ALTER TABLE [dbo].[%s] DROP CONSTRAINT [%s]",
				pDBTable->m_strName.c_str(),
				pDBColumn->m_strDefaultConstraintName.c_str()));
		}
	}

	DBModel::Column cNewColumn = *pDBColumn;
	cNewColumn.m_strDefault = L"";
    cNewColumn.m_bIdentity = false;
	cNewColumn.m_eType = pXmlColumn->m_eType;
	cNewColumn.m_iMaxLength = pXmlColumn->m_iMaxLength;
	cNewColumn.m_strTypeText = pXmlColumn->m_strTypeText;
	cNewColumn.m_i64SeedValue = pXmlColumn->m_i64SeedValue;
	cNewColumn.m_i64IncrementValue = pXmlColumn->m_i64IncrementValue;

	if (iFlag & (ColumnFlag::Type | ColumnFlag::Length | ColumnFlag::Identity))
	{
		m_arrUpdateQueries[UpdateStep::AlterColumn].push_back(DBModel::Helpers::Format(
			L"ALTER TABLE [dbo].[%s] ALTER COLUMN %s",
			pDBTable->m_strName.c_str(),
			cNewColumn.CreateText().c_str()));
	}

	cNewColumn.m_bNullable = pXmlColumn->m_bNullable;
	if (iFlag & ColumnFlag::Nullable)
	{
		if (pXmlColumn->m_strDefault.empty() == false)
		{
			m_arrUpdateQueries[UpdateStep::AlterColumn].push_back(DBModel::Helpers::Format(
				L"SET NOCOUNT ON; UPDATE [dbo].[%s] SET [%s] = %s WHERE [%s] IS NULL",
				pDBTable->m_strName.c_str(),
				pXmlColumn->m_strName.c_str(),
				pXmlColumn->m_strName.c_str(),
				pXmlColumn->m_strName.c_str()));
		}

		m_arrUpdateQueries[UpdateStep::AlterColumn].push_back(DBModel::Helpers::Format(
			L"ALTER TABLE [dbo].[%s] ALTER COLUMN %s",
			pDBTable->m_strName.c_str(),
			cNewColumn.CreateText().c_str()));
	}

	if (iFlag & ColumnFlag::Default)
	{
		if (pDBColumn->m_strDefaultConstraintName.empty() == false)
		{
			m_arrUpdateQueries[UpdateStep::AlterColumn].push_back(DBModel::Helpers::Format(
				L"ALTER TABLE [dbo].[%s] ADD CONSTRAINT [%s] DEFAULT (%s) FOR [%s]",
				pDBTable->m_strName.c_str(),
				DBModel::Helpers::Format(L"DF_%s_%s", pDBTable->m_strName.c_str(), pDBColumn->m_strName.c_str()).c_str(),
				pDBColumn->m_strDefault.c_str(), pDBColumn->m_strName.c_str()));
		}
	}
}

void DBSynchronizer::CompareStoredProcedures()
{
	// XML에 있는 프로시저 목록을 갖고 온다.
	Map<String, DBModel::ProcedureRef> mapXmlProcedures;
	for (DBModel::ProcedureRef& pXmlProcedure : m_vXmlProcedures)
		mapXmlProcedures[pXmlProcedure->m_strName] = pXmlProcedure;

	// DB에 실존하는 테이블 프로시저들을 돌면서 XML에 정의된 프로시저들과 비교한다.
	for (DBModel::ProcedureRef& pDBProcedure : m_vDBProcedures)
	{
		auto itProcedure = mapXmlProcedures.find(pDBProcedure->m_strName);
		if (itProcedure != mapXmlProcedures.end())
		{
			DBModel::ProcedureRef pXmlProcedure = itProcedure->second;
			String strXmlBody = pXmlProcedure->GenerateCreateQuery();
			if (DBModel::Helpers::RemoveWhiteSpace(pDBProcedure->m_strFullBody) != DBModel::Helpers::RemoveWhiteSpace(strXmlBody))
			{
				g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Updating Procedure : %s\n", pDBProcedure->m_strName.c_str());
				m_arrUpdateQueries[UpdateStep::StoredProcecure].push_back(pXmlProcedure->GenerateAlterQuery());
			}
			mapXmlProcedures.erase(itProcedure);
		}
	}

	// 맵에서 제거되지 않은 XML 프로시저 정의는 새로 추가.
	for (auto& cPair : mapXmlProcedures)
	{
		g_pConsoleLog->WriteStdOut(Color::YELLOW, L"Updating Procedure : %s\n", cPair.first.c_str());
		m_arrUpdateQueries[UpdateStep::StoredProcecure].push_back(cPair.second->GenerateCreateQuery());
	}
}