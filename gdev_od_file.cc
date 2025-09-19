#include "stdafx.h"
#include "gbase_log.h"
#include "gbase_cv_directory.h"
#ifdef _WINDOWS
	#include <iostream>
	#include <windows.h>
	#include <io.h>
	#include "time.h"
#endif // _WINDOWS
#include "gdev_od_file.h"
//**************************************************************************************************************************************************
#include "gbase_ini.h"
#include "gbase_log.h"
extern GMRCSystemLog           m_oLog;

/*
1、打开和关闭图像存储的开关，缺省的【m_nSaveOKImage=0,m_nSaveNGImage=1】。
2、存储NG/OK图像和识别内容。
3、设置图像存储的压缩比例，缺省比例95.
4、设置图像存储时长，超过该时间则删除,缺省保留7天。
*/

GMRCODFileMgr::GMRCODFileMgr()
{

	memset(m_strLastSaveImageOK,0,sizeof(m_strLastSaveImageOK));
	memset(m_strLastSaveImageNG,0,sizeof(m_strLastSaveImageNG));
	memset(m_strSaveNGImagePath,0,sizeof(m_strSaveNGImagePath));
	memset(m_strSaveOKImagePath,0,sizeof(m_strSaveOKImagePath));
	memset(m_strSaveLogDataPath,0,sizeof(m_strSaveLogDataPath));
	m_nSaveOKImage = 0;
	m_nSaveNGImage = 1;
	m_nImageCompressQuality = 75;
	m_nUserDataRemainDay=3;
	m_pCCTV = NULL;
	m_nImageClearLastDay = -1;
	m_nCountOK = -1;
	m_nCountNG = -1;
	m_nTotalCountOK = 0;
	m_nTotalCountNG = 0;
}

