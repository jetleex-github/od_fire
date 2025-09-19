#include "stdafx.h"
#include "gbase_json_object.h"


#ifdef _WINDOWS
#define snprintf _snprintf_s
#else
#include<cstring>
#endif

GMRCJsonObject::GMRCJsonObject() : m_pJsonData(NULL), m_pExternJsonDataRef(NULL), m_pKeyTravers(NULL)
{
    // m_pJsonData = GJson_CreateObject();  
    m_array_iter = m_mapJsonArrayRef.end();
    m_object_iter = m_mapJsonObjectRef.end();
}

GMRCJsonObject::GMRCJsonObject(const std::string& strJson)
    : m_pJsonData(NULL), m_pExternJsonDataRef(NULL), m_pKeyTravers(NULL)
{
    m_array_iter = m_mapJsonArrayRef.end();
    m_object_iter = m_mapJsonObjectRef.end();
    Parse(strJson);
}

GMRCJsonObject::GMRCJsonObject(const GMRCJsonObject* pJsonObject)
    : m_pJsonData(NULL), m_pExternJsonDataRef(NULL), m_pKeyTravers(NULL)
{
    if (pJsonObject)
    {
        m_array_iter = m_mapJsonArrayRef.end();
        m_object_iter = m_mapJsonObjectRef.end();
        Parse(pJsonObject->ToString());
    }
}

GMRCJsonObject::GMRCJsonObject(const GMRCJsonObject& oJsonObject)
    : m_pJsonData(NULL), m_pExternJsonDataRef(NULL), m_pKeyTravers(NULL)
{
    m_array_iter = m_mapJsonArrayRef.end();
    m_object_iter = m_mapJsonObjectRef.end();
    Parse(oJsonObject.ToString());
}

#if __cplusplus >= 201101L
GMRCJsonObject::GMRCJsonObject(GMRCJsonObject&& oJsonObject)
    : m_pJsonData(oJsonObject.m_pJsonData),
      m_pExternJsonDataRef(oJsonObject.m_pExternJsonDataRef),
      m_pKeyTravers(oJsonObject.m_pKeyTravers),
      mc_pError(oJsonObject.mc_pError)
{
    oJsonObject.m_pJsonData = NULL;
    oJsonObject.m_pExternJsonDataRef = NULL;
    oJsonObject.m_pKeyTravers = NULL;
    oJsonObject.mc_pError = NULL;
    m_strErrMsg = std::move(oJsonObject.m_strErrMsg);
    m_mapJsonArrayRef = std::move(oJsonObject.m_mapJsonArrayRef);
    m_mapJsonObjectRef = std::move(oJsonObject.m_mapJsonObjectRef);
    m_array_iter = m_mapJsonArrayRef.end();
    m_object_iter = m_mapJsonObjectRef.end();
}
#endif

GMRCJsonObject::~GMRCJsonObject()
{
    Clear();
}

GMRCJsonObject& GMRCJsonObject::operator=(const GMRCJsonObject& oJsonObject)
{
    Parse(oJsonObject.ToString().c_str());
    return(*this);
}

#if __cplusplus >= 201101L
GMRCJsonObject& GMRCJsonObject::operator=(GMRCJsonObject&& oJsonObject)
{
    Clear();
    
    m_pJsonData = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    m_pExternJsonDataRef = oJsonObject.m_pExternJsonDataRef;
    oJsonObject.m_pExternJsonDataRef = NULL;
    m_pKeyTravers = oJsonObject.m_pKeyTravers;
    oJsonObject.m_pKeyTravers = NULL;
    mc_pError = oJsonObject.mc_pError;
    oJsonObject.mc_pError = NULL;
    m_strErrMsg = std::move(oJsonObject.m_strErrMsg);
    m_mapJsonArrayRef = std::move(oJsonObject.m_mapJsonArrayRef);
    m_mapJsonObjectRef = std::move(oJsonObject.m_mapJsonObjectRef);
    m_array_iter = m_mapJsonArrayRef.end();
    m_object_iter = m_mapJsonObjectRef.end();
    return(*this);
}
#endif

