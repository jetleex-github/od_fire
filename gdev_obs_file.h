#ifndef __EAOSOFT_JETLEEX_OBS_FILES_MANAGER_20231204_112978_HXX__
#define __EAOSOFT_JETLEEX_OBS_FILES_MANAGER_20231204_112978_HXX__

/* c++ 实现华为云对象存储上传数据 */
/* 目的：方便某些不能使用官方SDK的地方 */
/*
CentOS 7下安装boost
yum install boost
yum install boost-devel
yum install boost-doc

g++ b.cpp -g -o b -lboost_thread

-lcrypto -lcurl -lboost_system
*/
#include <vector>
#include <string>
#include <curl/curl.h>
#include <curl/easy.h>
#include <boost/thread/thread.hpp>
 
//Access Key ID
#define OBS_AK			"THSUD2P8LG7ANLLJWIC6"
//Secret Access Key
#define OBS_SK			"02CAw2AS8VGUROTRf9uxrO3WIMDttSsLhrrA7OBz"
//OBS存储地址       Bucket域名(外网访问 )
#define OBS_URL			"http://100.123.136.65:80"//Bucket域名(VPC内网访问) http://jiangsu-10.zos.ctyun.cn
 
class InitCurlClass
{
public:
	static InitCurlClass& Instance()
	{
		static InitCurlClass obj;
		return obj;
	}
 
private:
	InitCurlClass()
	{
		curl_global_init(CURL_GLOBAL_ALL);
	}
 
	~InitCurlClass()
	{
		curl_global_cleanup();
	}
};
 
class GMRCOBSFileManager
{
	struct http_req_t
	{
		char* head;
		char* tail;
	};
 
public:
	GMRCOBSFileManager();
	~GMRCOBSFileManager();
	bool UploadImage(std::string path, const char* data, size_t len);
	bool Reinit(std::string& url, std::string& bucket, std::string akey = OBS_AK, std::string skey = OBS_SK);
	void Release();
 
private:
	static size_t WriteDataCallback(void *buffer, size_t size, size_t nmemb, void *data);
	static size_t ReadDataCallback(void *buffer, size_t size, size_t nmemb, void *data);
	
	std::string GetFormatDate();
	std::string GetAuth(std::string& path, std::string& date, std::string type);
	
	bool  UploadData(std::string& url, std::vector<std::string>& header, const char* data, size_t len);
 
private:
	//boost::recursive_mutex	m_Mutex;
	std::string							m_AccessKey;
	std::string							m_SecretKey;
	std::string							m_StoreUrl;
	std::string							m_BucketName;
		
	bool										m_Valied;
public:
	static bool 						HmacSha1(std::string& key, std::string& data, std::string* digest);
	static bool 						Base64Encode(std::string * outPut, const std::string & inPut);
	static bool 						Base64Decode(std::string * outPut, const std::string & inPut);	
};
#endif///__EAOSOFT_JETLEEX_OBS_FILES_MANAGER_20231204_112978_HXX__