GMRCODFileMgr::~GMRCODFileMgr()
{
    OnUninitialize();
}
int	GMRCODFileMgr::OnInitialize(char* sCaption,char* sDevGUID,int nScoutTime)
{
    return GMRCStocker::OnInitialize(sCaption,sDevGUID,nScoutTime);
}
void GMRCODFileMgr::OnUninitialize()
{
    GMRCStocker::OnUninitialize();
}
/*
#include <time.h>
#ifdef WIN32
#  include <windows.h>
#else
#  include <sys/time.h>
#endif
#ifdef WIN32
int
gettimeofday(struct timeval *tp, void *tzp)
{
  time_t clock;
  struct tm tm;
  SYSTEMTIME wtm;
  GetLocalTime(&wtm);
  tm.tm_year   = wtm.wYear - 1900;
  tm.tm_mon   = wtm.wMonth - 1;
  tm.tm_mday   = wtm.wDay;
  tm.tm_hour   = wtm.wHour;
  tm.tm_min   = wtm.wMinute;
  tm.tm_sec   = wtm.wSecond;
  tm. tm_isdst  = -1;
  clock = mktime(&tm);
  tp->tv_sec = clock;
  tp->tv_usec = wtm.wMilliseconds * 1000;
  return (0);
}
#endif
*/
double GMRCODFileMgr::OnCounterNGRate(int nYear, int nMonth, int nDay, double* dblRate, int* nOKCount , int* nNGCount)
{
	double	dblOK, dblNG;
	char	sPath[400];

	snprintf(sPath, sizeof(sPath), "%s\\DataCounter\\Counter_%04d%02d%02d.log", GMRCSystemLog::OnGetCurrentPath(), nYear, nMonth, nDay);
	std::ifstream	fin(sPath,std::ios::in);
	std::string		sLine;
	char*			sToken;
	int				n;

	if(dblRate!=NULL)
		(*dblRate)= 0.0;
	if (nOKCount != NULL)
		(*nOKCount) = 0;
	if (nNGCount != NULL)
		(*nNGCount) = 0;

	if (!fin.is_open())
		return 0.0;
	dblOK = dblNG = 0.0;
	do 
	{
		memset(sPath,0,sizeof(sPath));
		fin.getline(sPath, sizeof(sPath));

		/* 获取第一个子字符串 */
		sToken = strtok(sPath, ",");
		n = 0;
		/* 继续获取其他的子字符串 */
		while (sToken != NULL) 
		{
			switch (n)
			{
			case 1:dblOK+=atof(&sToken[3]); break;
			case 2:dblNG+=atof(&sToken[3]); break;
			}
			sToken = strtok(NULL, ","); n++;
		}
	} while (!fin.eof());
	fin.close();
	if((dblOK+ dblNG)<1)
		return 0.0;

	if (dblRate != NULL)
		(*dblRate) = (dblNG*100.0) / (dblOK + dblNG);
	if (nOKCount != NULL)
		(*nOKCount) = (int)dblOK;
	if (nNGCount != NULL)
		(*nNGCount) = (int)dblNG;

	return (dblNG*100.0) / (dblOK+ dblNG);
}
void GMRCODFileMgr::OnCounterDataSave()
{
	FILE*	fp;
	char	sPath[400];
	int		nYear, nMonth, nDay;

	memset(sPath,0,sizeof(sPath));

	snprintf(sPath, sizeof(sPath), "%s\\DataCounter", GMRCSystemLog::OnGetCurrentPath());
	if(!GMRCSystemLog::OnDirExists(sPath))
		GMRCSystemLog::OnCreatDir(sPath);
	memset(sPath, 0, sizeof(sPath));
	GMRCSystemLog::GetXDateTime(&nYear, &nMonth, &nDay);
	snprintf(sPath,sizeof(sPath),"%s\\DataCounter\\Counter_%04d%02d%02d.log", GMRCSystemLog::OnGetCurrentPath(), nYear, nMonth, nDay);
	fp = fopen(sPath, "ab");
	if (fp == NULL)
		return;
	memset(sPath, 0, sizeof(sPath));
	snprintf(sPath, sizeof(sPath), "Time:%s,OK:%I64d,NG:%I64d\r\n", GMRCSystemLog::GetCurrentDataTime(), m_nCountOK, m_nCountNG);
	fwrite(sPath,1,strlen(sPath),fp);
	fclose(fp);

}
void GMRCODFileMgr::OnCounterReset()
{
	if (m_nCountOK >= 0 && m_nCountNG >= 0)//不是第一次
		OnCounterDataSave();

	time(&m_oTimeStart);

	m_nCountOK = 0;
	m_nCountNG = 0;
}
void GMRCODFileMgr::OnCounterFinish()
{
	if (m_nCountOK >= 0 && m_nCountNG >= 0)
		OnCounterDataSave();
}
void GMRCODFileMgr::OnCounter(int nOK)
{
	if (nOK)
	{
		m_nCountOK++;
		m_nTotalCountOK++;
	}
	else
	{
		m_nTotalCountNG++;
		m_nCountNG++;
	}
}
int	GMRCODFileMgr::DevInit(GBaseIni& oConfig)
{
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	m_nUserDataRemainDay = oConfig.iniGetInt("System", "UserImageRemainDay", 3);
	m_nImageCompressQuality= oConfig.iniGetInt("System", "SaveImageCompressQuality", 75);
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	memset(m_strSaveNGImagePath,0,sizeof(m_strSaveNGImagePath));
	oConfig.iniGetString("System","SaveNGImagePath",m_strSaveNGImagePath,sizeof(m_strSaveNGImagePath),"");
	m_nSaveNGImage =  oConfig.iniGetInt("System", "SaveNGImageUser", 1);

	memset(m_strSaveOKImagePath,0,sizeof(m_strSaveOKImagePath));
	oConfig.iniGetString("System","SaveOKImagePath",m_strSaveOKImagePath,sizeof(m_strSaveOKImagePath),"");
	m_nSaveOKImage = oConfig.iniGetInt("System", "SaveOKImageUser", 0);
	memset(m_strSaveImageExt,0,sizeof(m_strSaveImageExt));
	oConfig.iniGetString("System","SaveImageExt", m_strSaveImageExt,sizeof(m_strSaveImageExt),"jpg");
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	return GMRCStocker::DevInit("","");
}