bool GMRCJsonObject::operator==(const GMRCJsonObject& oJsonObject) const
{
    return(this->ToString() == oJsonObject.ToString());
}

bool GMRCJsonObject::AddEmptySubObject(const std::string& strKey)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateObject();
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = std::string("create sub empty object error!");
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::AddEmptySubArray(const std::string& strKey)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateArray();
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = std::string("create sub empty array error!");
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::GetKey(std::string& strKey)
{
    if (IsArray())
    {
        return(false);
    }
    if (m_pKeyTravers == NULL)
    {
        if (m_pJsonData != NULL)
        {
            m_pKeyTravers = m_pJsonData;
        }
        else if (m_pExternJsonDataRef != NULL)
        {
            m_pKeyTravers = m_pExternJsonDataRef;
        }
        return(false);
    }
    else if (m_pKeyTravers == m_pJsonData || m_pKeyTravers == m_pExternJsonDataRef)
    {
        GJson *c = m_pKeyTravers->child;
        if (c)
        {
            strKey = c->string;
            m_pKeyTravers = c->next;
            return(true);
        }
        else
        {
            return(false);
        }
    }
    else
    {
        strKey = m_pKeyTravers->string;
        m_pKeyTravers = m_pKeyTravers->next;
        return(true);
    }
}

void GMRCJsonObject::ResetTraversing()
{
    if (m_pJsonData != NULL)
    {
        m_pKeyTravers = m_pJsonData;
    }
    else
    {
        m_pKeyTravers = m_pExternJsonDataRef;
    }
}

GMRCJsonObject& GMRCJsonObject::operator[](const std::string& strKey)
{
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter == m_mapJsonObjectRef.end())
    {
        GJson* pJsonStruct = NULL;
        if (m_pJsonData != NULL)
        {
            if (m_pJsonData->type == GJson_Object)
            {
                pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
            }
        }
        else if (m_pExternJsonDataRef != NULL)
        {
            if (m_pExternJsonDataRef->type == GJson_Object)
            {
                pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
            }
        }
        if (pJsonStruct == NULL)
        {
            GMRCJsonObject* pJsonObject = new GMRCJsonObject();
            m_mapJsonObjectRef.insert(std::pair<std::string, GMRCJsonObject*>(strKey, pJsonObject));
            return(*pJsonObject);
        }
        else
        {
            GMRCJsonObject* pJsonObject = new GMRCJsonObject(pJsonStruct);
            m_mapJsonObjectRef.insert(std::pair<std::string, GMRCJsonObject*>(strKey, pJsonObject));
            return(*pJsonObject);
        }
    }
    else
    {
        return(*(iter->second));
    }
}

GMRCJsonObject& GMRCJsonObject::operator[](unsigned int uiWhich)
{
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(uiWhich);
#else
    auto iter = m_mapJsonArrayRef.find(uiWhich);
#endif
    if (iter == m_mapJsonArrayRef.end())
    {
        GJson* pJsonStruct = NULL;
        if (m_pJsonData != NULL)
        {
            if (m_pJsonData->type == GJson_Array)
            {
                pJsonStruct = GJson_GetArrayItem(m_pJsonData, uiWhich);
            }
        }
        else if (m_pExternJsonDataRef != NULL)
        {
            if (m_pExternJsonDataRef->type == GJson_Array)
            {
                pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, uiWhich);
            }
        }
        if (pJsonStruct == NULL)
        {
            GMRCJsonObject* pJsonObject = new GMRCJsonObject();
            m_mapJsonArrayRef.insert(std::pair<unsigned int, GMRCJsonObject*>(uiWhich, pJsonObject));
            return(*pJsonObject);
        }
        else
        {
            GMRCJsonObject* pJsonObject = new GMRCJsonObject(pJsonStruct);
            m_mapJsonArrayRef.insert(std::pair<unsigned int, GMRCJsonObject*>(uiWhich, pJsonObject));
            return(*pJsonObject);
        }
    }
    else
    {
        return(*(iter->second));
    }
}

