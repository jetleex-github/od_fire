#include "stdafx.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <iostream>
#include <string>
#include <fstream>
#include <math.h>
#ifdef _WIN32
    #include <iostream>
    #include <windows.h>
    #include <io.h>
    #include "time.h"
#else
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cstdio>

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <dirent.h>
#endif // _WIN32
#include "gbase_log.h"

#ifdef DB2LOG
#include "gbase_mysql.h"
#endif
#ifdef LOG2WINDOW
#include <QApplication>
#include "mainwindow.h"
#endif

#ifdef USED_CRYPTOPP
#include <iostream>
#include <cryptopp/aes.h>
#include <cryptopp/modes.h>
#include <cryptopp/filters.h>
#include <cryptopp/base64.h>
//安装：sudo apt install libcrypto++-dev
//编译：-lcryptopp
//-L/usr/lib/aarch64-linux-gnu/
#endif

#include <iostream>
#include <string>
#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
// 使用 C++11 标准库进行宽字符串到 UTF-8 的转换
//Windows:更改系统语言设置:
//
//进入 "设置" > "时间和语言" > "区域和语言"。
//在 "首选语言" 下，添加您需要的语言并将其拖到首选位置。
//单击 "选项"，检查是否安装了适当的语言包。
//设置 locale（C++）:
//
//在 C++ 中，您可以使用 _wsetlocale 来设置 locale。例如，设置 UTF - 8 locale 的代码如下：
//_wsetlocale(LC_ALL, L".UTF8");

//Linux:
//安装语言包:
//
//在终端中，使用包管理器安装适当的语言包。例如，在 Ubuntu 中，使用以下命令安装中文语言包：
//sudo apt - get install language - pack - zh - hans
//设置 locale（C++） :
//
//    在 C++ 中，使用 std::locale 来设置 locale。例如，设置 UTF - 8 locale 的代码如下：
//    std::locale::global(std::locale("en_US.utf8"));


#ifdef _WIN32
#ifdef _UNICODE
std::wstring GMRCSystemLog::stringToWstring(const std::string& str)
{
    static std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    return conv.from_bytes(str);
}

std::string GMRCSystemLog::wstringToString(const std::wstring& wstr)
{
    static std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
    return conv.to_bytes(wstr);
}
#endif
#endif
GMRCSystemLog::GMRCSystemLog()
{
    m_fpLog = NULL;
    memset(m_strBasePath,0,sizeof(m_strBasePath));
    memset(m_strPrefix,0,sizeof(m_strPrefix));
#ifndef _WIN32
    pthread_mutex_init(&_rlock, NULL); 
    memset(&m_oSysTV,0,sizeof(m_oSysTV));
    memset(&m_oTM,0,sizeof(m_oTM));
#else
    snprintf(m_strBasePath,sizeof(m_strBasePath),"./logs/");
    strcpy(m_strPrefix,"xjet");
#endif
    #ifdef DB2LOG
    m_pDBConn = NULL;
    #endif
    #ifdef LOG2WINDOW
    m_pMainWindow = NULL;
    #endif
    memset(m_strUserLogText,0,sizeof(m_strUserLogText));
    memset(m_strFileName,0,sizeof(m_strFileName));
#ifdef _WIN32
    m_hMainWnd = NULL;
#else
	setenv("TZ", "Asia/Shanghai", 1);
	tzset();
#endif
    m_lUserLogTextCount = 0;

}
GMRCSystemLog::GMRCSystemLog(char*strBasePath, char* strPrefix)
{
    m_fpLog = NULL;
    memset(m_strBasePath, 0, sizeof(m_strBasePath));
    memset(m_strPrefix, 0, sizeof(m_strPrefix));
#ifndef _WIN32
    pthread_mutex_init(&_rlock, NULL);
    memset(&m_oSysTV, 0, sizeof(m_oSysTV));
    memset(&m_oTM, 0, sizeof(m_oTM));
#else
    snprintf(m_strBasePath, sizeof(m_strBasePath), "./logs/");
    strcpy(m_strPrefix, "xjet");
#endif
#ifdef DB2LOG
    m_pDBConn = NULL;
#endif
#ifdef LOG2WINDOW
    m_pMainWindow = NULL;
#endif
    memset(m_strUserLogText, 0, sizeof(m_strUserLogText));
    memset(m_strFileName, 0, sizeof(m_strFileName));
#ifdef _WIN32
    m_hMainWnd = NULL;
	m_nOutputText = 0;
#else
	setenv("TZ", "Asia/Shanghai", 1);
	tzset();
#endif
    EAOSoftCharCopy(strBasePath, m_strBasePath, sizeof(m_strBasePath));
    EAOSoftCharCopy(strPrefix, m_strPrefix, sizeof(m_strPrefix));
}
GMRCSystemLog::~GMRCSystemLog()
{
    OnUnInitialize();
#ifndef _WIN32
    pthread_mutex_destroy(&_rlock);
#endif
    #ifdef DB2LOG
    if(m_pDBConn!=NULL)
        delete m_pDBConn;
        m_pDBConn  =NULL;
    #endif
}
#ifdef DB2LOG
int GMRCSystemLog::OnSetDB(GMRCMySQL* o)
{
    if(o==NULL)
        return -1;
    m_pDBConn = new     GMRCMySQL();
    if(m_pDBConn->OnInitialize(o->m_strDBServerName,o->m_strDBUserName,o->m_strDBPassword,o->m_strDBServiceName,o->m_nDBPort)>0)
        m_pDBConn->OnStart();
    else
        return -2;
    return 1;    
}
#endif
double GMRCSystemLog::OnTickCountUsec(void)
{
#ifdef _WIN32
    return (double)::GetTickCount64();
#else
    struct timeval t;
    gettimeofday(&t, 0);
    return t.tv_sec*1000*1000 + t.tv_usec;
#endif
}
void GMRCSystemLog::OnLog2File(const char* strTitle, char* strText, char* strSuffix, char* strExt, char* sUserFileName)
{
    struct tm    oTM;
    char        strFileName[300];
    FILE*        fp;

    if (strText == NULL)
        return;
    struct tm *ptr;
    time_t rawtime;
    time(&rawtime);
    ptr = localtime(&rawtime);

    memcpy(&oTM, ptr, sizeof(struct tm));

    if (m_strBasePath[0] == 0)
        strcpy(m_strBasePath, "./logs");
    memset(strFileName, 0, sizeof(strFileName));
#ifdef _WIN32
    snprintf(strFileName, sizeof(strFileName), "%s\\%04d\\%02d\\%02d\\", m_strBasePath, oTM.tm_year + 1900, oTM.tm_mon + 1, oTM.tm_mday);
#else
    snprintf(strFileName, sizeof(strFileName), "%s/%04d/%02d/%02d/", m_strBasePath, oTM.tm_year + 1900, oTM.tm_mon + 1, oTM.tm_mday);
#endif
    if (!OnDirExists(strFileName))//文件夹不存在
        OnCreatDir(strFileName);
    if (strSuffix == NULL)strSuffix = (char*)"_usrlog";
    if (strExt == NULL)strExt = (char*)"txt";
#ifdef _WIN32
    snprintf(strFileName, sizeof(strFileName), "%s\\%04d\\%02d\\%02d\\%s%04d%02d%02d%02d%02d%02d_%s.%s", m_strBasePath, oTM.tm_year + 1900, oTM.tm_mon + 1, oTM.tm_mday, m_strPrefix, oTM.tm_year + 1900, oTM.tm_mon + 1, oTM.tm_mday, oTM.tm_hour, oTM.tm_min,oTM.tm_sec, strSuffix, strExt);
#else
    snprintf(strFileName, sizeof(strFileName), "%s/%04d/%02d/%02d/%s%04d%02d%02d%02d%02d%02d_%s.%s", m_strBasePath, oTM.tm_year + 1900, oTM.tm_mon + 1, oTM.tm_mday, m_strPrefix, oTM.tm_year + 1900, oTM.tm_mon + 1, oTM.tm_mday, oTM.tm_hour, oTM.tm_min, oTM.tm_sec, strSuffix, strExt);
#endif
    fp = fopen(strFileName, "wb");
    if (fp == NULL)
        return;
    if (strTitle != NULL)
    {
        fwrite(strTitle, 1, strlen(strTitle), fp);
        fwrite("\r\n", 1, 2, fp);
    }
    fwrite(strText, 1, strlen(strText), fp);
    fclose(fp);
    if (sUserFileName != NULL)
        strcpy(sUserFileName, strFileName);
}
char* GMRCSystemLog::GetByteSizeCaption(int64_t total,const char* sTail)
{
    static char sInfo[200];
    if (total > 1073741824)
    {
        if (sTail == NULL)
            snprintf(sInfo, sizeof(sInfo), "%3.2fG", ((double)total) / 1073741824.0);
        else
            snprintf(sInfo, sizeof(sInfo), "%3.2fG%s", ((double)total) / 1073741824.0, sTail);
        return sInfo;
    }
    if (total > 1048576)
    {
        if (sTail == NULL)
            snprintf(sInfo, sizeof(sInfo), "%3.2fM", ((double)total) / 1048576.0);
        else
            snprintf(sInfo, sizeof(sInfo), "%3.2fM%s", ((double)total) / 1048576.0, sTail);
        return sInfo;
    }
    if (total > 1024)
    {
        if (sTail == NULL)
            snprintf(sInfo, sizeof(sInfo), "%3.2fK", ((double)total) / 1024.0);
        else
            snprintf(sInfo, sizeof(sInfo), "%3.2fK%s", ((double)total) / 1024.0, sTail);
        return sInfo;
    }
    if (sTail == NULL)
        snprintf(sInfo, sizeof(sInfo), "%3.2f", ((double)total));
    else
        snprintf(sInfo, sizeof(sInfo), "%3.2f%s", ((double)total), sTail);
    return sInfo;
}
void GMRCSystemLog::GetByteSizeCaption(char* sOut, int nOutSize, int64_t total,const char* sTail)
{
    if (total > 1073741824)
    {
        if (sTail == NULL)
            snprintf(sOut, nOutSize, "%3.2fG", ((double)total) / 1073741824.0);
        else
            snprintf(sOut, nOutSize, "%3.2fG%s", ((double)total) / 1073741824.0, sTail);
        return;
    }
    if (total > 1048576)
    {
        if (sTail == NULL)
            snprintf(sOut, nOutSize, "%3.2fM", ((double)total) / 1048576.0);
        else
            snprintf(sOut, nOutSize, "%3.2fM%s", ((double)total) / 1048576.0, sTail);
        return;
    }
    if (total > 1024)
    {
        if (sTail == NULL)
            snprintf(sOut, nOutSize, "%3.2fK", ((double)total) / 1024.0);
        else
            snprintf(sOut, nOutSize, "%3.2fK%s", ((double)total) / 1024.0, sTail);
        return;
    }
    if (sTail == NULL)
        snprintf(sOut, nOutSize, "%3.2f", ((double)total));
    else
        snprintf(sOut, nOutSize, "%3.2f%s", ((double)total), sTail);
}
double GMRCSystemLog::GetDiffSecond(char* pYear,char* pMonth,char* pDay,char* pHour,char* pMinute,char* pSec)
{
    /*
    struct timeval      xtv;
    struct tm            xtm;



    gettimeofday(&xtv, NULL);
    memcpy(&xtm,localtime(&xtv.tv_sec),sizeof(xtm));

    if(pYear!=NULL)(*pYear)=xtm.tm_year+1900;
    if(pMonth!=NULL)(*pMonth)=xtm.tm_mon+1;
    if(pDay!=NULL)(*pDay)=xtm.tm_mday;
    if(pHour!=NULL)(*pHour)=xtm.tm_hour;
    if(pMinute!=NULL)(*pMinute)=xtm.tm_min;
    if(pSec!=NULL)(*pSec)=xtm.tm_sec;
    return difftime(xtv, start_t);
    */
    return 0;
}
double GMRCSystemLog::OnTickCount(void)
{
#ifdef _WIN32
    return (double)::GetTickCount64();/* 检索自系统启动以来已用过的毫秒数。 */
    /* 返回一个unsigned __int64，最大为0xFFFFFFFFFFFFFFFF秒，约为 5.8亿年。再也不用担心计时重新归零的问题了。 */
#else
    struct timeval t;
    gettimeofday(&t, 0);
    return t.tv_sec*1000 + 1E-3 * t.tv_usec;
#endif
}