int GMRCODFileMgr::DevStart()
{
    return GMRCStocker::DevStart();
}
void GMRCODFileMgr::DevStop()
{
    GMRCStocker::DevStop();
}
void  GMRCODFileMgr::OnConfigSave(std::string strConfigFileName, std::string strSectionName)
{
	GBaseIni		oConfig(strConfigFileName.c_str());

	oConfig.iniSetString(strSectionName.c_str(), "SaveNGImagePath",(char*)m_strSaveNGImagePath);
	oConfig.iniSetInt(strSectionName.c_str(), "SaveNGImage", m_nSaveNGImage);

	oConfig.iniSetString(strSectionName.c_str(), "SaveOKImagePath",(char*)m_strSaveOKImagePath);
	oConfig.iniSetInt(strSectionName.c_str(), "SaveOKImage", m_nSaveOKImage);

	oConfig.iniSetInt(strSectionName.c_str(), "ImageCompressQuality", m_nImageCompressQuality);
	oConfig.iniSetInt(strSectionName.c_str(), "UserDataRemainDay", m_nUserDataRemainDay);

}
void GMRCODFileMgr::OnSystemInfo(int nDevStatus, int nLight)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
#ifdef _WINDOWS
	try
	{
		SYSTEMTIME	ost;

		GetLocalTime(&ost);

		m_oMasterInfo.sYear = (unsigned char)(ost.wYear - 2000);//2000+
		m_oMasterInfo.sMonth = (unsigned char)ost.wMonth;
		m_oMasterInfo.sDay = (unsigned char)ost.wDay;
		m_oMasterInfo.sHour = (unsigned char)ost.wHour;
		m_oMasterInfo.sMinute = (unsigned char)ost.wMinute;
		m_oMasterInfo.sSecond = (unsigned char)ost.wSecond;

		m_oMasterInfo.sLight = (unsigned char)nLight;

		m_oMasterInfo.sWIFIRate = (unsigned char)GMRCSystem::GetWIFIUsage();		/* 网络强度 */
		m_oMasterInfo.sCPURate = (unsigned char)GMRCSystem::GetCPUUsage();			/* 当前CPU利用率 */
		m_oMasterInfo.sDiskRate = (unsigned char)GMRCSystem::GetCurrentDiskUsage();	/* 当前磁盘利用率 */
		m_oMasterInfo.sMemoryRate = (unsigned char)GMRCSystem::GetMemoryUsage();		/* 0-正常检测,1-NG停机,2-NG开机后等待 */
		m_oMasterInfo.sRunStatus = (unsigned char)nDevStatus;						/* 0-正常检测,1-NG停机,2-NG开机后等待 */
		m_oMasterInfo.sCPUTemperature = (unsigned char)GMRCSystem::GetCPUTemperature();	/* CPU当前温度 */
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"Failed[%d],%s", ::GetLastError(), CChineseCodeLib::GetLastErrorDescription().GetBuffer(0));
	}

#endif
}
int	GMRCODFileMgr::OnProcesserDataFile()
{
	if (m_nImageClearLastDay <= 0)
		GMRCSystemLog::GetXDateTime(NULL, NULL, &m_nImageClearLastDay, NULL, NULL);
	else
	{
#ifdef _SHIT_
#ifdef _WINDOWS
		static double dblDataFileCheckerTime = 0;/* The number of milliseconds.毫秒数 */
		if ((GetTickCount64() - dblDataFileCheckerTime) < 300000)
			return 0;
		dblDataFileCheckerTime = GetTickCount64();
#else
		struct timeval tv;
		struct tm* ptm;
		//char time_string[40];
		static long lDataFileCheckerTime =0;

		/* 获得日期时间，并转化为 struct tm。 */
		gettimeofday(&tv, NULL);
		ptm = localtime(&tv.tv_sec);
		/* 格式化日期和时间，精确到秒为单位。*/
		//strftime(time_string, sizeof(time_string), "%Y - %m - %d %H:%M : %S", ptm);
		/* 从微秒计算毫秒。*/
		if ((tv.tv_usec / 1000 - lDataFileCheckerTime) < 300000)
			return 0;
		lDataFileCheckerTime = tv.tv_usec / 1000;
		/* 以秒为单位打印格式化后的时间日期，小数点后为毫秒。*/
		//printf("%s. % 03ld\n", time_string, milliseconds);
#endif // _WINDOWS
#endif

		int nUserDay=0;
		GMRCSystemLog::GetXDateTime(NULL, NULL, &nUserDay, NULL, NULL);
		if (m_nImageClearLastDay == nUserDay)
			return 0;
		m_nImageClearLastDay = nUserDay;
	}
	if(m_strSaveNGImagePath[0]!=0)
		OnDateFileClear(m_strSaveNGImagePath, NULL, NULL, NULL);
	if(m_strSaveOKImagePath[0]!=0)
		OnDateFileClear(m_strSaveOKImagePath, NULL, NULL, NULL);

	return 0;
}
int GMRCODFileMgr::OnProcesserCenter()
{
    if(!CheckObjectDetect() || m_pCCTV ==NULL)
        return 0;
	OnSystemInfo();

	OnProcesserDataFile();//清理数据文件

    /*
	SImgProcTask* pTask;
    for(;;)
    {
        pTask = m_pCCTV->m_oFrameMgr.GetUsed();
        if(pTask==NULL || isFinished())
            return 0;
        OnTaskProc(pTask);
			m_pCCTV->m_oFrameMgr.SetFree(pTask);
    }
	*/
	return 1;
}
void GMRCODFileMgr::OnTaskProc(SImgProcTask* pTask)
{
	if (pTask == NULL)
		return;
	//if (pTask->iElemSize)
	//	OnSaveOKImage(cv::cvarrToMat(pTask->xImage), pTask->nTargets, pTask->oTargets, pTask);
	//else
	//	OnSaveNGImage(cv::cvarrToMat(pTask->xImage), pTask->nTargets, pTask->oTargets, pTask);
}