std::string GMRCJsonObject::operator()(const std::string& strKey) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(std::string(""));
    }
    if (pJsonStruct->type == GJson_String)
    {
        return(pJsonStruct->valuestring);
    }
    else if (pJsonStruct->type == GJson_Int)
    {
        char szNumber[128] = {0};
        if (pJsonStruct->sign == -1)
        {
            if (pJsonStruct->valueint <= (int64)INT_MAX && (int64)pJsonStruct->valueint >= (int64)INT_MIN)
            {
                snprintf(szNumber, sizeof(szNumber), "%d", (int32)pJsonStruct->valueint);
            }
            else
            {
#if LLONG_MAX==LONG_MAX
                snprintf(szNumber, sizeof(szNumber), "%ld", (int64)pJsonStruct->valueint);
#else
                snprintf(szNumber, sizeof(szNumber), "%lld", (int64)pJsonStruct->valueint);
#endif
            }
        }
        else
        {
            if ((uint64)pJsonStruct->valueint <= (uint64)UINT_MAX)
            {
                snprintf(szNumber, sizeof(szNumber), "%u", (uint32)pJsonStruct->valueint);
            }
            else
            {
#if LLONG_MAX==LONG_MAX
                snprintf(szNumber, sizeof(szNumber), "%lu", pJsonStruct->valueint);
#else
                snprintf(szNumber, sizeof(szNumber), "%llu", pJsonStruct->valueint);
#endif
            }
        }
        return(std::string(szNumber));
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        char szNumber[128] = {0};
        if (fabs(pJsonStruct->valuedouble) < 1.0e-6 || fabs(pJsonStruct->valuedouble) > 1.0e9)
        {
            snprintf(szNumber, sizeof(szNumber), "%e", pJsonStruct->valuedouble);
        }
        else
        {
            snprintf(szNumber, sizeof(szNumber), "%f", pJsonStruct->valuedouble);
        }
        return(std::string(szNumber));
    }
    else if (pJsonStruct->type == GJson_False)
    {
        return(std::string("false"));
    }
    else if (pJsonStruct->type == GJson_True)
    {
        return(std::string("true"));
    }
    return(std::string(""));
}

std::string GMRCJsonObject::operator()(unsigned int uiWhich) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, uiWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, uiWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(std::string(""));
    }
    if (pJsonStruct->type == GJson_String)
    {
        return(pJsonStruct->valuestring);
    }
    else if (pJsonStruct->type == GJson_Int)
    {
        char szNumber[128] = {0};
        if (pJsonStruct->sign == -1)
        {
            if (pJsonStruct->valueint <= (int64)INT_MAX && (int64)pJsonStruct->valueint >= (int64)INT_MIN)
            {
                snprintf(szNumber, sizeof(szNumber), "%d", (int32)pJsonStruct->valueint);
            }
            else
            {
#if LLONG_MAX==LONG_MAX
                snprintf(szNumber, sizeof(szNumber), "%ld", (int64)pJsonStruct->valueint);
#else
                snprintf(szNumber, sizeof(szNumber), "%lld", (int64)pJsonStruct->valueint);
#endif
            }
        }
        else
        {
            if ((uint64)pJsonStruct->valueint <= (uint64)UINT_MAX)
            {
                snprintf(szNumber, sizeof(szNumber), "%u", (uint32)pJsonStruct->valueint);
            }
            else
            {
#if LLONG_MAX==LONG_MAX
                snprintf(szNumber, sizeof(szNumber), "%lu", pJsonStruct->valueint);
#else
                snprintf(szNumber, sizeof(szNumber), "%llu", pJsonStruct->valueint);
#endif
            }
        }
        return(std::string(szNumber));
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        char szNumber[128] = {0};
        if (fabs(pJsonStruct->valuedouble) < 1.0e-6 || fabs(pJsonStruct->valuedouble) > 1.0e9)
        {
            snprintf(szNumber, sizeof(szNumber), "%e", pJsonStruct->valuedouble);
        }
        else
        {
            snprintf(szNumber, sizeof(szNumber), "%f", pJsonStruct->valuedouble);
        }
        return(std::string(szNumber));
    }
    else if (pJsonStruct->type == GJson_False)
    {
        return(std::string("false"));
    }
    else if (pJsonStruct->type == GJson_True)
    {
        return(std::string("true"));
    }
    return(std::string(""));
}

