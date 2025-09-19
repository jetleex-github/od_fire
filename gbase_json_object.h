#ifndef __EAOSOFT_JETLEEX_JSON_OBJECT_20230517_142478_HXX__
#define __EAOSOFT_JETLEEX_JSON_OBJECT_20230517_142478_HXX__

#include <stdio.h>
#include <stddef.h>
#include <errno.h>
#include <malloc.h>
#include <limits.h>
#include <math.h>
#include <string>
#include <list>
#if __cplusplus < 201101L
#include <map>
#else
#include <unordered_map>
#endif
#ifdef __cplusplus
extern "C" {
#endif
#include "gbase_json.h"
#ifdef __cplusplus
}
#endif


class GMRCJsonObject
{
public:     // method of ordinary json object or json array
    GMRCJsonObject();
    GMRCJsonObject(const std::string& strJson);
    GMRCJsonObject(const GMRCJsonObject* pJsonObject);
    GMRCJsonObject(const GMRCJsonObject& oJsonObject);
#if __cplusplus >= 201101L
    GMRCJsonObject(GMRCJsonObject&& oJsonObject);
#endif
    virtual ~GMRCJsonObject();

    GMRCJsonObject& operator=(const GMRCJsonObject& oJsonObject);
#if __cplusplus >= 201101L
    GMRCJsonObject& operator=(GMRCJsonObject&& oJsonObject);
#endif
    bool operator==(const GMRCJsonObject& oJsonObject) const;
    bool Parse(const std::string& strJson);
    void Clear();
    bool IsEmpty() const;
    bool IsArray() const;
    std::string ToString() const;
    std::string ToFormattedString() const;
    const std::string& GetErrMsg() const
    {
        return(m_strErrMsg);
    }

public:     // method of ordinary json object
    bool AddEmptySubObject(const std::string& strKey);
    bool AddEmptySubArray(const std::string& strKey);
    bool GetKey(std::string& strKey);
    void ResetTraversing();
    GMRCJsonObject& operator[](const std::string& strKey);
    std::string operator()(const std::string& strKey) const;
    bool KeyExist(const std::string& strKey) const;
    bool Get(const std::string& strKey, GMRCJsonObject& oJsonObject) const;
    bool Get(const std::string& strKey, std::string& strValue) const; 
	bool Get(const std::string& strKey, char* strValue,int nValueSize) const;
    bool Get(const std::string& strKey, int32& iValue) const;
    bool Get(const std::string& strKey, uint32& uiValue) const;
    bool Get(const std::string& strKey, int64& llValue) const;
    bool Get(const std::string& strKey, uint64& ullValue) const;
    bool Get(const std::string& strKey, bool& bValue) const;
    bool Get(const std::string& strKey, float& fValue) const;
    bool Get(const std::string& strKey, double& dValue) const;
    int GetValueType(const std::string& strKey) const;
    bool IsNull(const std::string& strKey) const;
    bool Add(const std::string& strKey, const GMRCJsonObject& oJsonObject);
#if	_AFX// _AFXDLL
	bool Add(const std::string& strKey, CString& strValue);
	bool Get(const std::string& strKey, CString& sValue) const;
#endif
#if __cplusplus < 201101L
    bool AddWithMove(const std::string& strKey, GMRCJsonObject& oJsonObject);
#else
    bool Add(const std::string& strKey, GMRCJsonObject&& oJsonObject);
#endif
    bool Add(const std::string& strKey, const std::string& strValue);
    bool Add(const std::string& strKey, int32 iValue);
    bool Add(const std::string& strKey, uint32 uiValue);
    bool Add(const std::string& strKey, int64 llValue);
    bool Add(const std::string& strKey, uint64 ullValue);
    bool Add(const std::string& strKey, bool bValue, bool bValueAgain);
    bool Add(const std::string& strKey, float fValue);
    bool Add(const std::string& strKey, double dValue);
    bool AddNull(const std::string& strKey);    // add null like this:   "key":null
    bool Delete(const std::string& strKey);
    bool Replace(const std::string& strKey, const GMRCJsonObject& oJsonObject);
#if __cplusplus < 201101L
    bool ReplaceWithMove(const std::string& strKey, GMRCJsonObject& oJsonObject);
#else
    bool Replace(const std::string& strKey, GMRCJsonObject&& oJsonObject);
#endif
    bool Replace(const std::string& strKey, const std::string& strValue);
    bool Replace(const std::string& strKey, int32 iValue);
    bool Replace(const std::string& strKey, uint32 uiValue);
    bool Replace(const std::string& strKey, int64 llValue);
    bool Replace(const std::string& strKey, uint64 ullValue);
    bool Replace(const std::string& strKey, bool bValue, bool bValueAgain);
    bool Replace(const std::string& strKey, float fValue);
    bool Replace(const std::string& strKey, double dValue);
    bool ReplaceWithNull(const std::string& strKey);    // replace value with null
#if __cplusplus < 201101L
    bool ReplaceAdd(const std::string& strKey, const GMRCJsonObject& oJsonObject);
    bool ReplaceAdd(const std::string& strKey, const std::string& strValue);
    template <typename T>
    bool ReplaceAdd(const std::string& strKey, T value) 
    {
        if (KeyExist(strKey))
        {
            return(Replace(strKey, value));
        }
        return(Add(strKey, value));
    }
#else
    template <typename T>
    bool ReplaceAdd(const std::string& strKey, T&& value)
    {
        if (KeyExist(strKey))
        {
            return(Replace(strKey, std::forward<T>(value)));
        }
        return(Add(strKey, std::forward<T>(value)));
    }
#endif

public:     // method of json array
    int GetArraySize() const;
    GMRCJsonObject& operator[](unsigned int uiWhich);
    std::string operator()(unsigned int uiWhich) const;
    bool Get(int iWhich, GMRCJsonObject& oJsonObject) const;
    bool Get(int iWhich, std::string& strValue) const;
    bool Get(int iWhich, int32& iValue) const;
    bool Get(int iWhich, uint32& uiValue) const;
    bool Get(int iWhich, int64& llValue) const;
    bool Get(int iWhich, uint64& ullValue) const;
    bool Get(int iWhich, bool& bValue) const;
    bool Get(int iWhich, float& fValue) const;
    bool Get(int iWhich, double& dValue) const;
    int GetValueType(int iWhich) const;
    bool IsNull(int iWhich) const;
    bool Add(const GMRCJsonObject& oJsonObject);
	GJson* ReadNext(GJson* o);//遍历用的 Create by jetleex 2023-08-29
#if __cplusplus < 201101L
    bool AddWithMove(GMRCJsonObject& oJsonObject);
#else
    bool Add(GMRCJsonObject&& oJsonObject);
#endif
    bool Add(const std::string& strValue);
    bool Add(int32 iValue);
    bool Add(uint32 uiValue);
    bool Add(int64 llValue);
    bool Add(uint64 ullValue);
    bool Add(int iAnywhere, bool bValue);
    bool Add(float fValue);
    bool Add(double dValue);
    bool AddNull();   // add a null value
    bool AddAsFirst(const GMRCJsonObject& oJsonObject);
#if __cplusplus < 201101L
    bool AddAsFirstWithMove(GMRCJsonObject& oJsonObject);
#else
    bool AddAsFirst(GMRCJsonObject&& oJsonObject);
#endif
    bool AddAsFirst(const std::string& strValue);
    bool AddAsFirst(int32 iValue);
    bool AddAsFirst(uint32 uiValue);
    bool AddAsFirst(int64 llValue);
    bool AddAsFirst(uint64 ullValue);
    bool AddAsFirst(int iAnywhere, bool bValue);
    bool AddAsFirst(float fValue);
    bool AddAsFirst(double dValue);
    bool AddNullAsFirst();     // add a null value
    bool Delete(int iWhich);
    bool Replace(int iWhich, const GMRCJsonObject& oJsonObject);
#if __cplusplus < 201101L
    bool ReplaceWithMove(int iWhich, GMRCJsonObject& oJsonObject);
#else
    bool Replace(int iWhich, GMRCJsonObject&& oJsonObject);
#endif
    bool Replace(int iWhich, const std::string& strValue);
    bool Replace(int iWhich, int32 iValue);
    bool Replace(int iWhich, uint32 uiValue);
    bool Replace(int iWhich, int64 llValue);
    bool Replace(int iWhich, uint64 ullValue);
    bool Replace(int iWhich, bool bValue, bool bValueAgain);
    bool Replace(int iWhich, float fValue);
    bool Replace(int iWhich, double dValue);
    bool ReplaceWithNull(int iWhich);      // replace with a null value

private:
    GMRCJsonObject(GJson* pJsonData);

private:
	GJson* m_pJsonData;
	GJson* m_pExternJsonDataRef;
	GJson* m_pKeyTravers;
    const char* mc_pError;
    std::string m_strErrMsg;
#if __cplusplus < 201101L
    std::map<unsigned int, GMRCJsonObject*> m_mapJsonArrayRef;
    std::map<unsigned int, GMRCJsonObject*>::iterator m_array_iter;
    std::map<std::string, GMRCJsonObject*> m_mapJsonObjectRef;
    std::map<std::string, GMRCJsonObject*>::iterator m_object_iter;
#else
    std::unordered_map<unsigned int, GMRCJsonObject*> m_mapJsonArrayRef;
    std::unordered_map<std::string, GMRCJsonObject*>::iterator m_object_iter;
    std::unordered_map<std::string, GMRCJsonObject*> m_mapJsonObjectRef;
    std::unordered_map<unsigned int, GMRCJsonObject*>::iterator m_array_iter;
#endif
};
/*
#include <fstream>
#include <iostream>
#include <string>
#include <assert.h>
#include "CJsonObject.hpp"

#define FILEJSON "test.json"

using namespace std;


string readFile(string file)
{
ifstream infile;
infile.open(file.data());   //将文件流对象与文件连接起来
assert(infile.is_open());   //若失败,则输出错误消息,并终止程序运行
string str;
char c;
while (!infile.eof())
{
infile >> c;
str += c;
}
infile.close();             //关闭文件输入流
return str;
}
int main()
{

int iValue;
bool flag;
bool a=false;
std::string strValue;

neb::CJsonObject oJson(readFile(FILEJSON));
std::cout << oJson.ToString() << std::endl;
oJson["dynamic_loading"][0]["cmd"][0].Replace("cmd", 9999);
oJson["dynamic_loading"][0]["cmd"][0].Get("cmd", iValue);
std::cout << "iValue = " << iValue << std::endl;

ofstream out(FILEJSON);
//out << oJson.ToString();//无格式转换
out << oJson.ToFormattedString();//有格式转换
out.close();
}

*/
#endif /* __EAOSOFT_JETLEEX_JSON_OBJECT_20230517_142478_HXX__ */