char* GMRCODFileMgr::GetSaveNGImageFullPath(char* sFileName, int nIncludeFileName)
{
	static char sODFullFile[400];

	memset(sODFullFile, 0, sizeof(sODFullFile));
	if (sFileName == NULL)
		return sODFullFile;
	if (sFileName[0] == 0)
		return sODFullFile;

	GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sFileName, m_strSaveNGImagePath), sODFullFile, sizeof(sODFullFile));
	if (nIncludeFileName)
		strcat(sODFullFile, sFileName);
#ifdef _WINDOWS
	for (int n = 0; n < strlen(sODFullFile); n++)
	{
		if (sODFullFile[n] == '/')
			sODFullFile[n] = '\\';
	}
#endif // _WINDOWS

	return sODFullFile;
}
char* GMRCODFileMgr::GetSaveOKImageFullPath(char* sFileName, int nIncludeFileName)
{
	static char sODFullFile[400];

	memset(sODFullFile, 0, sizeof(sODFullFile));
	if (sFileName == NULL)
		return sODFullFile;
	if (sFileName[0] == 0)
		return sODFullFile;

	GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sFileName, m_strSaveOKImagePath), sODFullFile, sizeof(sODFullFile));
	if (nIncludeFileName)
		strcat(sODFullFile, sFileName);
#ifdef _WINDOWS
	for (int n = 0; n < strlen(sODFullFile); n++)
	{
		if (sODFullFile[n] == '/')
			sODFullFile[n] = '\\';
	}