bool GMRCJsonObject::Parse(const std::string& strJson)
{
    Clear();
    m_pJsonData = GJson_Parse(strJson.c_str(), &mc_pError);
    m_pKeyTravers = m_pJsonData;
    if (m_pJsonData == NULL)
    {
        m_strErrMsg = std::string("prase json string error at ") + mc_pError;
        return(false);
    }
    return(true);
}

void GMRCJsonObject::Clear()
{
    m_pExternJsonDataRef = NULL;
    m_pKeyTravers = NULL;
    if (m_pJsonData != NULL)
    {
        GJson_Delete(m_pJsonData);
        m_pJsonData = NULL;
    }
#if __cplusplus < 201101L
    for (std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.begin();
                    iter != m_mapJsonArrayRef.end(); ++iter)
#else
    for (auto iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); ++iter)
#endif
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
    }
    m_mapJsonArrayRef.clear();
    m_array_iter = m_mapJsonArrayRef.end();
#if __cplusplus < 201101L
    for (std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.begin();
                    iter != m_mapJsonObjectRef.end(); ++iter)
#else
    for (auto iter = m_mapJsonObjectRef.begin(); iter != m_mapJsonObjectRef.end(); ++iter)
#endif
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
    }
    m_mapJsonObjectRef.clear();
    m_object_iter = m_mapJsonObjectRef.end();
}

bool GMRCJsonObject::IsEmpty() const
{
    if (m_pJsonData != NULL)
    {
        return(false);
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::IsArray() const
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }

    if (pFocusData == NULL)
    {
        return(false);
    }

    if (pFocusData->type == GJson_Array)
    {
        return(true);
    }
    else
    {
        return(false);
    }
}

std::string GMRCJsonObject::ToString() const
{
    char* pJsonString = NULL;
    std::string strJsonData = "";
    if (m_pJsonData != NULL)
    {
        pJsonString = GJson_PrintUnformatted(m_pJsonData);
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pJsonString = GJson_PrintUnformatted(m_pExternJsonDataRef);
    }
    if (pJsonString != NULL)
    {
        strJsonData = pJsonString;
        free(pJsonString);
    }
    return(strJsonData);
}

std::string GMRCJsonObject::ToFormattedString() const
{
    char* pJsonString = NULL;
    std::string strJsonData = "";
    if (m_pJsonData != NULL)
    {
        pJsonString = GJson_Print(m_pJsonData);
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pJsonString = GJson_Print(m_pExternJsonDataRef);
    }
    if (pJsonString != NULL)
    {
        strJsonData = pJsonString;
        free(pJsonString);
    }
    return(strJsonData);
}

bool GMRCJsonObject::KeyExist(const std::string& strKey) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Get(const std::string& strKey, GMRCJsonObject& oJsonObject) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    char* pJsonString = GJson_Print(pJsonStruct);
    std::string strJsonData = pJsonString;
    free(pJsonString);
    if (oJsonObject.Parse(strJsonData))
    {
        return(true);
    }
    else
    {
        return(false);
    }
}
bool GMRCJsonObject::Get(const std::string& strKey, char* strValue, int nValueSize) const
{
	GJson* pJsonStruct = NULL;
	if (m_pJsonData != NULL)
	{
		if (m_pJsonData->type == GJson_Object)
			pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
	}
	else if (m_pExternJsonDataRef != NULL)
	{
		if (m_pExternJsonDataRef->type == GJson_Object)
			pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
	}
	if (pJsonStruct == NULL)
		return(false);

	if (pJsonStruct->type != GJson_String)
		return(false);
	if (strlen(pJsonStruct->valuestring) >= nValueSize)
		strncpy(strValue, pJsonStruct->valuestring, nValueSize - 1);
	else strcpy(strValue,pJsonStruct->valuestring);
	return(true);
}
bool GMRCJsonObject::Get(const std::string& strKey, std::string& strValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type != GJson_String)
    {
        return(false);
    }
    strValue = pJsonStruct->valuestring;
    return(true);
}

