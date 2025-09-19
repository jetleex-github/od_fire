#ifndef __EAOSOFT_JETLEEX_OBJECT_DETECT_FILEMGR_20220328_161278__HXX__
#define __EAOSOFT_JETLEEX_OBJECT_DETECT_FILEMGR_20220328_161278__HXX__
#include "gbase_stocker.h"
#include "gbase_ini.h"
#include "gmrc_od_base.h"
#include "gmrc_av_util.h"
#include <time.h>
#ifdef _WINDOWS
#else
#ifndef _EAO_GAME_
#include <sys/time.h>
#include <unistd.h>
#endif
#endif // _WINDOWS

//=============================================================================================
class GMRCODCtrlCenter;
//============================================================================================
class GMRCODFileMgr : public GMRCStocker
{
public:
    GMRCODFileMgr();
    virtual ~GMRCODFileMgr();
public:
    int								OnInitialize(char* sCaption,char* sDevGUID,int nScoutTime);
    void  							OnUninitialize();
    virtual int						DevInit(GBaseIni& oConfig);
    virtual int						DevStart();
    virtual void					DevStop();
	virtual void                    OnConfigSave(std::string, std::string strSectionName = "ODFileMgr");
	int								GetImageSaveOK();
	int								GetImageSaveNG();
	int								SetImageSaveOK(int nSave = 1);
	int								SetImageSaveNG(int nSave = 1);
	char*                           GetSaveNGImagePath() { return m_strSaveNGImagePath; };
	char*                           GetSaveOKImagePath() { return m_strSaveOKImagePath; };
	char*                           GetSaveNGImageFullPath(char* sFileName, int nIncludeFileName = 1);
	char*                           GetSaveOKImageFullPath(char* sFileName, int nIncludeFileName = 1);
	void                            OnTaskProc(SImgProcTask* pTask);
public:
	GMRCODCtrlCenter*				m_pCCTV;
private:
	void							OnDateFileClear(const char*  strBasePath, const char* strPrefix, const char* strYear, const  char* strMonth);
	void							OnDateFileDelete(const char*  strBasePath, const char* strPrefix, const char* strYear, const  char* strMonth, const char* strDay);
	int								OnDateText2Integer(const char* sText);
	void							OnRemoveDirectory(const char* strPath);
protected:
    virtual int 					OnProcesserCenter();
public:
	virtual int						OnProcesserDataFile();
private:

public:
	void                            OnSaveNGImageOriginal(cv::Mat& oFrame);
	void                            OnSaveNGImage(cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget, XEAOFrameTask* pTask = NULL);
	void                            OnSaveOKImage(cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget, XEAOFrameTask* pTask = NULL);


private:
	XSystemInfo						m_oSystemInfo;
	SMasterODInfo					m_oMasterInfo;
	void							OnSystemInfo(int nDevStatus=0, int nLight=0);
public:
	int								m_nSaveOKImage;/* 保存OK图片开关 */
	int								m_nSaveNGImage;/* 保存NG图片开关 */
	int								m_nImageCompressQuality;/* 压缩比率0～100 */
	char							m_strSaveNGImagePath[200];/* 保存NG图片基础路径 */
	char							m_strSaveOKImagePath[200];/* 保存OK图片基础路径 */
	char							m_strSaveLogDataPath[200];/* 保存日志基础路径 */
	char							m_strSaveImageExt[20];
	int								m_nUserDataRemainDay;/* 保留OK图片天数 */
	int								m_nImageClearLastDay;/* 上次清理数据的日期 */
public:/* 计算时间的windows */
#ifdef _WINDOWSx
	static void						Time_tToFileTime(FILETIME &ft, time_t time);
	static void						GetOffsetDaysTime(const SYSTEMTIME &stSrc, int offDays, SYSTEMTIME &stDst);
	static time_t					FileTimeToTime_t(const FILETIME &ft);
	static int						GetDiffSeconds(const SYSTEMTIME &t1, const SYSTEMTIME &t2);
	static int						GetDiffDays(const SYSTEMTIME &t1, const SYSTEMTIME &t2);
#else
#endif
public:

	time_t							m_oTimeStart;
public:
	char									m_strLastSaveImageOK[400];
	char									m_strLastSaveImageNG[400];

	void							OnCounterReset();
	void							OnCounterFinish();
	void							OnCounter(int nOK);
	double							OnCounterNGRate(int nYear,int nMonth,int nDay,double* dblRate=NULL,int* nOKCount = NULL,int* nNGCount=NULL );
private:
	void							OnCounterDataSave();
public:
	uint64_t							m_nCountOK;
	uint64_t							m_nCountNG;/* 当天共有多少个 */
	uint64_t							m_nTotalCountOK;/* 开机到现在总计多少个 */
	uint64_t							m_nTotalCountNG;
public:
	static void						eaosoft_gettimeofday(struct timeval *tp);
	static time_t					eaosoft_datetime2time_t(int year, int month, int day, int hour, int minute, int second);
#ifndef _WINDOWS
	//static int						xrm_dir(std::string dir_full_path);
	//static bool						XRemoveFile(std::string file_name);
#endif
};
#endif // __EAOSOFT_JETLEEX_OBJECT_DETECT_TEXT_20210306_090878_HXX__