#endif // _WINDOWS
	return sODFullFile;
}
void GMRCODFileMgr::OnSaveNGImageOriginal(cv::Mat& oFrame)
{
	char            sODFullFile[400], sImg[400], strImageFileName[400];

	try
	{
		{
			std::unique_lock<std::mutex> lock(m_oMutexFinish);
			if (m_nSaveNGImage == 0 || oFrame.empty() || m_strSaveNGImagePath[0] == 0)
				return;
		}
		memset(strImageFileName, 0, sizeof(strImageFileName));


		memset(sImg, 0, sizeof(sImg));
		memset(sODFullFile, 0, sizeof(sODFullFile));
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchiveFileName((char*)"ng_text",NULL), sImg, sizeof(sImg));
		strcpy(strImageFileName, sImg);

		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sImg, m_strSaveNGImagePath), sODFullFile, sizeof(sODFullFile));
		GMRCSystemLog::OnCreatDir(sODFullFile);

		strcat(sODFullFile, sImg);
		strcat(sODFullFile, "_O.");
		strcat(sODFullFile, m_strSaveImageExt);

		std::vector<int> compress_params;
		compress_params.push_back(cv::IMWRITE_JPEG_QUALITY);
		compress_params.push_back(m_nImageCompressQuality);

		cv::imwrite(sODFullFile, oFrame, compress_params);
		strcpy(m_strLastSaveImageNG, sODFullFile);
		
	}
	catch (cv::Exception& ecv)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"opencv error,%s", ecv.what());
	}
	catch (std::exception& esd)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"std error,%s", esd.what());
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"unknow error...");
	}
}
void GMRCODFileMgr::OnSaveNGImage(cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget, XEAOFrameTask* pTask)
{
	char            sODFullFile[400], sImg[400], strImageFileName[400];

	try
	{
		{
			std::unique_lock<std::mutex> lock(m_oMutexFinish);
			if (m_nSaveNGImage == 0|| oFrame.empty() || m_strSaveNGImagePath[0] == 0)
				return;
		}
		memset(strImageFileName, 0, sizeof(strImageFileName));


		memset(sImg, 0, sizeof(sImg));
		memset(sODFullFile, 0, sizeof(sODFullFile));
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchiveFileName((char*)"ng_text", m_strSaveImageExt), sImg, sizeof(sImg));
		strcpy(strImageFileName, sImg);

		if (pTask != NULL)
			GMRCSystemLog::EAOSoftCharCopy(sImg, pTask->sImageName,sizeof(pTask->sImageName));
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sImg, m_strSaveNGImagePath), sODFullFile, sizeof(sODFullFile));
		GMRCSystemLog::OnCreatDir(sODFullFile);

		strcat(sODFullFile, sImg);
		

		std::vector<int> compress_params;
		compress_params.push_back(cv::IMWRITE_JPEG_QUALITY);
		compress_params.push_back(m_nImageCompressQuality);

		cv::imwrite(sODFullFile, oFrame, compress_params);
		strcpy(m_strLastSaveImageNG,sODFullFile);
		if (nTargetCount > 0 && nTargetCount <= MAX_DETECT_OBJECT_COUNT && pTarget != NULL)
		{
			strcat(sODFullFile, ".txt");
			FILE* fp = fopen(sODFullFile, "wb");
			char  sData[1024];
			if (fp == NULL)
				return;
			for (int n = 0; n < nTargetCount; n++)
			{
				snprintf(sData, sizeof(sData), "#%3d),[%d][%3.2f][%s][%dx%d,%dx%d]\r\n", n + 1, pTarget[n].nIndex, pTarget[n].fProb, pTarget[n].sName, pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight);
				fwrite(sData, 1, strlen(sData), fp);
			}
			fwrite(sODFullFile, 1, strlen(sODFullFile), fp);
			fclose(fp);
		}
	}
	catch (cv::Exception& ecv)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"opencv error,%s", ecv.what());
	}
	catch (std::exception& esd)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"std error,%s", esd.what());
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"unknow error...");
	}
}
void GMRCODFileMgr::OnSaveOKImage(cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget, XEAOFrameTask* pTask)
{
	char            sODFullFile[400], sImg[400];
	try
	{
		{
			std::unique_lock<std::mutex> lock(m_oMutexFinish);
			if (m_nSaveOKImage == 0 || oFrame.empty() || m_strSaveOKImagePath[0] == 0)
				return;
		}
		memset(sImg, 0, sizeof(sImg));
		memset(sODFullFile, 0, sizeof(sODFullFile));
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchiveFileName((char*)"ok_text", "jpg"), sImg, sizeof(sImg));
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sImg, m_strSaveOKImagePath), sODFullFile, sizeof(sODFullFile));
		GMRCSystemLog::OnCreatDir(sODFullFile);

		strcat(sODFullFile, sImg);
		if (pTask != NULL)
			GMRCSystemLog::EAOSoftCharCopy(sImg, pTask->sImageName, sizeof(pTask->sImageName));

		std::vector<int> compress_params;
		compress_params.push_back(cv::IMWRITE_JPEG_QUALITY);
		compress_params.push_back(m_nImageCompressQuality);

		cv::imwrite(sODFullFile, oFrame, compress_params);
		strcpy(m_strLastSaveImageOK, sODFullFile);
		if (nTargetCount > 0 && nTargetCount <= MAX_DETECT_OBJECT_COUNT && pTarget != NULL)
		{
			strcat(sODFullFile, ".txt");
			FILE* fp = fopen(sODFullFile, "wb");
			char  sData[1024];
			if (fp == NULL)
				return;
			for (int n = 0; n < nTargetCount; n++)
			{
				snprintf(sData, sizeof(sData), "#%3d),[%d][%3.2f][%s][%dx%d,%dx%d]\r\n", n + 1, pTarget[n].nIndex, pTarget[n].fProb, pTarget[n].sName, pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight);
				fwrite(sData, 1, strlen(sData), fp);
			}
			fwrite(sODFullFile, 1, strlen(sODFullFile), fp);
			fclose(fp);
		}
	}
	catch (cv::Exception& ecv)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"opencv error,%s", ecv.what());
	}
	catch (std::exception& esd)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"std error,%s", esd.what());
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"unknow error...");
	}
}

