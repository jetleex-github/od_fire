#ifndef __EAOSOFT_MRC_JETLEEX_20170903_SYSTEM_LOG_HXX__
#define __EAOSOFT_MRC_JETLEEX_20170903_SYSTEM_LOG_HXX__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#ifdef _WIN32
#include "stdafx.h"
#else
#include <pthread.h>
#include <sys/time.h>
#include <unistd.h>
#endif
#include <fcntl.h>
#include <stdarg.h>
#include <thread>
#include <mutex>

#ifdef DB2LOG
class GMRCMySQL;
#endif
#ifdef LOG2WINDOW
class MainWindow;
#endif
#ifdef USED_ASYNC_LOG
typedef struct _tgaSEAOLogDataTask
{
	char sTime[40];
	char sDevGUID[40];
	char sTitle[120];
	char sText[32768];
}SEAOLogDataTask;
#include "gbase_object_store.h"
#include "gbase_stocker.h"
#endif
#ifdef USED_AES
#include <openssl/aes.h>
#endif
#ifdef USED_ASYNC_LOG
class GMRCSystemLog : public GMRCStocker
#else
class GMRCSystemLog
#endif
{
public:
	GMRCSystemLog(char*strBasePath, char* strPrefix);
	GMRCSystemLog();
	~GMRCSystemLog();
	
#ifdef USED_ASYNC_LOG
	int											OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* 毫秒 */);
	virtual int									DevInit(std::string strVideoFileName, std::string strVideoPath);
	virtual int									DevStart();
	virtual void								DevStop();
#else
	virtual int									OnInitialize(char* strBasePath,char* strPrefix);
#endif
	virtual void								OnUnInitialize();
	virtual void								OnLogText(const char* strTitle,char* strText,...);
	virtual void								OnLogDevText(const char* strTitle,const char* strDevGUID,char* strText,...);
	virtual void								OnLogString(char* strText);
	virtual void								OnLogData(const char* strTitle,unsigned char* pData,int nDataSize);
	virtual void								OnLog2File(const char* strTitle, char* strText, char* strSuffix = (char*)"usrlog", char* strExt = (char*)"txt",char* sUserFileName=NULL);
	char*                                       GetLastLogText() { return m_strUserLogText; };
    void                                        GetCurrentLogText(char* sOut,int nDoutSize);
	void										SetBaseInfo(char*strBasePath,char* strPrefix);
private:
	void										OnCheckLogFile();	
private:
	char										m_strBasePath[200];
	char	 									m_strPrefix[8];
	char										m_strUserLogText[32768];
	char										m_strFileName[400];
private:
	FILE*										m_fpLog;
	long										m_lUserLogTextCount;
public:
  struct tm										m_oTM;      
  struct tm										m_oUserTM;      
private:
#ifdef _WIN32
	struct tm									m_oSysTV;
	struct tm									m_oUserTV;
#else
	struct timeval 								m_oSysTV;  
	struct timeval								m_oUserTV;
	pthread_mutex_t 							_rlock;
#endif
#ifdef _WIN32
public:
	HWND										m_hMainWnd;
	int											m_nOutputText;
#endif
private:
#ifdef USED_ASYNC_LOG
	GBaseObjectStore<SEAOLogDataTask>			m_oLogDatas;
protected:
	virtual int 								OnProcesserCenter();
#endif
	std::mutex									m_oMutexLogData;
public:
	static int 									OnCreatDir(char *pDir);/* 创建一个多级目录 */
	static bool									OnDirExists(char *dir);
	static int									OnRemoveDir(std::string dir_full_path);
	static bool									OnRemoveFile(std::string file_name);
	static char*								FormatPath2Unix(char* sPath);/* 把目录的格式换算成Unix的格式 */
	static char*								GetFullFilePath(char *strFileName);/* 取得文件的路径 */
	static char*								GetFullFileName(char *strFileName,bool bNoExt);/* 取得文件的m名称 */
	static char*								GetFullFileExt(char *strFileName,bool bincludedot);
	static char*								GetFullFileExtX(char *strFileName,bool bincludedot,char* sOut,int nOutSize);
	static int 									is_utf8_special_byte(unsigned char c);
	static int 									is_utf8_code(const char* str,int nsize);
	static int 									is_gb2312_code(const char* str,int nsize);
	static int 									is_big5_code(const char* str,int nsize);
	static std::wstring							eaosoft_to_wstring(const std::string &str);
	static std::string							eaosoft_to_string(const std::wstring &wstr);
	static int									getBinary2HexText(unsigned char* sData,int nDataSize,char* sOut);