void GMRCSystemLog::OnLogData(const char* strTitle, unsigned char* pData, int nDataSize)
{
    std::unique_lock<std::mutex> lock(m_oMutexLogData);
	#ifdef USED_ASYNC_LOG
	SEAOLogDataTask*                pTask;

	pTask = m_oLogDatas.GetFree(sizeof(SEAOLogDataTask));
	if (pTask == NULL)return;
	SYSTEMTIME	ost;
	char        strInfo[200];
	int         m, n;

	memset(pTask,0, sizeof(SEAOLogDataTask));
	if (nDataSize >= 4096)nDataSize = 4096;
	::GetLocalTime(&ost);
	snprintf(pTask->sTime, sizeof(pTask->sTime), "%02d:%02d.%03d.%ld    ", ost.wMinute, ost.wSecond, ost.wMilliseconds, m_lUserLogTextCount++);// m_oUserTM.tm_min, m_oUserTM.tm_sec, ::GetCurrentThreadId());//::GetTickCount()
	for (m = 0; m < nDataSize;m+=16)
	{
		for (n = m; n < (m + 8); n++)
		{
			if (n >= nDataSize)break;
			sprintf(strInfo, "%02X ", pData[n]);
			strcat(pTask->sText, strInfo);
		}
		strcat(pTask->sText, "  ");
		for (; n < (m + 16); n++)
		{
			if (n >= nDataSize)break;
			sprintf(strInfo, "%02X ", pData[n]);
			strcat(pTask->sText, strInfo);
		}
		strcat(pTask->sText, "\r\n");
	}
	strcat(pTask->sText, "\r\n");
	snprintf(pTask->sTitle, sizeof(pTask->sTitle), strTitle);

	m_oLogDatas.SetUsed(pTask);
	RequestObjectDetect();
#else
    OnCheckLogFile();
    if (m_fpLog != NULL && pData != NULL && nDataSize > 0)
    {
        char        strInfo[200];
        int         m, n;

		#ifdef _WIN32
        sprintf(strInfo, "%02d:%02d.%06d.%ld    ", m_oUserTM.tm_min, m_oUserTM.tm_min,::GetTickCount(), m_lUserLogTextCount++);
		#else
        sprintf(strInfo, "%02d:%02d.%04ld.%ld    ", m_oUserTM.tm_min, m_oUserTM.tm_min, m_oUserTV.tv_usec, m_lUserLogTextCount++);
		#endif
        fwrite(strInfo, 1, strlen(strInfo), m_fpLog);
        fwrite(strTitle, 1, strlen(strTitle), m_fpLog);
        fwrite("\r\n", 1, 2, m_fpLog);

		#if (defined _DEBUG) || (defined _WIN32)
        std::cout << strInfo << strTitle << std::endl;
		#endif
        for (m = 0; m < nDataSize;m+=16)
        {
            for (n = m; n < (m + 8); n++)
            {
                if (n >= nDataSize)break;
                sprintf(strInfo, "%02X ", pData[n]);
                //sprintf(strInfo,"[%d,%d]%02X ",n,m,pData[n]);
                fwrite(strInfo, 1, 3, m_fpLog);
				#if(defined _DEBUG) || (defined _WIN32)
                std::cout << strInfo;
				#endif
            }
			#if (defined _DEBUG) || (defined _WIN32)
            std::cout << "  ";
			#endif
            fwrite("  ", 1, 2, m_fpLog);
            for (; n < (m + 16); n++)
            {
                if (n >= nDataSize)break;
                sprintf(strInfo, "%02X ", pData[n]);
                fwrite(strInfo, 1, 3, m_fpLog);
				#if (defined _DEBUG) || (defined _WIN32)
                std::cout << strInfo;
				#endif
            }
            fwrite("\r\n", 1, 2, m_fpLog);
			#if (defined _DEBUG) || (defined _WIN32)
            std::cout << std::endl;
			#endif
            m = m + 16;
        }
        fwrite("\r\n", 1, 2, m_fpLog);
		#if (defined _DEBUG) || (defined _WIN32)
        std::cout << std::endl;
		#endif
        fflush(m_fpLog);
	}
#endif
}
void GMRCSystemLog::OnLogString(char* strText)
{
    std::unique_lock<std::mutex> lock(m_oMutexLogData);
#ifdef USED_ASYNC_LOG
    SEAOLogDataTask*                pTask;

    pTask = m_oLogDatas.GetFree(sizeof(SEAOLogDataTask));
    if (pTask == NULL)return;
#ifdef _WIN32
    SYSTEMTIME ost;
    ::GetLocalTime(&ost);
    snprintf(pTask->sTime, sizeof(pTask->sTime), "%02d:%02d.%03d.%ld    ", ost.wMinute, ost.wSecond, ost.wMilliseconds, m_lUserLogTextCount++);// m_oUserTM.tm_min, m_oUserTM.tm_sec, ::GetCurrentThreadId());//::GetTickCount()
#else
    snprintf(pTask->sTime, sizeof(pTask->sTime), "%02d:%02d.%04ld.%ld    ", m_oUserTM.tm_min, m_oUserTM.tm_sec, m_oUserTV.tv_usec, m_lUserLogTextCount++);
#endif
    snprintf(pTask->sText, sizeof(pTask->sText), strText);
    m_oLogDatas.SetUsed(pTask);
    RequestObjectDetect();
#else
    OnCheckLogFile();
    if (m_fpLog != NULL)
    {
        char        strInfo[200];
#ifdef _WIN32
        sprintf(strInfo, "%02d:%02d.%06d    ", m_oUserTM.tm_min, m_oUserTM.tm_sec,::GetTickCount());
#else
        sprintf(strInfo, "%02d:%02d.%04ld    ", m_oUserTM.tm_min, m_oUserTM.tm_sec, m_oUserTV.tv_usec);
#endif
        fwrite(strInfo, 1, strlen(strInfo), m_fpLog);
        fwrite(strText, 1, strlen(strText), m_fpLog);
        fwrite("\r\n", 1, 2, m_fpLog);
        fflush(m_fpLog);

		#ifdef _WIN32
        if (m_hMainWnd != NULL)
            SendMessage(m_hMainWnd, WM_USER + 101, (WPARAM)strInfo, (LPARAM)strText);
		#endif
		#if (defined _DEBUG) || (defined _WIN32)
        std::cout << strInfo << strText << std::endl;
		#endif
    }

#ifdef DB2LOG
    if (m_pDBConn != NULL)
        m_pDBConn->OnDBExecuteSQLEx("INSERT INTO mad_prj_log_sys(Content)VALUES('%s')", "", strText);
#endif
#endif
}
void GMRCSystemLog::OnLogDevText(const char* strTitle, const char* strDevGUID, char* strText, ...)
{
    std::unique_lock<std::mutex>    lock(m_oMutexLogData);
    va_list                            args;
#ifdef USED_ASYNC_LOG
	if (CheckFinish())return;
    SEAOLogDataTask*                pTask;

    pTask = m_oLogDatas.GetFree(sizeof(SEAOLogDataTask));
    if (pTask == NULL)return;
    va_start(args, strText);
    vsprintf(pTask->sText, strText, args);
    va_end(args);
    #ifdef _WIN32
    SYSTEMTIME ost;
    ::GetLocalTime(&ost);
    snprintf(pTask->sTime, sizeof(pTask->sTime), "%02d:%02d.%03d    ", ost.wMinute, ost.wSecond, ost.wMilliseconds);// m_oUserTM.tm_min, m_oUserTM.tm_sec, ::GetCurrentThreadId());//::GetTickCount()
    #else
    snprintf(pTask->sTime, sizeof(pTask->sTime), "%02d:%02d.%04ld    ", m_oUserTM.tm_min, m_oUserTM.tm_sec, m_oUserTV.tv_usec);
    #endif
    snprintf(pTask->sTitle, sizeof(pTask->sTitle), strTitle);
    snprintf(pTask->sDevGUID, sizeof(pTask->sDevGUID), strDevGUID);
    m_oLogDatas.SetUsed(pTask);
    RequestObjectDetect();
#else
    char        strInfo[200];
    char        szText[8196];

    memset(szText, 0, sizeof(szText));
    //=======================================================
    va_start(args, strText);
    vsprintf(szText, strText, args);
    va_end(args);
    //=======================================================
    OnCheckLogFile();
    if (m_fpLog != NULL)
    {
#ifdef _WIN32
        sprintf(strInfo, "%02d:%02d.%06d    ", m_oUserTM.tm_min, m_oUserTM.tm_sec, ::GetTickCount());
#else
        sprintf(strInfo, "%02d:%02d.%04ld    ", m_oUserTM.tm_min, m_oUserTM.tm_sec, m_oUserTV.tv_usec);
#endif
        fwrite(strInfo, 1, strlen(strInfo), m_fpLog);
        fwrite(strTitle, 1, strlen(strTitle), m_fpLog);
        fwrite("    ", 1, 4, m_fpLog);
        fwrite(szText, 1, strlen(szText), m_fpLog);
        fwrite("\r\n", 1, 2, m_fpLog);
        fflush(m_fpLog);
#if (defined _DEBUG) || (defined _WIN32)
        std::cout << strInfo << "[" << strDevGUID << "]" << strTitle << "    " << szText << std::endl;
#endif
}


#ifdef DB2LOG
    if (m_pDBConn != NULL)
        m_pDBConn->OnDBExecuteSQLEx("INSERT INTO mad_prj_log_sys(DevUID,Caption,Content)VALUES('%s','%s','%s')", strDevGUID, strTitle, szText);
#endif
#endif
}
void GMRCSystemLog::OnLogText(const char* strTitle, char* strText, ...)
{
	
    std::unique_lock<std::mutex>    lock(m_oMutexLogData);
    va_list                            args;
	#ifdef USED_ASYNC_LOG
	if (CheckFinish())return;
    SEAOLogDataTask*                pTask;
    pTask = m_oLogDatas.GetFree(sizeof(SEAOLogDataTask));
    if (pTask == NULL)return;
    va_start(args, strText);
    vsprintf(pTask->sText, strText, args);
    va_end(args);
    #ifdef _WIN32
    SYSTEMTIME ost;
    ::GetLocalTime(&ost);
    snprintf(pTask->sTime,sizeof(pTask->sTime), "%02d:%02d.%03d.%ld    ", ost.wMinute, ost.wSecond, ost.wMilliseconds, m_lUserLogTextCount++);// m_oUserTM.tm_min, m_oUserTM.tm_sec, ::GetCurrentThreadId());//::GetTickCount()
	if (m_nOutputText)
	{
		OutputDebugStringA("\r\n");
		OutputDebugStringA(pTask->sTime);
		OutputDebugStringA("    ");
		OutputDebugStringA(strTitle);
		OutputDebugStringA("    ");
		OutputDebugStringA(pTask->sText);
	}
    #else
    snprintf(pTask->sTime,sizeof(pTask->sTime), "%02d:%02d.%04ld.%ld    ", m_oUserTM.tm_min, m_oUserTM.tm_sec, m_oUserTV.tv_usec, m_lUserLogTextCount++);
    #endif
    snprintf(pTask->sTitle, sizeof(pTask->sTitle), strTitle);
    m_oLogDatas.SetUsed(pTask);
#ifdef DEBUG_LOG_STDCOUT
    std::cout<< pTask->sTime <<"    "<< pTask->sTitle <<"    "<< pTask->sText <<std::endl;
#endif
    RequestObjectDetect();
#else
    char                            strInfo[200];

    memset(m_strUserLogText, 0, sizeof(m_strUserLogText));
    //=======================================================
    va_start(args, strText);
    vsprintf(m_strUserLogText, strText, args);
    va_end(args);
    //=======================================================
    OnCheckLogFile();
    if (m_fpLog != NULL)
    {
        #ifdef _WIN32
        SYSTEMTIME ost;
        ::GetLocalTime(&ost);
        sprintf(strInfo, "%02d:%02d.%03d    ",ost.wMinute, ost.wSecond, ost.wMilliseconds);// m_oUserTM.tm_min, m_oUserTM.tm_sec, ::GetCurrentThreadId());//::GetTickCount()
        #else
        sprintf(strInfo, "%02d:%02d.%04ld    ", m_oUserTM.tm_min, m_oUserTM.tm_sec, m_oUserTV.tv_usec);
        #endif
        fwrite(strInfo, 1, strlen(strInfo), m_fpLog);

        fwrite(strTitle, 1, strlen(strTitle), m_fpLog);
        fwrite("    ", 1, 4, m_fpLog);
        fwrite(m_strUserLogText, 1, strlen(m_strUserLogText), m_fpLog);
        fwrite("\r\n", 1, 2, m_fpLog);
        fflush(m_fpLog);
        #ifdef _WIN32
        if (m_hMainWnd != NULL)
            SendMessage(m_hMainWnd, WM_USER + 101, (WPARAM)strTitle, (LPARAM)m_strUserLogText);
        #endif
        #ifdef DEBUG_LOG_STDCOUT    
        std::cout << strInfo << strTitle << "    " << m_strUserLogText << std::endl;
        #endif
    }


    #ifdef DB2LOG
    if (m_pDBConn != NULL)
        m_pDBConn->OnDBExecuteSQLEx("INSERT INTO mad_prj_log_sys(Caption,Content)VALUES('%s','%s')", strTitle, szText);
    #endif
#endif

}
char* GMRCSystemLog::GetCurrentDataTime(bool bStandFormat,bool bMilliseconds)
{
    static char sTime[80];
#ifdef _WIN32
    SYSTEMTIME ost;
    ::GetLocalTime(&ost);
	if (bMilliseconds)
	{
		if (bStandFormat)
			sprintf(sTime, "%04d-%02d-%02d %02d:%02d:%02d.%03d", ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond, ost.wMilliseconds);
		else
			sprintf(sTime, "%04d%02d%02d%02d%02d%02d%03d", ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond, ost.wMilliseconds);
	}
	else
	{
		if (bStandFormat)
			sprintf(sTime, "%04d-%02d-%02d %02d:%02d:%02d", ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond);
		else
			sprintf(sTime, "%04d%02d%02d%02d%02d%02d", ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond);
	}
#else
    struct timeval    xtv;
    struct tm                xtm;

    memset(sTime, 0, sizeof(sTime));
    gettimeofday(&xtv, NULL);
    memcpy(&xtm, localtime(&xtv.tv_sec), sizeof(xtm)); /*获取GMT时间*/

    if (bStandFormat)
        sprintf(sTime, "%04d-%02d-%02d %02d:%02d:%02d", xtm.tm_year + 1900, xtm.tm_mon + 1, xtm.tm_mday, xtm.tm_hour, xtm.tm_min, xtm.tm_sec);
    else
        sprintf(sTime, "%04d%02d%02d%02d%02d%02d", xtm.tm_year + 1900, xtm.tm_mon + 1, xtm.tm_mday, xtm.tm_hour, xtm.tm_min, xtm.tm_sec);
#endif
    return sTime;
}
#include <iostream>
#include <string>
#include <random>
std::string GMRCSystemLog::generateRandomString(size_t length)
{
	const std::string rxx_chars =
		"abcdefghijklmnopqrstuvwxyz"
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"0123456789";

	std::random_device rd;  // 随机设备，用于获取种子
	std::mt19937 generator(rd());  // 使用随机设备初始化随机数生成器
	std::uniform_int_distribution<> distribution(0, rxx_chars.size() - 1);  // 定义分布范围

	std::string random_string;
	for (size_t i = 0; i < length; ++i) 
		random_string += rxx_chars[distribution(generator)];  // 根据随机生成的索引获取字符
	

	return random_string;
}
std::string	GMRCSystemLog::GetUUID(char* sPrefix, char* sSuffix)
{
	char		sText[200];

	memset(sText,0,sizeof(sText));
	// 获取当前时间点
	std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
	std::chrono::nanoseconds nanoseconds = std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch());
	if(sPrefix == NULL && sSuffix == NULL)
		snprintf(sText,sizeof(sText),"%lld", nanoseconds.count());
	else if(sPrefix != NULL && sSuffix == NULL)
		snprintf(sText,sizeof(sText),"%s%lld", sPrefix, nanoseconds.count());
	else if(sPrefix == NULL && sSuffix != NULL)
		snprintf(sText,sizeof(sText),"%lld%s", nanoseconds.count(), sSuffix);
	else
		snprintf(sText,sizeof(sText),"%s%lld%s", sPrefix, nanoseconds.count(), sSuffix);
	return std::string(sText);
}
char* GMRCSystemLog::GetUserArchiveFileName(char* strPrefix, char* sExt, int nLen, int nYMD)
{
#ifdef _WIN32
    ULARGE_INTEGER    fTime1;/*FILETIME*/
    ULARGE_INTEGER    fTime2;/*FILETIME */
    static char        strFileName[MAX_PATH];
    SYSTEMTIME        ost0;//1,000,000,000 ???? = 1??
    SYSTEMTIME        ost;
    char            szPreFix[200];
    char            szRandNumber[40];
    int                xLen;

    memset(strFileName, 0, sizeof(strFileName));
    memset(szPreFix, 0, sizeof(szPreFix));
    if (strPrefix != NULL)
    {
        if (strlen(strPrefix) > 7)
            strncpy(szPreFix, strPrefix, 7);
        else
            strcpy(szPreFix, strPrefix);
    }
    else
        strcpy(szPreFix, "EAOSoft");
    //=====================================================================
    ::GetLocalTime(&ost);
    ost0.wYear = 1970;
    ost0.wMonth = 1;
    ost0.wDay = 1;
    ost0.wHour = 0;
    ost0.wMinute = 0;
    ost0.wSecond = 0;
    ost0.wMilliseconds = 0;

    SystemTimeToFileTime(&ost, (FILETIME*)&fTime1);
    SystemTimeToFileTime(&ost0, (FILETIME*)&fTime2);
    //===================================================================
    //10??
    __int64 xFreq = 0;
    __int64 xCount = 0;

    QueryPerformanceCounter((LARGE_INTEGER*)&xCount);
    QueryPerformanceFrequency((LARGE_INTEGER*)&xFreq);

    memset(szRandNumber, 0, sizeof(szRandNumber));
    memset(strFileName, 0, sizeof(strFileName));
    sprintf(strFileName, "0000000000%I64d", ((LARGE_INTEGER*)&xCount)->QuadPart);
    xLen = strlen(strFileName);
    strcpy(szRandNumber, &strFileName[xLen - 8]);
    //===========================================================================
    if (nYMD == 0)
    {

        sprintf(strFileName, "%s%I64d%s", szPreFix, (fTime1.QuadPart - fTime2.QuadPart) / 10000, szRandNumber);

    }
    else
    {
        sprintf(strFileName, "%s%04d%02d%02d%02d%02d%02d", szPreFix, ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond);
        memset(szPreFix, 0, sizeof(szPreFix));

        if (nLen >= 1 && nLen <= 19)
        {
            sprintf(szPreFix, "00000000000000000000000000000000000%I64d", ((LARGE_INTEGER*)&xCount)->QuadPart);
            xLen = strlen(szPreFix);
            memset(szRandNumber, 0, sizeof(szRandNumber));
            strcat(strFileName, &szPreFix[xLen - nLen]);
            //szPreFix[nLen] = 0;
            //strncat(strFileName, szPreFix, nLen);
        }
        else
            strcat(strFileName, szPreFix);

    }
    memset(szPreFix, 0, sizeof(szPreFix));
    if (sExt != NULL)
    {
        if (strlen(strPrefix) > 6)
            strncpy(szPreFix, sExt, 6);
        else
            strcpy(szPreFix, sExt);
        if (strlen(szPreFix) > 0)
        {
            strcat(strFileName, ".");
            strcat(strFileName, szPreFix);
        }
    }
    return strFileName;
#else
    static char         sFileName[300];
    struct timeval    xtv;
    struct tm                xtm;
    char                        sTail[80], sTime[200];
    int                        nTail = nLen;

    if (strPrefix == NULL)
        strPrefix = "EAOSoft";
    if (nTail > 20)nTail = 20;
    if (nTail < 0)nTail = 0;
    memset(sFileName, 0, sizeof(sFileName));
    memset(sTail, 0, sizeof(sTail));


    memset(sTime, 0, sizeof(sTime));
    gettimeofday(&xtv, NULL);
    memcpy(&xtm, localtime(&xtv.tv_sec), sizeof(xtm)); /*获取GMT时间*/
    sprintf(sFileName, "00000000000000000000%ld%ld", xtv.tv_usec, xtv.tv_usec); //微妙
    if (nTail > 0)
        strcpy(sTail, &sFileName[strlen(sFileName) - nTail]);
    memset(sFileName, 0, sizeof(sFileName));
    if (sExt == NULL)
        sprintf(sFileName, "%s%04d%02d%02d%02d%02d%02d%s", strPrefix, xtm.tm_year + 1900, xtm.tm_mon + 1, xtm.tm_mday, xtm.tm_hour, xtm.tm_min, xtm.tm_sec, sTail);
    else
        sprintf(sFileName, "%s%04d%02d%02d%02d%02d%02d%s.%s", strPrefix, xtm.tm_year + 1900, xtm.tm_mon + 1, xtm.tm_mday, xtm.tm_hour, xtm.tm_min, xtm.tm_sec, sTail, sExt);
    return sFileName;
#endif
}
char* GMRCSystemLog::GetUserArchivePath(char* sArchiveFileName, char* sBasePath)
{
    static char			sPath[512];
    int                 nLen, nPos, i;

    memset(sPath, 0, sizeof(sPath));
    if (sArchiveFileName == NULL)
        return sPath;
    nLen = strlen(sArchiveFileName);
    if (nLen < 21)//7+14
        return sPath;
    if (sBasePath != NULL)
    {
        strcpy(sPath, sBasePath);
        nPos = strlen(sPath);
        if (nPos > 0)
        {
            #ifdef _WIN32
            if (sPath[nPos - 1] != '\\')
                strcat(sPath, "\\");
            #else
            if (sPath[nPos - 1] != '/')
                strcat(sPath, "/");
            #endif // _WIN32
        }
    }
#ifdef _WIN32
    strncat(sPath, &sArchiveFileName[0], 7); strcat(sPath, "\\");
    strncat(sPath, &sArchiveFileName[7], 4); strcat(sPath, "\\");
    strncat(sPath, &sArchiveFileName[11], 2); strcat(sPath, "\\");
    strncat(sPath, &sArchiveFileName[13], 2); strcat(sPath, "\\");
    strncat(sPath, &sArchiveFileName[15], 2); strcat(sPath, "\\");
#else
    strncat(sPath, &sArchiveFileName[0], 7); strcat(sPath, "/");
    strncat(sPath, &sArchiveFileName[7], 4); strcat(sPath, "/");
    strncat(sPath, &sArchiveFileName[11], 2); strcat(sPath, "/");
    strncat(sPath, &sArchiveFileName[13], 2); strcat(sPath, "/");
    strncat(sPath, &sArchiveFileName[15], 2); strcat(sPath, "/");
#endif // _WIN32
    return sPath;
}