int	GMRCODFileMgr::GetImageSaveOK()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nSaveOKImage;
}
int	GMRCODFileMgr::GetImageSaveNG()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nSaveNGImage;
}
int	GMRCODFileMgr::SetImageSaveOK(int nSave)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nSaveOKImage = nSave;
	return m_nSaveOKImage;
}
int	GMRCODFileMgr::SetImageSaveNG(int nSave)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nSaveNGImage = nSave;
	return m_nSaveNGImage;
}
void GMRCODFileMgr::OnDateFileClear(const char*  strBasePath, const char* strPrefix, const char* strYear, const char* strMonth)
{
	//_rmdir()
	//RemoveDirectory();
	if (strBasePath==NULL)
		return;
	if (strBasePath[0]==NULL)
		return;
	std::vector<std::string> oPaths = xcvDirectory::GetListFolders(strBasePath, "*.*", false);
	for (int n = 0; n < oPaths.size(); n++)
	{
		char strSubPath[400];
		memset(strSubPath,0,sizeof(strSubPath));
		snprintf(strSubPath,sizeof(strSubPath),"%s\\%s\\", strBasePath, oPaths[n].c_str());
		if (strPrefix == NULL && strYear == NULL && strMonth == NULL)
			OnDateFileClear(strSubPath, oPaths[n].c_str(), NULL, NULL);
		else if (strPrefix != NULL && strYear == NULL && strMonth == NULL)
			OnDateFileClear(strSubPath, strPrefix, oPaths[n].c_str(), strMonth);
		else if (strPrefix != NULL && strYear != NULL && strMonth == NULL)
			OnDateFileClear(strSubPath, strPrefix, strYear, oPaths[n].c_str());
		else
			OnDateFileDelete(strSubPath, strPrefix, strYear, strMonth, oPaths[n].c_str());
	}
}
int	GMRCODFileMgr::OnDateText2Integer(const char* sText)
{
	if (sText == NULL)
		return 0;
	if (sText[0] == 0)
		return 0;
	for (int n = 0; n < strlen(sText); n++)
	{
		if (sText[n] >= '0' && sText[n] <= '9')
			return atoi(&sText[n]);
	}
	return 0;
}
void GMRCODFileMgr::OnDateFileDelete(const char*  strBasePath, const char* strPrefix, const char* strYear, const  char* strMonth, const char* strDay)
{
	/*
	COleDateTime odt, xdt;
	//================================================================
	if (strYear == NULL || strMonth == NULL || strDay == NULL)
		return;
	odt = COleDateTime::GetCurrentTime();
	xdt.SetDateTime(OnDateText2Integer(strYear), OnDateText2Integer(strMonth), OnDateText2Integer(strDay), odt.GetHour(), odt.GetMinute(), odt.GetSecond());
	if ((odt.m_dt - xdt.m_dt) < nDay)
		return;
	m_oLog.OnLogText(__FUNCTION__, (char*)"BasePath:%s[%s][%s][%s][%s]", strBasePath, strPrefix, strYear, strMonth, strDay);
	OnRemoveDirectory(strBasePath);
	*/
	int nYear, nMonth, nDay;


	time_t oNow = time(NULL);
	time_t oUsr = eaosoft_datetime2time_t(OnDateText2Integer(strYear), OnDateText2Integer(strMonth), OnDateText2Integer(strDay),0,0,0);

	if (abs(oNow - oUsr) < (m_nUserDataRemainDay * 86400))
		return;
	m_oLog.OnLogText(__FUNCTION__, (char*)"BasePath:%s[%s][%s][%s][%s]", strBasePath, strPrefix, strYear, strMonth, strDay);
	OnRemoveDirectory(strBasePath);
}
void eaosoft_gettimeofday(struct timeval *tp)
{
#ifdef _WINDOWS
	uint64_t intervals;
	FILETIME ft;

	GetSystemTimeAsFileTime(&ft);

	/*
	 * A file time is a 64-bit value that represents the number
	 * of 100-nanosecond intervals that have elapsed since
	 * January 1, 1601 12:00 A.M. UTC.
	 *
	 * Between January 1, 1970 (Epoch) and January 1, 1601 there were
	 * 134744 days,
	 * 11644473600 seconds or
	 * 11644473600,000,000,0 100-nanosecond intervals.
	 *
	 * See also MSKB Q167296.
	 */

	intervals = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
	intervals -= 116444736000000000;

	tp->tv_sec = (long)(intervals / 10000000);
	tp->tv_usec = (long)((intervals % 10000000) / 10);
#else
	gettimeofday(tp,NULL);
#endif // _WINDOWS

}
void GMRCODFileMgr::OnRemoveDirectory(const char* strPath)
{
	int n;

	if (strPath == NULL)
		return;
	m_oLog.OnLogText(__FUNCTION__, (char*)"Directory:%s", strPath);
	std::vector<std::string> oPaths = xcvDirectory::GetListFolders(strPath, "*.*", true);
	std::vector<std::string> oFiles = xcvDirectory::GetListFiles(strPath, "*.*", true);

	for (n = 0; n < oFiles.size(); n++)
#ifdef _WINDOWS
		::DeleteFile(oFiles[n].c_str());
#else
		remove(oFiles[n].c_str());
#endif
	for (n = 0; n < oPaths.size(); n++)
		OnRemoveDirectory(oPaths[n].c_str());
#ifdef _WINDOWS
	::RemoveDirectory(strPath);
#else
	rmdir(oFiles[n].c_str());
#endif // _WINDOWS

}
#ifdef _WINDOWSx
void GMRCODFileMgr::Time_tToFileTime(FILETIME &ft, time_t time)
{
	ULARGE_INTEGER ui;
	ui.QuadPart = (LONGLONG)(time * 10000000) + (LONGLONG)(116444736000000000);
	ft.dwLowDateTime = ui.LowPart;
	ft.dwHighDateTime = ui.HighPart;
}
/* 反推SYSTEMTIME隔N天之后的SYSTEMTIME */
void GMRCODFileMgr::GetOffsetDaysTime(const SYSTEMTIME &stSrc, int offDays, SYSTEMTIME &stDst)
{
	FILETIME fTimeSrc = { 0, 0 };
	SystemTimeToFileTime(&stSrc, &fTimeSrc);
	time_t tmSrc = FileTimeToTime_t(fTimeSrc);
	time_t tmDst = tmSrc + 24*60*60 * offDays;
	FILETIME fTimeDst = { 0, 0 };
	Time_tToFileTime(fTimeDst, tmDst);
	FileTimeToSystemTime(&fTimeDst, &stDst);
}
time_t GMRCODFileMgr::FileTimeToTime_t(const FILETIME &ft)
{
	ULARGE_INTEGER ui;
	ui.LowPart = ft.dwLowDateTime;
	ui.HighPart = ft.dwHighDateTime;
	return ((LONGLONG)(ui.QuadPart - 116444736000000000) / 10000000);
}