bool GMRCJsonObject::Get(const std::string& strKey, int32& iValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        iValue = (int32)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        iValue = (int32)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(const std::string& strKey, uint32& uiValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        uiValue = (uint32)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        uiValue = (uint32)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(const std::string& strKey, int64& llValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        llValue = (int64)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        llValue = (int64)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(const std::string& strKey, uint64& ullValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        ullValue = (uint64)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        ullValue = (uint64)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(const std::string& strKey, bool& bValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type > GJson_True)
    {
        return(false);
    }
    bValue = pJsonStruct->type;
    return(true);
}

bool GMRCJsonObject::Get(const std::string& strKey, float& fValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Double || pJsonStruct->type == GJson_Int)
    {
        fValue = (float)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(const std::string& strKey, double& dValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Double || pJsonStruct->type == GJson_Int)
    {
        dValue = pJsonStruct->valuedouble;
        return(true);
    }
    return(false);
}

int GMRCJsonObject::GetValueType(const std::string& strKey) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    return(pJsonStruct->type);
}

bool GMRCJsonObject::IsNull(const std::string& strKey) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pJsonData, strKey.c_str());
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Object)
        {
            pJsonStruct = GJson_GetObjectItem(m_pExternJsonDataRef, strKey.c_str());
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type != GJson_NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, const GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_Parse(oJsonObject.ToString().c_str(), &mc_pError) ;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = std::string("prase json string error at ") + mc_pError;
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

#if __cplusplus < 201101L
bool GMRCJsonObject::AddWithMove(const std::string& strKey, GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}
#else
bool GMRCJsonObject::Add(const std::string& strKey, GMRCJsonObject&& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    auto iter = m_mapJsonObjectRef.find(strKey);
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}
#endif

bool GMRCJsonObject::Add(const std::string& strKey, const std::string& strValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateString(strValue.c_str());
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, int32 iValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)iValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, uint32 uiValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)uiValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, int64 llValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)llValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, uint64 ullValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt(ullValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, bool bValue, bool bValueAgain)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateBool(bValue);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, float fValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)fValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Add(const std::string& strKey, double dValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)dValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

#if __cplusplus < 201101L
bool GMRCJsonObject::ReplaceAdd(const std::string& strKey, const GMRCJsonObject& oJsonObject)
{
    if (KeyExist(strKey))
    {
        return(Replace(strKey, oJsonObject));
    }
    return(Add(strKey, oJsonObject));
}

bool GMRCJsonObject::ReplaceAdd(const std::string& strKey, const std::string& strValue)
{
    if (KeyExist(strKey))
    {
        return(Replace(strKey, strValue));
    }
    return(Add(strKey, strValue));
}
#endif

bool GMRCJsonObject::AddNull(const std::string& strKey)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateObject();
        m_pKeyTravers = m_pJsonData;
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) != NULL)
    {
        m_strErrMsg = "key exists!";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateNull();
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    GJson_AddItemToObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Delete(const std::string& strKey)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson_DeleteItemFromObject(pFocusData, strKey.c_str());
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    m_pKeyTravers = pFocusData;
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, const GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_Parse(oJsonObject.ToString().c_str(), &mc_pError);
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = std::string("prase json string error at ") + mc_pError;
        return(false);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    return(true);
}

