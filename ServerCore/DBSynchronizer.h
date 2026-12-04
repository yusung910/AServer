#pragma once
#include "DBConnection.h"
#include "DBModel.h"

/*--------------------
	DBSynchronizer
---------------------*/

class DBSynchronizer
{
	enum
	{
		PROCEDURE_MAX_LEN = 10000
	};

	enum UpdateStep : uint8
	{
		DropIndex,
		AlterColumn,
		AddColumn,
		CreateTable,
		DefaultConstraint,
		CreateIndex,
		DropColumn,
		DropTable,
		StoredProcecure,

		Max
	};

	enum ColumnFlag : uint8
	{
		Type = 1 << 0,
		Nullable = 1 << 1,
		Identity = 1 << 2,
		Default = 1 << 3,
		Length = 1 << 4,
	};

public:
	DBSynchronizer(DBConnection& cDBConnection) : m_cDBConnection(cDBConnection) { }
	~DBSynchronizer();

	bool		Synchronize(const WCHAR* szPath);

private:
	void		ParseXmlDB(const WCHAR* szPath);
	bool		GatherDBTables();
	bool		GatherDBIndexes();
	bool		GatherDBStoredProcedures();

	void		CompareDBModel();
	void		CompareTables(DBModel::TableRef pDBTable, DBModel::TableRef pXmlTable);
	void		CompareColumns(DBModel::TableRef pDBTable, DBModel::ColumnRef pDBColumn, DBModel::ColumnRef pXmlColumn);
	void		CompareStoredProcedures();

	void		ExecuteUpdateQueries();

private:
	DBConnection& m_cDBConnection;

	Vector<DBModel::TableRef>			m_vXmlTables;
	Vector<DBModel::ProcedureRef>		m_vXmlProcedures;
	Set<String>							m_setXmlRemovedTables;

	Vector<DBModel::TableRef>			m_vDBTables;
	Vector<DBModel::ProcedureRef>		m_vDBProcedures;

private:
	Set<String>							m_setDependentIndexes;
	Vector<String>						m_arrUpdateQueries[UpdateStep::Max];
};