int GMRCODFileMgr::GetDiffSeconds(const SYSTEMTIME &t1, const SYSTEMTIME &t2)
{
	FILETIME fTime1 = { 0, 0 };
	FILETIME fTime2 = { 0, 0 };
	SystemTimeToFileTime(&t1, &fTime1);
	SystemTimeToFileTime(&t2, &fTime2);

	time_t tt1 = FileTimeToTime_t(fTime1);
	time_t tt2 = FileTimeToTime_t(fTime2);

	return (int)(tt2 - tt1);
}

int GMRCODFileMgr::GetDiffDays(const SYSTEMTIME &t1, const SYSTEMTIME &t2)
{
	int diffSeconds = GetDiffSeconds(t1, t2);
	return diffSeconds / (24 * 3600);
}
#else
#endif


time_t GMRCODFileMgr::eaosoft_datetime2time_t(int year, int month, int day, int hour, int minute, int second)
{
	tm info = { 0 };
	info.tm_hour = hour;
	info.tm_sec = second;
	info.tm_min = minute;
	info.tm_year = year - 1900;
	info.tm_mon = month - 1;
	info.tm_mday = day;
	time_t t = mktime(&info);
	return t;
}
#ifndef _WINDOWS
/*
//Recursively delete all the file in the directory.
int GMRCODFileMgr::xrm_dir(std::string dir_full_path)
{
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
			if (rm_dir(sub_path) == -1) // 如果是目录文件，递归删除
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
	return 0;
}

//Remove files or dirs
bool GMRCODFileMgr::XRemoveFile(std::string file_name)
{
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
		if (rm_dir(file_path) == -1)//delete all the files in dir.
		{
			return EXIT_FAILURE;
		}
	}
	return EXIT_SUCCESS;
}
*/
#endif