#if __cplusplus < 201101L
bool GMRCJsonObject::ReplaceWithMove(const std::string& strKey, GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    return(true);
}
#else
bool GMRCJsonObject::Replace(const std::string& strKey, GMRCJsonObject&& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    auto iter = m_mapJsonObjectRef.find(strKey);
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    return(true);
}
#endif

bool GMRCJsonObject::Replace(const std::string& strKey, const std::string& strValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateString(strValue.c_str());
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, int32 iValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)iValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, uint32 uiValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)uiValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, int64 llValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)llValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, uint64 ullValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)ullValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, bool bValue, bool bValueAgain)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateBool(bValue);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, float fValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)fValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(const std::string& strKey, double dValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)dValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::ReplaceWithNull(const std::string& strKey)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Object)
    {
        m_strErrMsg = "not a json object! json array?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateNull();
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<std::string, GMRCJsonObject*>::iterator iter = m_mapJsonObjectRef.find(strKey);
#else
    auto iter = m_mapJsonObjectRef.find(strKey);
#endif
    if (iter != m_mapJsonObjectRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonObjectRef.erase(iter);
    }
    GJson_ReplaceItemInObject(pFocusData, strKey.c_str(), pJsonStruct);
    if (GJson_GetObjectItem(pFocusData, strKey.c_str()) == NULL)
    {
        return(false);
    }
    return(true);
}

int GMRCJsonObject::GetArraySize() const
{
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            return(GJson_GetArraySize(m_pJsonData));
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            return(GJson_GetArraySize(m_pExternJsonDataRef));
        }
    }
    return(0);
}
GJson* GMRCJsonObject::ReadNext(GJson* o)
{
	if (o == NULL)
		return m_pJsonData;
	return o->next;
}
bool GMRCJsonObject::Get(int iWhich, GMRCJsonObject& oJsonObject) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    char* pJsonString = GJson_Print(pJsonStruct);
    std::string strJsonData = pJsonString;
    free(pJsonString);
    if (oJsonObject.Parse(strJsonData))
    {
        return(true);
    }
    else
    {
        return(false);
    }
}

bool GMRCJsonObject::Get(int iWhich, std::string& strValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type != GJson_String)
    {
        return(false);
    }
    strValue = pJsonStruct->valuestring;
    return(true);
}

bool GMRCJsonObject::Get(int iWhich, int32& iValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        iValue = (int32)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        iValue = (int32)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(int iWhich, uint32& uiValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        uiValue = (uint32)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        uiValue = (uint32)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(int iWhich, int64& llValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        llValue = (int64)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        llValue = (int64)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(int iWhich, uint64& ullValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Int)
    {
        ullValue = (uint64)(pJsonStruct->valueint);
        return(true);
    }
    else if (pJsonStruct->type == GJson_Double)
    {
        ullValue = (uint64)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(int iWhich, bool& bValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type > GJson_True)
    {
        return(false);
    }
    bValue = pJsonStruct->type;
    return(true);
}

bool GMRCJsonObject::Get(int iWhich, float& fValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Double || pJsonStruct->type == GJson_Int)
    {
        fValue = (float)(pJsonStruct->valuedouble);
        return(true);
    }
    return(false);
}

bool GMRCJsonObject::Get(int iWhich, double& dValue) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type == GJson_Double || pJsonStruct->type == GJson_Int)
    {
        dValue = pJsonStruct->valuedouble;
        return(true);
    }
    return(false);
}

int GMRCJsonObject::GetValueType(int iWhich) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    return(pJsonStruct->type);
}