bool GMRCSystemLog::OnDirExists(char *dir)
{
#ifdef _WIN32
    bool tf;
    _WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(dir, &fd);
    if ((hFind != INVALID_HANDLE_VALUE) && (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        tf = true;
    else
        tf = false;
    FindClose(hFind);
    return tf;
#else
    return access(dir, R_OK | W_OK) == 0;
#endif
}
void GMRCSystemLog::OnCheckLogFile()
{
    char    strFileName[300];
#ifdef _WIN32
    if (m_fpLog == NULL)
    {
        /*         该函数返回指向 tm 结构的指针，该结构带有被填充的时间信息。下面是 tm 结构的细节： */

        //    struct tm {
        //    int tm_sec;         /* 秒，范围从 0 到 59                */
        //    int tm_min;         /* 分，范围从 0 到 59                */
        //    int tm_hour;        /* 小时，范围从 0 到 23                */
        //    int tm_mday;        /* 一月中的第几天，范围从 1 到 31                    */
        //    int tm_mon;         /* 月份，范围从 0 到 11                */
        //    int tm_year;        /* 自 1900 起的年数                */
        //    int tm_wday;        /* 一周中的第几天，范围从 0 到 6                */
        //    int tm_yday;        /* 一年中的第几天，范围从 0 到 365                    */
        //    int tm_isdst;       /* 夏令时                        */
        //};
        //::GetLocalTime(&m_oSysTV);
        //::GetLocalTime(&m_oUserTV);
        //::GetLocalTime(&m_oTM); /* 获取GMT时间 */
        //::GetLocalTime(&m_oUserTM);
        struct tm *ptr;
        time_t rawtime;
        time(&rawtime);
        ptr = localtime(&rawtime);
        memcpy(&m_oSysTV, ptr,sizeof(struct tm));
        memcpy(&m_oUserTV, ptr, sizeof(struct tm));
        memcpy(&m_oTM, ptr, sizeof(struct tm));
        memcpy(&m_oUserTM, ptr, sizeof(struct tm));

        OPEN_LOG_FILE:
        memset(strFileName, 0, sizeof(strFileName));
        sprintf(strFileName, "%s\\%04d\\%02d\\%02d\\", m_strBasePath, m_oTM.tm_year+1900, m_oTM.tm_mon+1, m_oTM.tm_mday);
        if (!OnDirExists(strFileName))//文件夹不存在
            OnCreatDir(strFileName);
        sprintf(strFileName, "%s\\%04d\\%02d\\%02d\\%s%04d%02d%02d%02d.txt", m_strBasePath, m_oTM.tm_year + 1900, m_oTM.tm_mon + 1, m_oTM.tm_mday, m_strPrefix, m_oTM.tm_year + 1900, m_oTM.tm_mon  + 1, m_oTM.tm_mday, m_oTM.tm_hour);
        m_fpLog = fopen(strFileName, "ab");
        m_lUserLogTextCount = 0;
    }
    else
    {
        //::GetLocalTime(&m_oUserTV);
        //::GetLocalTime(&m_oUserTM);
        struct tm *ptr;
        time_t rawtime;
        time(&rawtime);
        ptr = localtime(&rawtime);
        memcpy(&m_oUserTV, ptr, sizeof(struct tm));
        memcpy(&m_oUserTM, ptr, sizeof(struct tm));

        if (m_oUserTM.tm_hour != m_oTM.tm_hour)
        {
            memcpy(&m_oTM, &m_oUserTM, sizeof(m_oTM));
            fclose(m_fpLog);
            goto OPEN_LOG_FILE;
        }
    }
#else
    if (m_fpLog == NULL)
    {
        gettimeofday(&m_oSysTV, NULL);
        memcpy(&m_oUserTV, &m_oSysTV, sizeof(m_oSysTV));
        memcpy(&m_oTM, localtime(&m_oSysTV.tv_sec), sizeof(m_oTM)); /*获取GMT时间*/
        memcpy(&m_oUserTM, &m_oTM, sizeof(m_oTM));
        //p_tm->tm_year+1900,p_tm->mon+1,p_tm->tm_mday,p_tm->tm_hour, p_tm->tm_min, p_tm->tm_sec 

        OPEN_LOG_FILE:
        memset(strFileName, 0, sizeof(strFileName));
        sprintf(strFileName, "%s/%04d/%02d/%02d/", m_strBasePath, m_oTM.tm_year + 1900, m_oTM.tm_mon + 1, m_oTM.tm_mday);
        if (access(strFileName, R_OK | W_OK) != 0)//文件夹不存在
            OnCreatDir(strFileName);
        sprintf(strFileName, "%s/%04d/%02d/%02d/%s%04d%02d%02d%02d.txt", m_strBasePath, m_oTM.tm_year + 1900, m_oTM.tm_mon + 1, m_oTM.tm_mday, m_strPrefix, m_oTM.tm_year + 1900, m_oTM.tm_mon + 1, m_oTM.tm_mday, m_oTM.tm_hour);
        m_fpLog = fopen(strFileName, "ab");
        m_lUserLogTextCount = 0;
    }
    else
    {
        gettimeofday(&m_oUserTV, NULL);
        memcpy(&m_oUserTM, localtime(&m_oUserTV.tv_sec), sizeof(m_oUserTM)); /*获取GMT时间*/
        if (m_oUserTM.tm_hour != m_oTM.tm_hour)
        {
            memcpy(&m_oTM, &m_oUserTM, sizeof(m_oTM));
            fclose(m_fpLog);
            goto OPEN_LOG_FILE;
        }
    }
#endif

}
#ifdef USED_ASYNC_LOG
int    GMRCSystemLog::OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* 毫秒 */)
{
    EAOSoftCharCopy("./logs/", m_strBasePath, sizeof(m_strBasePath));
    EAOSoftCharCopy("odx", m_strPrefix, sizeof(m_strPrefix));
    return GMRCStocker::OnInitialize(sCaption, sDevGUID, nScoutTime);
}
void GMRCSystemLog::SetBaseInfo(char*strBasePath, char* strPrefix)
{
    EAOSoftCharCopy(strBasePath, m_strBasePath, sizeof(m_strBasePath));
    EAOSoftCharCopy(strPrefix, m_strPrefix, sizeof(m_strPrefix));
}
int    GMRCSystemLog::DevInit(std::string strVideoFileName, std::string strVideoPath)
{
    return GMRCStocker::DevInit(strVideoFileName,strVideoPath);
}
int    GMRCSystemLog::DevStart()
{
    return GMRCStocker::DevStart();
}
void GMRCSystemLog::DevStop()
{
    GMRCStocker::DevStop();
}
int GMRCSystemLog::OnProcesserCenter()
{
    SEAOLogDataTask* pTask;
    if (!CheckObjectDetect())
        return 0;
    for (;;)
    {
        pTask = m_oLogDatas.GetUsed();
        if (pTask == NULL || CheckFinish())
            break;
        OnCheckLogFile();
        if (m_fpLog != NULL)
        {
            fwrite(pTask->sTime, 1, strlen(pTask->sTime),m_fpLog);
            fwrite(pTask->sTitle, 1, strlen(pTask->sTitle), m_fpLog);
            fwrite("    ", 1, 4, m_fpLog);
            fwrite(pTask->sText, 1, strlen(pTask->sText), m_fpLog);
            fwrite("\r\n", 1, 2, m_fpLog);
            fflush(m_fpLog);
        }
        #ifdef _WIN32
        if (m_hMainWnd != NULL)
            SendMessage(m_hMainWnd, WM_USER + 101, (WPARAM)pTask->sTitle, (LPARAM)pTask->sText);
        #endif    
        m_oLogDatas.SetFree(pTask);
    }
    SetObjectDetectFinish();
    return 1;
}
#else
int GMRCSystemLog::OnInitialize(char* strBasePath, char* strPrefix)
{
    if (strBasePath[0] == 0)strcpy(strBasePath, "./logs/");
    if (strPrefix[0] == 0)strcpy(strPrefix, "log");
    EAOSoftCharCopy(strBasePath, m_strBasePath, sizeof(m_strBasePath));
    EAOSoftCharCopy(strPrefix, m_strPrefix, sizeof(m_strPrefix));
    #if (defined _DEBUG) || (defined _WIN32)
    printf("jetleex log OnInitialize [path:%s,prefix:%s]....\n", strBasePath, strPrefix);
    #endif
    return 1;
}
#endif
void GMRCSystemLog::OnUnInitialize()
{
#ifdef _WIN32
    if (m_hMainWnd != NULL)
        m_hMainWnd = NULL;
#endif
    if (m_fpLog != NULL)
        fclose(m_fpLog);
    m_fpLog = NULL;
}
void GMRCSystemLog::GetXDateTime(int* pYear, int* pMonth, int* pDay, int* pHour, int* pMin, int* pSec)
{
#ifdef _WIN32
    SYSTEMTIME    ost;
    ::GetLocalTime(&ost);
    if (pYear != NULL)(*pYear) = ost.wYear;
    if (pMonth != NULL)(*pMonth) = ost.wMonth;
    if (pDay != NULL)(*pDay) = ost.wDay;
    if (pHour != NULL)(*pHour) = ost.wHour;
    if (pMin != NULL)(*pMin) = ost.wMinute;
    if (pSec != NULL)(*pSec) = ost.wSecond;

#else
    struct timeval            xtv;
    struct tm                xtm;
    char                      sTime[80];

    memset(sTime, 0, sizeof(sTime));
    gettimeofday(&xtv, NULL);
    memcpy(&xtm, localtime(&xtv.tv_sec), sizeof(xtm)); /*获取GMT时间*/

    if (pYear != NULL)(*pYear) = xtm.tm_year + 1900;
    if (pMonth != NULL)(*pMonth) = xtm.tm_mon + 1;
    if (pDay != NULL)(*pDay) = xtm.tm_mday;
    if (pHour != NULL)(*pHour) = xtm.tm_hour;
    if (pMin != NULL)(*pMin) = xtm.tm_min;
    if (pSec != NULL)(*pSec) = xtm.tm_sec;
#endif
}
/* CreateBY JetLeeX 2021-02-13 q取得一个秒级数据字符串 */
char* GMRCSystemLog::GetCurrentSecond(int bIncludeMicrosecond, char* xSeparator)
{
    static char sTime[80];
    memset(sTime, 0, sizeof(sTime));
#ifdef _WIN32
    ULARGE_INTEGER    fTime1;/*FILETIME*/
    ULARGE_INTEGER    fTime2;/*FILETIME */
    SYSTEMTIME        ost0;//1,000,000,000
    SYSTEMTIME        ost;

    ::GetLocalTime(&ost);
    ost0.wYear = 1970;
    ost0.wMonth = 1;
    ost0.wDay = 1;
    ost0.wHour = 0;
    ost0.wMinute = 0;
    ost0.wSecond = 0;
    ost0.wMilliseconds = 0;

    SystemTimeToFileTime(&ost, (FILETIME*)&fTime1);
    SystemTimeToFileTime(&ost0, (FILETIME*)&fTime2);
    if (bIncludeMicrosecond)
    {
        if (xSeparator == NULL)
            snprintf(sTime, sizeof(sTime), "%I64d%I64d", (fTime1.QuadPart - fTime2.QuadPart) / 10000, (fTime1.QuadPart - fTime2.QuadPart) / 10000);
        else
            snprintf(sTime, sizeof(sTime), "%I64d%s%I64d", (fTime1.QuadPart - fTime2.QuadPart) / 10000, xSeparator, (fTime1.QuadPart - fTime2.QuadPart) / 10000);
    }
    else
    {
        snprintf(sTime, sizeof(sTime), "%I64d", (fTime1.QuadPart - fTime2.QuadPart) / 10000);
    }
#else
    struct timeval    xtv;

    /*
    struct timeval
    {
    __time_t tv_sec;        Seconds.
    __suseconds_t tv_usec;  Microseconds.
    };

    其中，tv_sec为Epoch到创建struct timeval时的秒数，tv_usec为微秒数，即秒后面的零头
     */
    gettimeofday(&xtv, NULL);/* 获取GMT时间 */

    if (bIncludeMicrosecond)
    {
        if (xSeparator == NULL)
            snprintf(sTime, sizeof(sTime), "%ld%ld", xtv.tv_usec, xtv.tv_usec);
        else
            snprintf(sTime, sizeof(sTime), "%ld%s%ld", xtv.tv_sec, xSeparator, xtv.tv_usec);
    }
    else
    {
        snprintf(sTime, sizeof(sTime), "%ld", xtv.tv_usec);
    }
#endif
    return sTime;
}
#ifdef _WIN32  
#include <direct.h>  
#include <io.h>  
#elif _LINUX  
#include <stdarg.h>  
#include <sys/stat.h>  
#endif  

#ifdef _WIN32  
#define ACCESS _access  
#define MKDIR(a) _mkdir((a))  
#elif _LINUX  
#define ACCESS access  
#define MKDIR(a) mkdir((a),0755)  
#endif  
int GMRCSystemLog::OnCreatDir(char *pDir)
{
    int i = 0;
    int iRet;
    int iLen;
    char* pszDir;

    //printf("create dir:%s\n",pDir);  
    if (NULL == pDir)
        return 0;
#ifdef _WIN32
    pszDir = _strdup(pDir);
#else
    pszDir = strdup(pDir);
#endif
    iLen = strlen(pszDir);

    // 创建中间目录  
    for (i = 1; i < iLen; i++)
    {
        if (pszDir[i] == '\\' || pszDir[i] == '/')
        {
            pszDir[i] = '\0';
            //如果不存在,创建  
#ifdef _WIN32
            iRet = _access(pszDir, 0);
#else
            iRet = access(pszDir, 0);
#endif
            if (iRet != 0)
            {
#ifdef _WIN32
                iRet = _mkdir(pszDir);
#else
                iRet = mkdir(pszDir, S_IRUSR | S_IWUSR | S_IXUSR | S_IRWXG | S_IRWXO);
#endif
                //printf("create dir:[%d,%d]%s\n",iRet,i,pszDir);  
                if (iRet != 0)
                    return -1;
            }
            //支持linux,将所有\换成/  
            pszDir[i] = '/';
        }
    }
#ifdef _WIN32
    iRet = _mkdir(pszDir);
#else
    iRet = mkdir(pszDir, S_IRUSR | S_IWUSR | S_IXUSR | S_IRWXG | S_IRWXO);
#endif
    free(pszDir);
    return iRet;
}
char* GMRCSystemLog::OnGetCurrentPath()
{
    static char     buf[300];
    int             count, n, m;
	#ifdef _WIN32
    memset(buf, 0, MAX_PATH);
    GetModuleFileNameA(NULL, buf, MAX_PATH);
    n = m = -1;
    for (n = 0; n < strlen(buf); n++)
    {
        if (buf[n] == '\\')
            m = n;
    }
    if (m > 0 && m < MAX_PATH)
        buf[m + 1] = '\0';
	#else

    memset(buf, 0, sizeof(buf));
    count = readlink("/proc/self/exe", buf, 300);

    m = -1;
    for (n = 0; n < count; n++)
    {
        if (buf[n] == '/')
            m = n;
    }
    if (m > 0 && m < count)
        buf[m + 1] = 0;
	#endif
    return buf;
}
char* GMRCSystemLog::FormatPath2Unix(char* sPath)
{
    if (sPath == NULL)return sPath;
    if (sPath[0] == 0)return sPath;
    for (int n = 0; ; n++)
    {
        if (sPath[n] == 0)return sPath;
        if (sPath[n] == '\\')sPath[n] = '/';
    }
    return sPath;
}
char* GMRCSystemLog::GetFullFilePath(char *strFileName)/* 取得文件的路径 */
{
    static char     buf[400];
    int                        n,m,nSize;
    
    memset(buf,0,sizeof(buf));
    if(strFileName == NULL)return buf;
    if(strFileName[0] == 0)return buf;
    m=0;
    nSize = strlen(strFileName);
    if(nSize>sizeof(buf))return buf;
    strcpy(buf,strFileName);
    for(n=0;n<nSize;n++)
    {
        if (buf[n] == '/'|| buf[n] == '\\')
            m = n;
    }
    if (m > 0 && m < nSize)
        buf[m + 1] = 0;
    return buf;    
}
char* GMRCSystemLog::GetFullFileName(char *strFileName,bool bNoExt)/* 取得文件的名称 */
{
    static char     buf[400];
    int                        n,m,nSize;
    
    memset(buf,0,sizeof(buf));
    if(strFileName == NULL)return buf;
    if(strFileName[0] == 0)return buf;
    m=-1;
    nSize = strlen(strFileName);
    if(nSize>sizeof(buf))return buf;

    for(n=0;n<nSize;n++)
    {
        if (strFileName[n] == '/' || strFileName[n] == '\\')
            m = n;
    }
    if (m >= nSize)
        return buf;
    strcpy(buf,&strFileName[m+1]);
    if(bNoExt)
    {
        nSize = strlen(buf);m=-1;
        for(n=0;n<nSize;n++)
        {
            if (buf[n] == '.')
                m = n;
        }
        if (m <0 || m >= nSize)
            return buf;
        buf[m] = 0;    
    }
    return buf;    
}
char* GMRCSystemLog::GetFullFileExtX(char *strFileName, bool bincludedot, char* sOut, int nOutSize)
{
    int                        n,m,nSize;

    if (sOut == NULL || nOutSize <= 0)return NULL;

    if(strFileName == NULL)return sOut;
    if(strFileName[0] == 0)return sOut;
    m=0;
    nSize = strlen(strFileName);
    //if(nSize> nOutSize)return sOut;
    for (n = 0; n < nSize; n++)
    {
        if (strFileName[n] == '.')
            m = n;
    }
    if (m > 0 && m < nSize)
    {
        if (nOutSize < (nSize - m))
        {
            if (bincludedot)
                strncpy(sOut, &strFileName[m], nOutSize-1);
            else
                strncpy(sOut, &strFileName[m + 1], nOutSize-1);
        }
        else
        {
            if (bincludedot)
                strcpy(sOut, &strFileName[m]);
            else
                strcpy(sOut, &strFileName[m + 1]);
        }
    }
    return sOut;
}
char* GMRCSystemLog::GetFullFileExt(char *strFileName,bool bincludedot)
{
    static char     buf[400];
    int                        n,m,nSize;
    
    memset(buf,0,sizeof(buf));
    if(strFileName == NULL)return buf;
    if(strFileName[0] == 0)return buf;
    m=0;
    nSize = strlen(strFileName);
    if(nSize>sizeof(buf))return buf;

    for(n=0;n<nSize;n++)
    {
        if (strFileName[n] == '.')
            m = n;
    }
    if (m > 0 && m < nSize)
    {
            if(bincludedot)
                strcpy(buf,&strFileName[m]);
            else
                strcpy(buf,&strFileName[m + 1]);
    }
    return buf;    
}
void GMRCSystemLog::EAOSoftCharCate(char* src,char* dst,int ndstSize)
{
    int nsrc,ndst;
    if(src==NULL || dst==NULL)
        return;
    ndst = strlen(dst);
    nsrc = strlen(src);
    if(nsrc<1)return;
    if((nsrc+ndst)>=ndstSize)return;
    strcat(dst,src);
}
#ifdef _WIN32
#ifdef _UNICODE
void GMRCSystemLog::EAOSoftCharCopy(wchar_t* src, char* dst, int ndstSize)
{
    if (src == NULL)return;
    Unicode2ANSI(src, wcslen(src), dst,ndstSize);
}
#endif
#endif

void GMRCSystemLog::EAOSoftCharCopy(const std::string& src, char* dst, int ndstSize)
{
    if (src.size() < 1)return;
    if(src.size() >=ndstSize)
        strcpy(dst,src.data());
    else
        strncpy(dst,src.data(), src.size());//strcpy(dst,src);
}
void GMRCSystemLog::EAOSoftCharCopy(char* src,char* dst,int ndstSize)
{
    int nSRCSize;
    if(src == NULL)
        return;
    nSRCSize = strlen(src);    
    if(nSRCSize<1)
        return;
    if(nSRCSize>=ndstSize)    
        //strncpy(dst,src,ndstSize-1);
        memcpy(dst,src,ndstSize);
    else
        memcpy(dst,src,nSRCSize);//strcpy(dst,src);
}
bool GMRCSystemLog::FileExist(const char* s)
{
    FILE* fp = fopen(s,"rb");
    if (fp == NULL)
        return false;
    fclose(fp);
    return true;
}
int GMRCSystemLog::is_big5_code(const char* str,int nsize)
{
    unsigned one_byte = 0X00; //binary 00000000

    int big5_yes = 0;
    int big5_no = 0;

    unsigned char k = 0; 

    unsigned char c = 0; 
    for (unsigned int i=0; i<nsize;) {
        c = (unsigned char)str[i];
        if (c>>7 == one_byte) {
            i++;
            continue;
        } else if (c >= 0XA1 && c <= 0XF9) {
            k = (unsigned char)str[i+1];
            if ( k >= 0X40 && k <= 0X7E
                    || k >= 0XA1 && k <= 0XFE) {
                big5_yes++;
                i += 2;
                continue;
            } 
        }
       
        big5_no++;
        i += 2;
    }

    //printf("%d %d\n", big5_yes, big5_no);
    int ret = (100*big5_yes)/(big5_yes+big5_no);
    if (ret > 90) {
        return 1;
    } else {
        return 0;
    } 
}
int GMRCSystemLog::is_gb2312_code(const char* str,int nsize)
{
    unsigned one_byte = 0X00; //binary 00000000

    int gb2312_yes = 0;
    int gb2312_no = 0;

    unsigned char k = 0;

    unsigned char c = 0;
    for (unsigned int i=0; i<nsize;) {
        c = (unsigned char)str[i];
        if (c>>7 == one_byte) {
            i++;
            continue;
        } else if (c >= 0XA1 && c <= 0XF7) {
            k = (unsigned char)str[i+1];
            if (k >= 0XA1 && k <= 0XFE) {
                gb2312_yes++;
                i += 2;
                continue;
            } 
        }
       
        gb2312_no++;
        i += 2; 
    }

    //printf("%d %d\n", gb2312_yes, gb2312_no);
    int ret = (100*gb2312_yes)/(gb2312_yes+gb2312_no);
    if (ret > 90) { 
        return 1;
    } else {
        return 0;
} 
}
int GMRCSystemLog::is_utf8_special_byte(unsigned char c)
{
    unsigned special_byte = 0X02; //binary 00000010 
    if (c >> 6 == special_byte) {
        return 1;
    } else {
        return 0;
    } 
}

int GMRCSystemLog::is_utf8_code(const char* str,int nsize)
{
    unsigned one_byte = 0X00; //binary 00000000
    unsigned two_byte = 0X06; //binary 00000110
    unsigned three_byte = 0X0E; //binary 00001110 
    unsigned four_byte = 0X1E; //binary 00011110
    unsigned five_byte = 0X3E; //binary 00111110
    unsigned six_byte = 0X7E; //binary 01111110
    
    int utf8_yes = 0;
    int utf8_no = 0;
   
    unsigned char k = 0;
    unsigned char m = 0;
    unsigned char n = 0;
    unsigned char p = 0;
    unsigned char q = 0;
   
    unsigned char c = 0; 
    for (unsigned int i=0; i<nsize;) {
        c = (unsigned char)str[i]; 
        if (c>>7 == one_byte) {
            i++; 
            continue;
        } else if (c>>5 == two_byte) {
            k = (unsigned char)str[i+1];
            if ( is_utf8_special_byte(k) ) {
                utf8_yes++; 
                i += 2;
                continue;
            }
        } else if (c>>4 == three_byte) {
            m = (unsigned char)str[i+1];
            n = (unsigned char)str[i+2];
            if ( is_utf8_special_byte(m)
                    && is_utf8_special_byte(n) ) {
                utf8_yes++;
                i += 3;
                continue;
            }
        } else if (c>>3 == four_byte) {
            k = (unsigned char)str[i+1];
            m = (unsigned char)str[i+2];
            n = (unsigned char)str[i+3];
            if ( is_utf8_special_byte(k)
                    && is_utf8_special_byte(m)
                    && is_utf8_special_byte(n) ) {
                utf8_yes++;
                i += 4;
                continue;
            }
        } else if (c>>2 == five_byte) {
            unsigned char k = (unsigned char)str[i+1];
            unsigned char m = (unsigned char)str[i+2];
            unsigned char n = (unsigned char)str[i+3];
            unsigned char p = (unsigned char)str[i+4];
if ( is_utf8_special_byte(k)
                    && is_utf8_special_byte(m)
                    && is_utf8_special_byte(n)
                    && is_utf8_special_byte(p) ) {
                utf8_yes++;
                i += 5;
                continue;
            }
        } else if (c>>1 == six_byte) {
            k = (unsigned char)str[i+1];
            m = (unsigned char)str[i+2];
            n = (unsigned char)str[i+3];
            p = (unsigned char)str[i+4];
            q = (unsigned char)str[i+5];
            if ( is_utf8_special_byte(k)
                    && is_utf8_special_byte(m)
                    && is_utf8_special_byte(n)
                    && is_utf8_special_byte(p)
                    && is_utf8_special_byte(q) ) {
                utf8_yes++;
                i += 6;
                continue;
            }
        } 

        utf8_no++;
        i++; 
    } 

    //printf("%d %d\n", utf8_yes, utf8_no);
    int ret = (100*utf8_yes)/(utf8_yes + utf8_no);
    if (ret > 90) {
        return 1; 
    } else {
        return 0;
    }
}
#ifdef _WIN32
//SYSTEMTIME 与 time_t 之间的转换
time_t systemtime_to_time_t(const SYSTEMTIME& st)
{
    struct tm gm = { st.wSecond, st.wMinute, st.wHour, st.wDay, st.wMonth - 1, st.wYear - 1900, st.wDayOfWeek, 0, 0 };
    return mktime(&gm);
}

SYSTEMTIME time_t_to_systemtime(time_t t)
{
    tm temptm = *localtime(&t);
    SYSTEMTIME st = { 1900 + temptm.tm_year,
        1 + temptm.tm_mon,
        temptm.tm_wday,
        temptm.tm_mday,
        temptm.tm_hour,
        temptm.tm_min,
        temptm.tm_sec,
        0 };
    return st;
}
#endif

//使用 STL 的算法：std::replace
#include <algorithm>
#include <regex>
#include <string>

std::string GMRCSystemLog::STLTextReplace(std::string str, const std::string& from, const std::string& to)
{//使用 STL 的 `replace` 算法来实现字符串的替换
    size_t start_pos = 0;
    while ((start_pos = str.find(from, start_pos)) != std::string::npos)
    {
        str.replace(start_pos, from.length(), to);
        start_pos += to.length();
    }
    return str;
}
int	GMRCSystemLog::getBinary2HexText(unsigned char* sData, int nDataSize, char* sOut)
{
	int n;
	for (n = 0; n < nDataSize; n++)
		snprintf(&sOut[n*2],2,"%02X",sData[n]);
	return n;
}
std::string GMRCSystemLog::RGXTextReplace(std::string str, const std::string& pattern, const std::string& to)
{//要替换字符串中的多个子串，或者要进行更复杂的字符串替换操作，可以使用正则表达式
    std::regex r(pattern);
    return std::regex_replace(str, r, to);
}
#ifdef USED_AES
int encrypt_string(const char* key, const char* message, unsigned char** encrypted_out, size_t* encrypted_len) 
{
    AES_KEY aes_key;
    if (AES_set_encrypt_key((unsigned char*)key, 128, &aes_key) < 0) 
        return -1;
    
    size_t message_len = strlen(message);
    size_t padded_len = (message_len / AES_BLOCK_SIZE + 1) * AES_BLOCK_SIZE;
    *encrypted_out = (unsigned char*)malloc(padded_len);
    memset(*encrypted_out, 0, padded_len);
    AES_encrypt((unsigned char*)message, *encrypted_out, &aes_key);
    *encrypted_len = padded_len;
    return 0;
}
int    GMRCSystemLog::AES128Encrypt(const unsigned char * sKey, const unsigned char* inText,int inSize, unsigned char* outText, int outSize)
{
    if (sKey == NULL || inText == NULL || outText == NULL)
        return -1;
        unsigned char* encrypted_out=NULL;
    size_t encrypted_len=0;    
        encrypt_string((const char*)sKey,
                                     (const char*)inText,
                                     (unsigned char**)&encrypted_out,//;&outText,
                                     &encrypted_len);
        if(encrypted_out!=NULL)
        {
            memcpy(outText,encrypted_out,encrypted_len);    
            free(encrypted_out);        
        }             
        return encrypted_len; 
        /*
    AES_KEY encrypt_key;
    char    sData[64];
    int     nRet,n,nDataLength;

    // 生成加密密钥  必须128bit/16BYTE
    nRet = AES_set_encrypt_key(sKey, 128, &encrypt_key);
    if (0 != nRet)
    {
        std::cout << "@*->AES128Encrypt->AES_ecb_encrypt:" << nRet << ",failed....." << std::endl;
        return nRet;
    }
    // 加密 一次执行一个块即16BYTE
    nDataLength = 0;
    for (n = 0; n < inSize; n += 16)
    {
        memset(sData,0,sizeof(sData));
        if((inSize-n)>=16)
            memcpy(sData,&inText[n],16);
        else    
            memcpy(sData,&inText[n],inSize-n);
            
        if ((nDataLength + 16) >= outSize)break;
        //AES_ecb_encrypt((const unsigned char *)sData, &outText[n], &encrypt_key, AES_ENCRYPT);
        AES_encrypt((const unsigned char *)sData, &outText[n], &encrypt_key);
        nDataLength += 16;
    }
    return nDataLength;// strlen((char*)outText);
    */
}
int GMRCSystemLog::AES128Decrypt(const unsigned char * sKey, const unsigned char* inText, int inSize, unsigned char* outText,int outSize)
{
    if (sKey == NULL || inText == NULL || outText == NULL)
        return -1;
    AES_KEY decrypt_key;
    char    sData[64];
    int     nRet, n, nDataLength;
    // 生成加密密钥  必须128bit/16BYTE
    nRet = AES_set_decrypt_key(sKey, 128, &decrypt_key);
    if (0 != nRet)
    {
        std::cout << "@*->AES128Decrypt->AES_ecb_encrypt:" << nRet << ",failed....." << std::endl;
        return nRet;
    }

    // 加密 一次执行一个块即16BYTE
    //AES_ecb_encrypt(inText, outText, &decrypt_key, AES_DECRYPT);
    nDataLength = 0;
    for (n = 0; n < inSize; n += 16)
    {
        memset(sData, 0, sizeof(sData));
        if((inSize-n)>=16)
            memcpy(sData, &inText[n], 16);
        else
            memcpy(sData, &inText[n], inSize-n);    
        if ((nDataLength + 16) >= outSize)break;
        //AES_ecb_encrypt((const unsigned char *)sData, &outText[n], &decrypt_key, AES_DECRYPT);
        AES_decrypt((const unsigned char *)sData, &outText[n], &decrypt_key);
        nDataLength += 16;
    }
    return nDataLength;// strlen((char*)outText);
}
#endif
int GMRCSystemLog::EAOSoftRandNumber(int max, int min)
{
    //srand((unsigned)time(NULL));
    return (int)((double)rand() / (RAND_MAX + 1.0) * (max - min) + min);
}
int GMRCSystemLog::EAOSoftRandNumberNoInit(int max, int min)
{
    srand((unsigned)time(NULL));
    return (int)((double)rand() / (RAND_MAX + 1.0) * (max - min) + min);
}
int GMRCSystemLog::GetEncodeBase64Size(int n)
{
    if (n % 3 == 0)
        return n*4/3;
    return ((n / 3) + 1) *4;
}

int GMRCSystemLog::EncodeBase64File2Buffer(const char* strFileName, char* sOutData, int nOutDataSize)
{
    FILE*    fp;
    char    sSRC[3004];
    int        nTotalSize,nSize0,nSize1;

    if (strFileName == NULL)return -1;
    if (strFileName[0] == 0)return -2;

    fp = fopen(strFileName,"rb");
    if (fp == NULL)
        return -3;
    if (sOutData == NULL)/* 探测需要空间大小 */
    {
        fseek(fp, 0L, SEEK_END);
        nSize0 = ftell(fp);
        fclose(fp);
        return GetEncodeBase64Size(nSize0);
    }
    nTotalSize = 0;
    for (;;)
    {
        if (feof(fp))break;

        memset(sSRC,0,sizeof(sSRC));
        nSize0 = fread(sSRC,1,3000,fp);
        nSize1 = GetEncodeBase64Size(nSize0);
        if ((nSize1 + nTotalSize) > nOutDataSize)
            break;
        ZBase64Encode((const unsigned char*)sSRC, nSize0,&sOutData[nTotalSize], nOutDataSize - nTotalSize);
        nTotalSize += nSize1;
    }
    fclose(fp);
    return nTotalSize;
}
int GMRCSystemLog::ZBase64Encode(const unsigned char* inData, int inDataSize, char* sOutData, int nOutDataSize)
{
    //编码表
    const char EncodeTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    //返回值
    unsigned char Tmp[4] = { 0 };
    int m,LineLength = 0;
    m = 0;
    for (int i = 0; i < (int)(inDataSize / 3); i++)
    {
        Tmp[1] = *inData++;
        Tmp[2] = *inData++;
        Tmp[3] = *inData++;
        sOutData[m] = EncodeTable[Tmp[1] >> 2]; m++;
        sOutData[m] = EncodeTable[((Tmp[1] << 4) | (Tmp[2] >> 4)) & 0x3F]; m++;
        sOutData[m] = EncodeTable[((Tmp[2] << 2) | (Tmp[3] >> 6)) & 0x3F]; m++;
        sOutData[m] = EncodeTable[Tmp[3] & 0x3F]; m++;
    }
    //对剩余数据进行编码
    int Mod = inDataSize % 3;
    if (Mod == 1)
    {
        Tmp[1] = *inData++;
        sOutData[m] = EncodeTable[(Tmp[1] & 0xFC) >> 2]; m++;
        sOutData[m] = EncodeTable[((Tmp[1] & 0x03) << 4)]; m++;
        sOutData[m] = '='; m++;
        sOutData[m] = '='; m++;
    }
    else if (Mod == 2)
    {
        Tmp[1] = *inData++;
        Tmp[2] = *inData++;
        sOutData[m] = EncodeTable[(Tmp[1] & 0xFC) >> 2]; m++;
        sOutData[m] = EncodeTable[((Tmp[1] & 0x03) << 4) | ((Tmp[2] & 0xF0) >> 4)]; m++;
        sOutData[m] = EncodeTable[((Tmp[2] & 0x0F) << 2)]; m++;
        sOutData[m] = '='; m++;
    }

    return m;
}
int GMRCSystemLog::ZBase64Decode(const unsigned char* inData, int inDataSize, char* sOutData, int nOutDataSize)
{
    //解码表
    const char DecodeTable[] =
    {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        62, // '+'
        0, 0, 0,
        63, // '/'
        52, 53, 54, 55, 56, 57, 58, 59, 60, 61, // '0'-'9'
        0, 0, 0, 0, 0, 0, 0,
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
        13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, // 'A'-'Z'
        0, 0, 0, 0, 0, 0,
        26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38,
        39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, // 'a'-'z'
    };
    //返回值
    int nValue;
    int m, i = 0; m = 0;
    while (i < inDataSize)
    {
        if (*inData != '\r' && *inData != '\n')
        {
            nValue = DecodeTable[*inData++] << 18;
            nValue += DecodeTable[*inData++] << 12;
            sOutData[m] = (nValue & 0x00FF0000) >> 16; m++;
            if (*inData != '=')
            {
                nValue += DecodeTable[*inData++] << 6;
                sOutData[m] = (nValue & 0x0000FF00) >> 8; m++;
                if (*inData != '=')
                {
                    nValue += DecodeTable[*inData++];
                    sOutData[m]= nValue & 0x000000FF; m++;
                }
            }
            i += 4;
        }
        else// 回车换行,跳过
        {
            inData++;
            i++;
        }
    }
    return m;
}
int GMRCSystemLog::OnEAOSoftHexCharValue(char c)
{
    switch (c)
    {
    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':case '8':case '9':return c - '0';
    case 'a':case 'b':case 'c':case 'd':case 'e':case 'f':return 0x0A + (c - 'a');
    case 'A':case 'B':case 'C':case 'D':case 'E':case 'F':return 0x0A + (c - 'A');
    }
    return -1;
}
unsigned int GMRCSystemLog::OnEAOSoftHex2integer(char* sHexText, int nSort)
{
    unsigned int xVal,nVal=0;
    int             n, nLen, m, c0, c1;

    if (sHexText == NULL)return 0;
    if (sHexText[0] == 0)return 0;
    nLen = strlen(sHexText);
    if (nLen <= 0)return 0;
    if (nLen > 8)nLen = 8;
    m = 0; c0 = c1 = -1; xVal = 0;
    if (nSort == 0)
    {
        for (n = 0; n < nLen; n++)
        {
            if (c0 < 0 || c0 > 0x0F)
            {
                c0 = OnEAOSoftHexCharValue(sHexText[n]);
                continue;
            }
            c1 = OnEAOSoftHexCharValue(sHexText[n]);
            if (c1 < 0 || c0 > 0x0F)
                continue;
            xVal = ((unsigned char)c0 << 4) | c1;
            nVal = nVal * 256 + xVal;
            c0 = -1;
            c1 = -1;
        }
    }
    return nVal;
}
int GMRCSystemLog::OnEAOSoftHex2Binary(char* sHexText, unsigned char* sData, int nDataSize)//把16进制的字符转换成二进制数据
{
    int n, nLen, m, c0, c1;
    if (sHexText == NULL)
        return -1;
    nLen = strlen(sHexText);
    if (nLen <= 0)
        return 0;
    m = 0; c0 = c1 = -1;
    for (n = 0; n < nLen; n++)
    {
        if (c0 < 0 || c0 > 0x0F)
        {
            c0 = OnEAOSoftHexCharValue(sHexText[n]);
            continue;
        }
        c1 = OnEAOSoftHexCharValue(sHexText[n]);
        if (c1 < 0 || c0 > 0x0F)
            continue;
        //=====================================================
        sData[m] = ((unsigned char)c0 << 4) | c1;
        m++;
        c0 = -1;
        c1 = -1;
    }
    return m;
}
int GMRCSystemLog::OnEAOSoftBinary2Hex(unsigned char* sData, int nDataSize, char* sHexText, int nTextSize)//把二进制数据转换成16进制字符
{
    char sText[8];
    int  n;
    for (n = 0; n < nDataSize; n++)
    {
        if ((n * 2) >= nTextSize)
            break;
        sprintf(&sHexText[n * 2], "%02X", sData[n]);
    }
    return n * 2;
}
int GMRCSystemLog::OnRemoveDir(std::string dir_full_path)
{
#ifdef _WIN32
#else
    DIR* dirp = opendir(dir_full_path.c_str());
    if (!dirp)
    {
        return -1;
    }
    struct dirent *dir;
    struct stat st;
    while ((dir = readdir(dirp)) != NULL)
    {
        if (strcmp(dir->d_name, ".") == 0
            || strcmp(dir->d_name, "..") == 0)
        {
            continue;
        }
        std::string sub_path = dir_full_path + '/' + dir->d_name;
        if (lstat(sub_path.c_str(), &st) == -1)
        {
            //Log("rm_dir:lstat ",sub_path," error");
            continue;
        }
        if (S_ISDIR(st.st_mode))
        {
            if (OnRemoveFile(sub_path) == -1) // 如果是目录文件，递归删除
            {
                closedir(dirp);
                return -1;
            }
            rmdir(sub_path.c_str());
        }
        else if (S_ISREG(st.st_mode))
        {
            unlink(sub_path.c_str());     // 如果是普通文件，则unlink
        }
        else
        {
            //Log("rm_dir:st_mode ",sub_path," error");
            continue;
        }
    }
    if (rmdir(dir_full_path.c_str()) == -1)//delete dir itself.
    {
        closedir(dirp);
        return -1;
    }
    closedir(dirp);
#endif
    return 0;
}
std::string GMRCSystemLog::eaosoft_to_string(const std::wstring &wstr)
{
    unsigned len = wstr.size() * 4;
    setlocale(LC_CTYPE, "");
    char *p = new char[len];
    wcstombs(p, wstr.c_str(), len);
    std::string str(p);
    delete[] p;
    return str;
}

std::wstring GMRCSystemLog::eaosoft_to_wstring(const std::string &str)
{
    unsigned len = str.size() * 2;
    setlocale(LC_CTYPE, "");
    wchar_t *p = new wchar_t[len];
    mbstowcs(p, str.c_str(), len);
    std::wstring wstr(p);
    delete[] p;
    return wstr;
}
void GMRCSystemLog::lTrim(char * str)//去除开头的空格
{
    int i, len;

    len = strlen(str);
    for (i = 0; i < len; i++)
    {
        if (str[i] != ' ') break;
    }
    memmove(str, str + i, len - i + 1);
    return;
}
void GMRCSystemLog::rTrim(char * str)//去除末尾的空格
{
    int i, len;

    len = strlen(str);
    for (i = len - 1; i >= 0; i--)
    {
        if ((str[i] != ' ') && (str[i] != 0x0a) && (str[i] != 0x0d))  break;
    }
    str[i + 1] = 0;
    return;
}
void GMRCSystemLog::Trim(char * str)
{
    int i, len;

    //先去除左边的空格
    len = strlen(str);
    for (i = 0; i < len; i++)
    {
        if (str[i] != ' ') break;
    }
    memmove(str, str + i, len - i + 1);

    //再去除右边的空格
    len = strlen(str);
    for (i = len - 1; i >= 0; i--)
    {
        if (str[i] != ' ') break;
    }
    str[i + 1] = 0;

    return;
}
void GMRCSystemLog::TrimEx(char *pstr, char rmchr)////从pstr中删除所有rmchar字符
{
    char szOut[1024];
    memset(szOut, 0, sizeof(szOut));
    if (strlen(pstr) > sizeof(szOut))
        return;

    int index = 0;
    for (int i = 0; i < strlen(pstr); i++)
    {
        if (pstr[i] != rmchr)
        {
            szOut[index++] = pstr[i];
        }
    }
    strcpy(pstr, szOut);
}
std::string&  GMRCSystemLog::lTrim(std::string   &ss)
{
    //std::string::iterator   p = find_if(ss.begin(), ss.end(), std::not1(std::ptr_fun(std::isspace)));
    //ss.erase(ss.begin(), p);
	//在 C++11 及之后，标准库引入了 lambda 表达式，使得类似操作更加简洁、可读。上面的例子可以用 lambda 改写为：
	ss.erase(std::remove_if(ss.begin(), ss.end(), [](char c) { return !isspace(c); }), ss.end());
    return  ss;
}

std::string&  GMRCSystemLog::rTrim(std::string   &ss)
{
    //std::string::reverse_iterator  p = find_if(ss.rbegin(), ss.rend(), std::not1(std::ptr_fun(std::isspace)));
    //ss.erase(p.base(), ss.end());
	ss.erase(std::remove_if(ss.begin(), ss.end(), [](char c) { return !isspace(c); }), ss.end());
    return   ss;
}

std::string& GMRCSystemLog::Trim(std::string   &st)
{
    lTrim(rTrim(st));
    return   st;
}
std::string GMRCSystemLog::LTrim(const std::string& str)
{
    return str.substr(str.find_first_not_of(" \n\r\t"));
}

std::string GMRCSystemLog::RTrim(const std::string& str)
{
    return str.substr(0, str.find_last_not_of(" \n\r\t") + 1);
}

std::string GMRCSystemLog::Trim(const std::string& str)
{
    return LTrim(RTrim(str));
}

bool GMRCSystemLog::OnRemoveFile(std::string file_name)
{
#ifdef _WIN32
    ::DeleteFileA(file_name.data());
#else
    std::string file_path = file_name;
    struct stat st;
    if (lstat(file_path.c_str(), &st) == -1) {
        return EXIT_FAILURE;
    }
    if (S_ISREG(st.st_mode)) {
        if (unlink(file_path.c_str()) == -1) {
            return EXIT_FAILURE;
        }
    }
    else if (S_ISDIR(st.st_mode)) {
        if (file_name == "." || file_name == "..") {
            return EXIT_FAILURE;
        }
        if (OnRemoveDir(file_path) == -1)//delete all the files in dir.
        {
            return EXIT_FAILURE;
        }
    }
#endif
    return EXIT_SUCCESS;
}

#ifdef USED_CRYPTOPP
std::string GMRCSystemLog::encryptAESECBBase64(const std::string& plaintext, const std::string& key)
{
    std::string ciphertext;
  try
     { 
      CryptoPP::AES::Encryption aesEncryption(reinterpret_cast<const unsigned char*>(key.data()), CryptoPP::AES::DEFAULT_KEYLENGTH);
      CryptoPP::ECB_Mode_ExternalCipher::Encryption ecbEncryption(aesEncryption, reinterpret_cast<const unsigned char*>(key.data()));
      
      CryptoPP::StringSource(plaintext, true,
          new CryptoPP::StreamTransformationFilter(ecbEncryption,
              new CryptoPP::Base64Encoder(
				  //在Crypto++库中，Base64Encoder 默认会在编码的输出中插入换行符，通常是每76个字符一个换行符。这是符合 Base64 的标准规范的，但有时在实际应用中并不需要换行符。
				  // 为了不增加换行符，可以使用 Base64Encoder 的构造函数选项 newlines，将其设置为 false。
                  new CryptoPP::StringSink(ciphertext),false // 禁用换行符
              )
          )
      );
  } 
  catch (const std::exception &e) 
  {
      ciphertext="";
  }  
  return ciphertext;
}
std::string GMRCSystemLog::decryptAESECBBase64(const std::string& ciphertext, const std::string& key)
{
    std::string decryptedtext;
  try
  { 
      std::string encoded;
      CryptoPP::StringSource(ciphertext, true,new CryptoPP::Base64Decoder(new CryptoPP::StringSink(encoded)));
      
      CryptoPP::AES::Decryption aesDecryption(reinterpret_cast<const unsigned char*>(key.data()), CryptoPP::AES::DEFAULT_KEYLENGTH);
      CryptoPP::ECB_Mode_ExternalCipher::Decryption ecbDecryption(aesDecryption, reinterpret_cast<const unsigned char*>(key.data()));
      
      CryptoPP::StreamTransformationFilter stfDecryptor(ecbDecryption, new CryptoPP::StringSink(decryptedtext));
      stfDecryptor.Put(reinterpret_cast<const unsigned char*>(encoded.c_str()), encoded.size());
      stfDecryptor.MessageEnd();
    }
    catch (const std::exception &e) 
  {
      decryptedtext="";
  }  
  return decryptedtext;
}
#endif

/*
#include <stdio.h>

int main() {
	char value[256];
	const char *filename = "config.ini";
	const char *section = "Settings";
	const char *key = "Username";

	// 读取配置
	if (eao_ini_value_read(filename, section, key, value, sizeof(value)) == 0) {
		printf("Value: %s\n", value);
	} else {
		printf("Failed to read value\n");
	}

	// 写入配置
	if (eao_ini_value_write(filename, section, key, "NewUser") == 0) {
		printf("Successfully wrote value\n");
	} else {
		printf("Failed to write value\n");
	}

	return 0;
}

*/
#define MAX_LINE_LENGTH 1024
// Function to trim whitespace
char * GMRCSystemLog::eao_ini_value_trim(char *str)
{
	char *end;
	while (*str == ' ' || *str == '\t') str++; // Leading spaces
	if (*str == 0) return str; // Empty string
	end = str + strlen(str) - 1;
	while (end > str && (*end == ' ' || *end == '\t' || *end == '\n')) end--;
	*(end + 1) = 0;
	return str;
}
// Function to read a value from an INI file
int GMRCSystemLog::eao_ini_value_read(const char *filename, const char *section, const char *key, char *value, size_t value_size)
{
	FILE *file = fopen(filename, "r");
	if (!file) return -1;

	char line[MAX_LINE_LENGTH];
	int in_section = 0;

	while (fgets(line, sizeof(line), file)) {
		char *trimmed = eao_ini_value_trim(line);

		if (trimmed[0] == ';' || trimmed[0] == '#') continue; // Comment line
		if (trimmed[0] == '[') { // Section header
			in_section = (strncmp(trimmed + 1, section, strlen(section)) == 0 && trimmed[strlen(section) + 1] == ']');
		}
		else if (in_section && strstr(trimmed, "=")) {
			char *eq = strchr(trimmed, '=');
			*eq = 0;
			char *key_trimmed = eao_ini_value_trim(trimmed);
			char *value_trimmed = eao_ini_value_trim(eq + 1);

			if (strcmp(key_trimmed, key) == 0) {
				strncpy(value, value_trimmed, value_size - 1);
				value[value_size - 1] = 0; // Ensure null-termination
				fclose(file);
				return 0;
			}
		}
	}

	fclose(file);
	return -1;
}

// Function to write a value to an INI file
int GMRCSystemLog::eao_ini_value_write(const char *filename, const char *section, const char *key, const char *value) 
{
	FILE *file = fopen(filename, "r");
	FILE *temp = fopen("temp.ini", "w");
	if (!file || !temp) return -1;

	char line[MAX_LINE_LENGTH];
	int in_section = 0, key_written = 0;

	while (fgets(line, sizeof(line), file)) {
		char *trimmed = eao_ini_value_trim(line);
		if (trimmed[0] == '[') {
			if (in_section && !key_written) {
				fprintf(temp, "%s=%s\n", key, value);
				key_written = 1;
			}
			in_section = (strncmp(trimmed + 1, section, strlen(section)) == 0 && trimmed[strlen(section) + 1] == ']');
		}
		else if (in_section && strstr(trimmed, "=")) {
			char *eq = strchr(trimmed, '=');
			*eq = 0;
			char *key_trimmed = eao_ini_value_trim(trimmed);

			if (strcmp(key_trimmed, key) == 0) {
				fprintf(temp, "%s=%s\n", key, value);
				key_written = 1;
				continue;
			}
		}
		fprintf(temp, "%s\n", line);
	}

	if (in_section && !key_written) {
		fprintf(temp, "%s=%s\n", key, value);
	}

	fclose(file);
	fclose(temp);
	remove(filename);
	rename("temp.ini", filename);

	return 0;
}