public:
	static void lTrim(char * str);//去除开头的空格
	static void rTrim(char * str);//去除末尾的空格
	static void Trim(char * str);
	static void TrimEx(char *pstr, char rmchr);////从pstr中删除所有rmchar字符
	static std::string& lTrim(std::string   &ss);
	static std::string& rTrim(std::string   &ss);
	static std::string& Trim(std::string   &st);
	static std::string LTrim(const std::string& str);
	static std::string RTrim(const std::string& str);
	static std::string Trim(const std::string& str);
public:
#ifdef _WIN32
	static void									EAOSoftCharCopy(wchar_t* src, char* dst, int ndstSize);
#endif
	static void									EAOSoftCharCopy(char* src,char* dst,int ndstSize);
	static void									EAOSoftCharCopy(const std::string& src, char* dst, int ndstSize);
	static void									EAOSoftCharCate(char* src,char* dst,int ndstSize);
	static char*								OnGetCurrentPath();
	static char*								GetCurrentDataTime(bool bStandFormat = true, bool bMilliseconds=false);
	static char*								GetCurrentSecond(int bIncludeMicrosecond, char* xSeparator);
	static void 								GetXDateTime(int* pYear = NULL, int* pMonth = NULL, int* pDay = NULL, int* pHour = NULL, int* pMin = NULL, int* pSec = NULL);
	static char*								GetUserArchiveFileName(char* sPrefix = (char*)"EAOSoft", char* sExt = NULL, int nLen = 6, int nYMD = 1);
	static char*								GetUserArchivePath(char* sArchiveFileName, char* sBasePath = NULL);
	static double								OnTickCount(void);
	static double								OnTickCountUsec(void);
	static bool									FileExist(const char* s);
	static double								GetDiffSecond(char* sYear,char* sMonth,char* sDay,char* sHour,char* sMinute,char* sSecond= (char*)"0");
	static std::string							RGXTextReplace(std::string str, const std::string& pattern, const std::string& to);
	static std::string							STLTextReplace(std::string str, const std::string& from, const std::string& to);
	static void									GetByteSizeCaption(char* sOut,int nOutSize, int64_t total, const char* sTail="Bps/s");
	static char*								GetByteSizeCaption(int64_t total, const char* sTail = "Bps/s");
	static std::string							GetUUID(char* sPrefix=NULL,char* sSuffix=NULL);
	static std::string							generateRandomString(size_t length);
public:
	static int									OnEAOSoftHexCharValue(char c);
	static int									OnEAOSoftHex2Binary(char* sHexText, unsigned char* sData, int nDataSize);
	static int									OnEAOSoftBinary2Hex(unsigned char* sData, int nDataSize, char* sHexText, int nTextSize);
	static unsigned int							OnEAOSoftHex2integer(char* sHexText, int nSort=0);
public:
	#ifdef DB2LOG
	GMRCMySQL*									m_pDBConn;
	int													OnSetDB(GMRCMySQL* o);
	#endif
#ifdef LOG2WINDOW
        MainWindow*                                                              m_pMainWindow;

#endif
public:
#ifdef USED_CRYPTOPP//Create BY JetLeex 2024-01-20采用AES-Base64加解密，与Java通信，
	static std::string encryptAESECBBase64(const std::string& plaintext, const std::string& key);
	static std::string decryptAESECBBase64(const std::string& ciphertext, const std::string& key); 	
#endif
#ifdef USED_AES
	static int									AES128Encrypt(const unsigned char * sKey, const unsigned char* inText, int inSize, unsigned char* outText, int outSize);
	static int									AES128Decrypt(const unsigned char * sKey, const unsigned char* inText, int inSize, unsigned char* outText, int outSize);
#endif
	static int									ZBase64Encode(const unsigned char* inData, int inDataSize,char* sOutData,int nOutDataSize);
	static int									ZBase64Decode(const unsigned char* inData, int inDataSize, char* sOutData, int nOutDataSize);
	static int									EAOSoftRandNumber(int max, int min);
	static int									EAOSoftRandNumberNoInit(int max, int min);
	static int									EncodeBase64File2Buffer(const char* strFileName, char* sOutData, int nOutDataSize);
	static int									GetEncodeBase64Size(int n);
	static std::wstring							stringToWstring(const std::string& str);
	static std::string							wstringToString(const std::wstring& wstr);


public://标准C实现一个简单的INI配置文件读写库 Create BY JetLeeX 2024-11-20
	static char *eao_ini_value_trim(char *str);
	static int eao_ini_value_read(const char *filename, const char *section, const char *key, char *value, size_t value_size);
	static int eao_ini_value_write(const char *filename, const char *section, const char *key, const char *value);
};
#endif//__EAOSOFT_MRC_JETLEEX_20170903_SYSTEM_LOG_HXX__