bool GMRCJsonObject::IsNull(int iWhich) const
{
    GJson* pJsonStruct = NULL;
    if (m_pJsonData != NULL)
    {
        if (m_pJsonData->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pJsonData, iWhich);
        }
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        if(m_pExternJsonDataRef->type == GJson_Array)
        {
            pJsonStruct = GJson_GetArrayItem(m_pExternJsonDataRef, iWhich);
        }
    }
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    if (pJsonStruct->type != GJson_NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(const GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_Parse(oJsonObject.ToString().c_str(), &mc_pError);
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = std::string("prase json string error at ") + mc_pError;
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    unsigned int uiLastIndex = (unsigned int)GJson_GetArraySize(pFocusData) - 1;
#if __cplusplus < 201101L
    for (std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.begin();
                    iter != m_mapJsonArrayRef.end(); )
#else
    for (auto iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); )
#endif
    {
        if (iter->first >= uiLastIndex)
        {
            if (iter->second != NULL)
            {
                delete (iter->second);
                iter->second = NULL;
            }
            m_mapJsonArrayRef.erase(iter++);
        }
        else
        {
            iter++;
        }
    }
    return(true);
}

#if __cplusplus < 201101L
bool GMRCJsonObject::AddWithMove(GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    unsigned int uiLastIndex = (unsigned int)GJson_GetArraySize(pFocusData) - 1;
    for (std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); )
    {
        if (iter->first >= uiLastIndex)
        {
            if (iter->second != NULL)
            {
                delete (iter->second);
                iter->second = NULL;
            }
            m_mapJsonArrayRef.erase(iter++);
        }
        else
        {
            iter++;
        }
    }
    return(true);
}
#else
bool GMRCJsonObject::Add(GMRCJsonObject&& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    unsigned int uiLastIndex = (unsigned int)GJson_GetArraySize(pFocusData) - 1;
    for (auto iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); )
    {
        if (iter->first >= uiLastIndex)
        {
            if (iter->second != NULL)
            {
                delete (iter->second);
                iter->second = NULL;
            }
            m_mapJsonArrayRef.erase(iter++);
        }
        else
        {
            iter++;
        }
    }
    return(true);
}
#endif

bool GMRCJsonObject::Add(const std::string& strValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateString(strValue.c_str());
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}
#if	_AFX// _AFXDLL
bool GMRCJsonObject::Add(const std::string& strKey, CString& strValue)
{
	//std::string sValue = std::string(strValue.GetBuffer(0));
#ifdef _UNICODE
	return false;
#else
	return Add(strKey, strValue.GetBuffer(0));
#endif // _UNICODE
}
bool GMRCJsonObject::Get(const std::string& strKey, CString& sValue) const
{
	std::string xValue;
	if (Get(strKey, xValue))
	{
		sValue = xValue.data();
		return true;
	}
	return false;
}
#endif

bool GMRCJsonObject::Add(int32 iValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)iValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(uint32 uiValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)uiValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(int64 llValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)llValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(uint64 ullValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)ullValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(int iAnywhere, bool bValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateBool(bValue);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(float fValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)fValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Add(double dValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)dValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddNull()
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateNull();
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArray(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(const GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_Parse(oJsonObject.ToString().c_str(), &mc_pError);
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = std::string("prase json string error at ") + mc_pError;
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
#if __cplusplus < 201101L
    for (std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.begin();
                    iter != m_mapJsonArrayRef.end(); )
#else
    for (auto iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); )
#endif
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter++);
    }
    return(true);
}

#if __cplusplus < 201101L
bool GMRCJsonObject::AddAsFirstWithMove(GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    for (std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); )
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter++);
    }
    return(true);
}
#else
bool GMRCJsonObject::AddAsFirst(GMRCJsonObject&& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    for (auto iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); )
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter++);
    }
    return(true);
}
#endif

