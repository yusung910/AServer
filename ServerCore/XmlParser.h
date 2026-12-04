#pragma once
#include "Types.h"
#include "Container.h"
#include "rapidxml.hpp"
using namespace rapidxml;

/*-------------
	XmlNode
--------------*/

using XmlNodeType = xml_node<WCHAR>;
using XmlDocumentType = xml_document<WCHAR>;
using XmlAttributeType = xml_attribute<WCHAR>;

class XmlNode
{
public:
	XmlNode(XmlNodeType* pNode = nullptr) : m_pNode(pNode) { }

	bool				IsValid() { return m_pNode != nullptr; }

	bool				GetBoolAttr(const WCHAR* szKey, bool bDefault = false);
	int8				GetInt8Attr(const WCHAR* szKey, int8 i8Default = 0);
	int16				GetInt16Attr(const WCHAR* szKey, int16 i16Default = 0);
	int32				GetInt32Attr(const WCHAR* szKey, int32 iDefault = 0);
	int64				GetInt64Attr(const WCHAR* szKey, int64 i64Default = 0);
	float				GetFloatAttr(const WCHAR* szKey, float fDefault = 0.0f);
	double				GetDoubleAttr(const WCHAR* szKey, double dDefault = 0.0);
	const WCHAR*		GetStringAttr(const WCHAR* szKey, const WCHAR* szDefault = L"");

	bool				GetBoolValue(bool bDefault = false);
	int8				GetInt8Value(int8 i8Default = 0);
	int16				GetInt16Value(int16 i16Default = 0);
	int32				GetInt32Value(int32 iDefault = 0);
	int64				GetInt64Value(int64 i64Default = 0);
	float				GetFloatValue(float fDefault = 0.0f);
	double				GetDoubleValue(double dDefault = 0.0);
	const WCHAR*		GetStringValue(const WCHAR* szDefault = L"");

	XmlNode				FindChild(const WCHAR* szKey);
	Vector<XmlNode>		FindChildren(const WCHAR* szKey);

private:
	XmlNodeType*		m_pNode = nullptr;
};

/*---------------
	XmlParser
----------------*/

class XmlParser
{
public:
	bool ParseFromFile(const WCHAR* szPath, OUT XmlNode& cRoot);

private:
	std::shared_ptr<XmlDocumentType>		m_pDocument = nullptr;
	String							m_strData;
};