#include "pch.h"
#include "XmlParser.h"
#include "FileUtils.h"
#include "CoreGlobal.h"

/*-------------
	XmlNode
--------------*/

_locale_t g_pKrLocale = _create_locale(LC_NUMERIC, "kor");

bool XmlNode::GetBoolAttr(const WCHAR* szKey, bool bDefault)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return ::_wcsicmp(pAttr->value(), L"true") == 0;

	return bDefault;
}

int8 XmlNode::GetInt8Attr(const WCHAR* szKey, int8 i8Default)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return static_cast<int8>(::_wtoi(pAttr->value()));

	return i8Default;
}

int16 XmlNode::GetInt16Attr(const WCHAR* szKey, int16 i16Default)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return static_cast<int16>(::_wtoi(pAttr->value()));

	return i16Default;
}

int32 XmlNode::GetInt32Attr(const WCHAR* szKey, int32 iDefault)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return ::_wtoi(pAttr->value());

	return iDefault;
}

int64 XmlNode::GetInt64Attr(const WCHAR* szKey, int64 i64Default)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return ::_wtoi64(pAttr->value());

	return i64Default;
}

float XmlNode::GetFloatAttr(const WCHAR* szKey, float fDefault)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return static_cast<float>(::_wtof(pAttr->value()));

	return fDefault;
}

double XmlNode::GetDoubleAttr(const WCHAR* szKey, double dDefault)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return ::_wtof_l(pAttr->value(), g_pKrLocale);

	return dDefault;
}

const WCHAR* XmlNode::GetStringAttr(const WCHAR* szKey, const WCHAR* szDefault)
{
	XmlAttributeType* pAttr = m_pNode->first_attribute(szKey);
	if (pAttr)
		return pAttr->value();

	return szDefault;
}

bool XmlNode::GetBoolValue(bool bDefault)
{
	WCHAR* szValue = m_pNode->value();
	if (szValue)
		return ::_wcsicmp(szValue, L"true") == 0;

	return bDefault;
}

int8 XmlNode::GetInt8Value(int8 i8Default)
{
	WCHAR* szValue = m_pNode->value();
	if (szValue)
		return static_cast<int8>(::_wtoi(szValue));

	return i8Default;
}

int16 XmlNode::GetInt16Value(int16 i16Default)
{
	WCHAR* szValue = m_pNode->value();
	if (szValue)
		return static_cast<int16>(::_wtoi(szValue));
	return i16Default;
}

int32 XmlNode::GetInt32Value(int32 iDefault)
{
	WCHAR* szValue = m_pNode->value();
	if (szValue)
		return static_cast<int32>(::_wtoi(szValue));

	return iDefault;
}

int64 XmlNode::GetInt64Value(int64 i64Default)
{
	WCHAR* szValue = m_pNode->value();
	if (szValue)
		return static_cast<int64>(::_wtoi64(szValue));

	return i64Default;
}

float XmlNode::GetFloatValue(float fDefault)
{
	WCHAR* szValue = m_pNode->value();
	if (szValue)
		return static_cast<float>(::_wtof(szValue));

	return fDefault;
}

double XmlNode::GetDoubleValue(double dDefault)
{
	WCHAR* szValue = m_pNode->value();
	if (szValue)
		return ::_wtof_l(szValue, g_pKrLocale);

	return dDefault;
}

const WCHAR* XmlNode::GetStringValue(const WCHAR* szDefault)
{
	WCHAR* szValue = m_pNode->first_node()->value();
	if (szValue)
		return szValue;

	return szDefault;
}

XmlNode XmlNode::FindChild(const WCHAR* szKey)
{
	return XmlNode(m_pNode->first_node(szKey));
}

Vector<XmlNode> XmlNode::FindChildren(const WCHAR* szKey)
{
	Vector<XmlNode> vNodes;

	XmlNodeType* pNode = m_pNode->first_node(szKey);
	while (pNode)
	{
		vNodes.push_back(XmlNode(pNode));
		pNode = pNode->next_sibling(szKey);
	}

	return vNodes;
}

/*---------------
	XmlParser
----------------*/

bool XmlParser::ParseFromFile(const WCHAR* szPath, OUT XmlNode& cRoot)
{
	Vector<BYTE> vBytes = FileUtils::ReadFile(szPath);
	m_strData = StringUtils::ToUtf8(std::string(vBytes.begin(), vBytes.end()));

	if (m_strData.empty())
		return false;

	m_pDocument = MakeShared<XmlDocumentType>();
	m_pDocument->parse<0>(reinterpret_cast<WCHAR*>(&m_strData[0]));
	cRoot = XmlNode(m_pDocument->first_node());
	return true;
}