bool GMRCJsonObject::AddAsFirst(const std::string& strValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateString(strValue.c_str());
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(int32 iValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)iValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(uint32 uiValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)uiValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(int64 llValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)llValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(uint64 ullValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)ullValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(int iAnywhere, bool bValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateBool(bValue);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(float fValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)fValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddAsFirst(double dValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)dValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::AddNullAsFirst()
{
    GJson* pFocusData = NULL;
    if (m_pJsonData != NULL)
    {
        pFocusData = m_pJsonData;
    }
    else if (m_pExternJsonDataRef != NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        m_pJsonData = GJson_CreateArray();
        pFocusData = m_pJsonData;
    }

    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateNull();
    if (pJsonStruct == NULL)
    {
        return(false);
    }
    int iArraySizeBeforeAdd = GJson_GetArraySize(pFocusData);
    GJson_AddItemToArrayHead(pFocusData, pJsonStruct);
    int iArraySizeAfterAdd = GJson_GetArraySize(pFocusData);
    if (iArraySizeAfterAdd == iArraySizeBeforeAdd)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Delete(int iWhich)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson_DeleteItemFromArray(pFocusData, iWhich);
#if __cplusplus < 201101L
    for (std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.begin();
                    iter != m_mapJsonArrayRef.end(); )
#else
    for (auto iter = m_mapJsonArrayRef.begin(); iter != m_mapJsonArrayRef.end(); )
#endif
    {
        if (iter->first >= (unsigned int)iWhich)
        {
            if (iter->second != NULL)
            {
                delete (iter->second);
                iter->second = NULL;
            }
            m_mapJsonArrayRef.erase(iter++);
        }
        else
        {
            iter++;
        }
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, const GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_Parse(oJsonObject.ToString().c_str(), &mc_pError);
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = std::string("prase json string error at ") + mc_pError;
        return(false);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    return(true);
}

#if __cplusplus < 201101L
bool GMRCJsonObject::ReplaceWithMove(int iWhich, GMRCJsonObject& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    return(true);
}
#else
bool GMRCJsonObject::Replace(int iWhich, GMRCJsonObject&& oJsonObject)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = oJsonObject.m_pJsonData;
    oJsonObject.m_pJsonData = NULL;
    if (pJsonStruct == NULL)
    {
        m_strErrMsg = "can not move a non-independent(internal) GMRCJsonObject from one to another.";
        return(false);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    auto iter = m_mapJsonArrayRef.find(iWhich);
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    return(true);
}
#endif

bool GMRCJsonObject::Replace(int iWhich, const std::string& strValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateString(strValue.c_str());
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, int32 iValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)iValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, uint32 uiValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)uiValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, int64 llValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)((uint64)llValue), -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, uint64 ullValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateInt((uint64)ullValue, 1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, bool bValue, bool bValueAgain)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateBool(bValue);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, float fValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)fValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::Replace(int iWhich, double dValue)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateDouble((double)dValue, -1);
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

bool GMRCJsonObject::ReplaceWithNull(int iWhich)
{
    GJson* pFocusData = NULL;
    if (m_pJsonData == NULL)
    {
        pFocusData = m_pExternJsonDataRef;
    }
    else
    {
        pFocusData = m_pJsonData;
    }
    if (pFocusData == NULL)
    {
        m_strErrMsg = "json data is null!";
        return(false);
    }
    if (pFocusData->type != GJson_Array)
    {
        m_strErrMsg = "not a json array! json object?";
        return(false);
    }
    GJson* pJsonStruct = GJson_CreateNull();
    if (pJsonStruct == NULL)
    {
        return(false);
    }
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*>::iterator iter = m_mapJsonArrayRef.find(iWhich);
#else
    auto iter = m_mapJsonArrayRef.find(iWhich);
#endif
    if (iter != m_mapJsonArrayRef.end())
    {
        if (iter->second != NULL)
        {
            delete (iter->second);
            iter->second = NULL;
        }
        m_mapJsonArrayRef.erase(iter);
    }
    GJson_ReplaceItemInArray(pFocusData, iWhich, pJsonStruct);
    if (GJson_GetArrayItem(pFocusData, iWhich) == NULL)
    {
        return(false);
    }
    return(true);
}

GMRCJsonObject::GMRCJsonObject(GJson* pJsonData)
    : m_pJsonData(NULL), m_pExternJsonDataRef(pJsonData), m_pKeyTravers(pJsonData)
{
}


