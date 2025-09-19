#include "stdafx.h"
#include "gdev_od_spinner.h"
#include "od_ctrl_center.h"
#include "gbase_match_shape.h"
#include "gbase_img_enhancement.h"
#ifdef USED_MODNBUS
#include "gdev_amx_ctrl.h"
#endif
#ifndef _WINDOWS
#include <sys/syscall.h>
#endif // _WINDOWS

//**************************************************************************************************************************************************
#include "gbase_ini.h"
#include "gbase_log.h"
extern GMRCSystemLog           m_oLog;
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
#ifdef USED_LUA_SCRIPT
GEAOScript*	g_pEAOSoftLuaRunner=NULL;
#endif
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
void OnEAOModelLogText(int nErrorCode, const char* strTitle, char* strText)
{
}
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
/* 
但是在opencv3.0 下上面的代码在编译的时候会出现错误。
应该修改为：
cv::Mat m1 = cv::cvarrToMat(ipl);
cv::Mat m2 = cv::cvarrToMat(ip2);

但是Mat 转为iplimage * 没有变。
Mat mat1，mat2；
IplImage* ip1= &mat1;
IplImage* ip2= &mat2;

*/
GMRCODSpinner::GMRCODSpinner()noexcept
{
#ifdef __USED_OMRON_PLC__
    m_pGDevOmroPLC = NULL;
#endif
    m_pCCTV = NULL;
    memset(m_strSaveNGImagePath,0,sizeof(m_strSaveNGImagePath));
	memset(m_strSaveOKImagePath,0,sizeof(m_strSaveOKImagePath));
	memset(m_strSaveImageExt,0,sizeof(m_strSaveImageExt));
	memset(m_strSaveImagePrefix,0,sizeof(m_strSaveImagePrefix));
	m_nPLCDevID = 0;
	m_nPLCDevBlock  =0;
	m_nUsedLibtorch= 0;
	m_nImageMarkTarget=1;
	m_nImageMarkSaveOriginal=0;
	m_nImageMarkLineWidth=3;
	m_nExcludePLCCount =0;
	memset(m_oExcludePLC,0,sizeof(m_oExcludePLC));
	m_nImageNGShow = 0;
	m_nOKImageUploadConsol = 0;
	#ifdef USED_MOVE_DETECT
	m_pMDetecter = NULL;
	#endif
#ifdef _WINDOWS
		m_hMainWnd = NULL;
#endif
		m_nExcludeIndex = -1;

#ifdef _USED_NET_CLIENT_
		m_pNetClient = NULL;
		m_dblSystemStatusTimeCount = -1;
#endif
#ifdef USED_MODNBUS
		m_pAMSModbusClient=NULL;
#endif
		m_nUserWorkingStatus = 1;
		m_nTotalNGCount = 0;
		m_nTotalNGCount = 0;

		m_nMethodProcNG = EODM_NG_PROC_REMOTE| EODM_NG_PROC_LOCAL;
		m_nTotalFrameCount = 0;
#ifdef USED_LUA_SCRIPT
		m_pLuaRunner =NULL;
#endif
	m_pTaskProcTarget = NULL;
	m_nTaskProcTargetCount = 0;
	m_nODUserFrameSkipCount = -1;
	m_nODUserFrameSkipAnchor= -1;
	m_dblNGUserFrameSkipTimeCount = -1;
	m_dblNGUserFrameSkipTimeAnchor = -1;
	m_fnEAOSoftCBFrameTaskProcAfter = NULL;
	m_fnEAOSoftCBFrameTaskProcBefore = NULL;
	m_pEAOSoftCBFrameTaskProcSender = NULL;
	m_fnEAOSoftCBFrameTaskProcInfo = NULL;
	m_fnEAOSoftCBFrameTaskProcSave = NULL;
	m_dblODUserFrameSkipTimeAnchor = -1;
	m_dblODUserFrameSkipTimeCount = -1;

	m_nODUserSensitiveRegions = 0;
	memset(m_nODUserSensitiveRegionClass, 0, sizeof(m_nODUserSensitiveRegionClass));
	m_nODUserSensitiveRegionClassCount = 0;
	m_nODUserSensitiveRegionsDraw = 1;
	m_nFrameAsynchronousProc = 0;
	m_nJudgeTaskProcTargetMethod = 0;
#ifdef EAOM_UBUNTU_PROC	
	m_pODText = NULL;
#endif
	m_oUserRealFindClassCount = -1;
	memset(m_oUserRealFindClass,0,sizeof(m_oUserRealFindClass));
	#ifdef USED_OD_HUMAN_FALL
	m_pHumanFall = NULL;
	#endif
	m_dblDefinitionBrennerMin = -1;
	m_dblBrightnessMax = -1;
	m_dblBrightnessMin = -1;
#ifdef USED_ORT_YOLOV5
	m_pYolov58DetX = NULL;
#endif
}

GMRCODSpinner::~GMRCODSpinner()
{
    OnUninitialize();
}
int	GMRCODSpinner::OnInitialize(char* sCaption,char* sDevGUID,int nScoutTime)
{

    return GMRCStocker::OnInitialize(sCaption,sDevGUID,nScoutTime);
}
void GMRCODSpinner::OnUninitialize()
{
	DevStop();
    GMRCStocker::OnUninitialize();
}
void GMRCODSpinner::SetCBFrameTaskProc(void* pSender, EAOSoftCBFrameTaskProcBefore fna, EAOSoftCBFrameTaskProcAfter fnb, EAOSoftCBFrameTaskProcInfo fnc, EAOSoftCBFrameTaskProcSave fnd)
{
	m_fnEAOSoftCBFrameTaskProcAfter = fnb;
	m_fnEAOSoftCBFrameTaskProcBefore = fna;
	m_fnEAOSoftCBFrameTaskProcInfo = fnc;
	m_fnEAOSoftCBFrameTaskProcSave = fnd;
	m_pEAOSoftCBFrameTaskProcSender = pSender;
}
void GMRCODSpinner::OnPreImageProsess(char* sTitle,char* sImgFileName)
{
	if(sImgFileName == NULL || sTitle == NULL)
		return;
	if(sImgFileName[0]==0)
		return;	
	cv::Mat oimg = cv::imread(sImgFileName);
	if(!oimg.empty())
	{
		auto ximg_start = std::chrono::high_resolution_clock::now();
		#ifdef __USED_PYTHON_MODEL__
  		if(m_nUsedLibtorch== OD_PROC_MODEL_PY_YOLOV5)
  			m_oPYModel.OnRunDetect(oimg);
		#endif
		#ifdef USED_ORT_YOLOV5
		if(m_nUsedLibtorch==OD_PROC_MODEL_ORT_YOLOV5)
			m_oPartOrtYolov5.OnRunDetect(oimg);
		#endif
		#ifdef USED_LIB_TORCH
		if (m_nUsedLibtorch == OD_PROC_MODEL_ORT_YOLOV5) m_oLibtorch.OnRunDetect(oimg);
		#endif
  	auto ximg_end = std::chrono::high_resolution_clock::now();
		auto ximg_duration = std::chrono::duration_cast<std::chrono::milliseconds>(ximg_end - ximg_start);
#ifdef USED_LIB_TORCH
  	m_oLog.OnLogText(__FUNCTION__,(char*)"%s[%lldms]:[%d][%s]",sTitle,ximg_duration.count(),m_oLibtorch.GetTargetCount(),sImgFileName);
#endif
#ifdef __USED_PYTHON_MODEL__
  	m_oLog.OnLogText(__FUNCTION__,(char*)"%s[%lldms]:[%d][%s]",sTitle,ximg_duration.count(), m_oPYModel.GetTargetCount(),sImgFileName);
#endif
	}
	else
		m_oLog.OnLogText(__FUNCTION__,(char*)"load image file is empty. %s:%s.",sTitle,sImgFileName);
}
int	GMRCODSpinner::OnReadExcludePLC(char* sText)
{
	m_nExcludePLCCount = 0;
	memset(m_oExcludePLC,0,sizeof(m_oExcludePLC));
	if(sText == 0)
		return m_nExcludePLCCount;
	if(sText[0]==NULL)
		return m_nExcludePLCCount;
	const char s[2] = ",";
	char *token;	
	//================================================
	/* 获取第一个子字符串 */
  token = strtok(sText, s);
   
  /* 继续获取其他的子字符串 */
	while( token != NULL ) 
	{
		if(m_nExcludePLCCount>=MAX_EXCLUDE_PLC_SITE)
			break;
		m_oExcludePLC[m_nExcludePLCCount]=atol(token);	
		token = strtok(NULL, s);
		m_nExcludePLCCount++;
	}
	return m_nExcludePLCCount;
}
int	GMRCODSpinner::IsReadRealFindClass(int nClass)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	if (m_oUserRealFindClassCount <= 0)return 0;
	for (int n = 0; n < m_oUserRealFindClassCount; n++)
	{
		if (m_oUserRealFindClass[n] == nClass)
			return 1;
	}
	return 0;
}
int	GMRCODSpinner::OnReadRealFindClass(char* sText)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_oUserRealFindClassCount = 0;
	memset(m_oUserRealFindClass, 0, sizeof(m_oUserRealFindClass));
	if (sText == 0)
		return m_oUserRealFindClassCount;
	if (sText[0] == NULL)
		return m_oUserRealFindClassCount;
	const char s[2] = ",";
	char *token;
	//================================================
	/* 获取第一个子字符串 */
	token = strtok(sText, s);

	/* 继续获取其他的子字符串 */
	while (token != NULL)
	{
		if (m_oUserRealFindClassCount >= MAX_EXCLUDE_PLC_SITE)
			break;
		m_oUserRealFindClass[m_oUserRealFindClassCount] = atol(token);
		token = strtok(NULL, s);
		m_oUserRealFindClassCount++;
	}
	return m_oUserRealFindClassCount;
}
/* 
$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
Create By jetleex 2022-11-22【ODFrameSkip】
1、设置【m_dblNGUserFrameSkipTimeCount】则表示当检测NG后关闭检测时间长度，单位：毫秒；
2、设置【m_dblODUserFrameSkipTimeCount】则表示在正常检测过程中，跳过时长再检测以减少计算压力；
3、设置【m_nODUserFrameSkipCount】则表示正常检测过程中，跳过指定帧数后再检测以减少计算压力；

////--->>4、DoLoop(),当所有跳帧都关闭时实时取出缓冲中所有图像逐个处理
5、在控制中心【od_ctrl_center】中发现处理速度比显示速度低的时候可以通过【IsFinishObjectDetect】检测是否结束
	把其它数据帧处理掉以免缓冲溢出；
$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$ 
*/
int	GMRCODSpinner::ODFrameSkip()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	/* 用户要求不做任何处理 */
	if (m_nUserWorkingStatus == 0)
		return 1;
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	/* 当用户要求在NG之后需要跳帧多少毫秒后继续检测 */ 
	if (m_dblNGUserFrameSkipTimeCount > 0)
	{
		if (GMRCSystemLog::OnTickCount() < m_dblNGUserFrameSkipTimeAnchor)
			return 91;
		if (m_dblODUserFrameSkipTimeCount > 0)m_dblODUserFrameSkipTimeAnchor = GMRCSystemLog::OnTickCount() + m_dblODUserFrameSkipTimeCount;
		if (m_nODUserFrameSkipCount > 0)m_nODUserFrameSkipAnchor = m_nODUserFrameSkipCount;
		return -1;
	}
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	/* 在没有NG的情况下每隔m_dblODUserFrameSkipTimeCount毫秒数再检测一下 */
	if (m_dblODUserFrameSkipTimeCount > 0)
	{
		if (GMRCSystemLog::OnTickCount() < m_dblODUserFrameSkipTimeAnchor)
			return 92;
		m_dblODUserFrameSkipTimeAnchor = GMRCSystemLog::OnTickCount()+ m_dblODUserFrameSkipTimeCount;
		return -2;
	}
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	/* 检测过程中，需要跳过m_nODUserFrameSkipCount帧数后再检测下一帧 */
	if (m_nODUserFrameSkipCount > 0)
	{
		if (m_nODUserFrameSkipAnchor > 0)
		{
			m_nODUserFrameSkipAnchor--;
			return 93;
		}
		else
		{
			m_nODUserFrameSkipAnchor = m_nODUserFrameSkipCount;
			return -3;
		}
	}
	return -4;
}
/*
int	GMRCODSpinner::OnUserFrameSkipTime()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	if (m_dblODUserFrameSkipTimeCount > 0)
	{
		if (GMRCSystemLog::OnTickCount() < m_dblNGUserFrameSkipTimeAnchor)
			return 97;
		m_dblNGUserFrameSkipTimeAnchor = GMRCSystemLog::OnTickCount();
	}
	return -1;
}
int	GMRCODSpinner::ODNGUserFrameSkipTime()//用户要求NG后多少毫秒内不检测
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	if (m_dblNGUserFrameSkipTimeCount > 0)
	{
		if (GMRCSystemLog::OnTickCount() < m_dblNGUserFrameSkipTimeAnchor)
			return 97;
	}
	return -1;
}
int	GMRCODSpinner::OnUserFrameSkip()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	if (m_nODUserFrameSkipCount > 0)
	{
		if (m_nODUserFrameSkipAnchor > 0)
		{
			m_nODUserFrameSkipAnchor--;
			return 98;
		}
		else
			m_nODUserFrameSkipAnchor = m_nODUserFrameSkipCount;
	}
	return -1;
}
*/
int	GMRCODSpinner::OnCheckExcludePLC(int nPLCDevID,int nPLCDevBlock)
{
	int nSite = 0;
	{
		std::unique_lock<std::mutex> lock(m_oMutexFinish);
		if (m_nUserWorkingStatus == 0)
			return 1;
	}
	//==================================================================================
	nSite =  nPLCDevID*100+nPLCDevBlock;
	for(int n=0;n<m_nExcludePLCCount;n++)
	{
		if(nSite==m_oExcludePLC[n])
			return n+1;
	}
	return -1;
}
int	GMRCODSpinner::GetFrameAsynchronousProc()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nFrameAsynchronousProc;
}
int	GMRCODSpinner::SetFrameAsynchronousProc(int n)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nFrameAsynchronousProc = n;
	return m_nFrameAsynchronousProc;
}
int	GMRCODSpinner::GetJudgeTaskProcTargetMethod()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nJudgeTaskProcTargetMethod;
}
int	GMRCODSpinner::SetJudgeTaskProcTargetMethod(int n)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nJudgeTaskProcTargetMethod = n;
	return m_nJudgeTaskProcTargetMethod;
}
float GMRCODSpinner::GetUserConfThres()
{
#ifdef __USED_PYTHON_MODEL__
	//return m_oPYModel.GetUserConfThres();
#endif
#ifdef USED_ORT_YOLOV5	
	return m_oPartOrtYolov5.GetConfThreshold();
#endif
	return 0.0;
}
float GMRCODSpinner::SetUserConfThres(float dblUserConfThres, int nModify/*-1减少，1增加，0修改 */)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
#ifdef __USED_PYTHON_MODEL__
	//return m_oPYModel.SetUserConfThres(dblUserConfThres);
#endif
#ifdef USED_ORT_YOLOV5
	float xUserConfThres = m_oPartOrtYolov5.GetConfThreshold();
	if (nModify < 0)
		return m_oPartOrtYolov5.SetConfThreshold(xUserConfThres - dblUserConfThres);
	else if (nModify > 0)
		return m_oPartOrtYolov5.SetConfThreshold(xUserConfThres + dblUserConfThres);
	else
		return m_oPartOrtYolov5.SetConfThreshold(dblUserConfThres);
#endif
	return 0.0;
}
int	GMRCODSpinner::GetUserWorkingStatus()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nUserWorkingStatus;
}

int	GMRCODSpinner::SetUserWorkingStatus(int n)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nUserWorkingStatus = n;
	return m_nUserWorkingStatus;
}
int	GMRCODSpinner::GetImageSaveOK()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nSaveOKImage;
}
int	GMRCODSpinner::GetImageSaveNG()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nSaveNGImage;
}
int	GMRCODSpinner::SetImageSaveOK(int nSave)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nSaveOKImage = nSave;
	return m_nSaveOKImage;
}
int	GMRCODSpinner::SetImageSaveNG(int nSave)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nSaveNGImage = nSave;
	return m_nSaveNGImage;
}
int	GMRCODSpinner::GetMethodProcNG()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nMethodProcNG;
}
int	GMRCODSpinner::SetMethodProcNG(int n)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nMethodProcNG = n;
	return m_nMethodProcNG;
}
int	GMRCODSpinner::DevInit(GBaseIni& oConfig)
{
    char sInfo[400];
    char sPath[4000];
	int  nRet;
		
	m_oLog.OnLogText(__FUNCTION__,(char*)"图像处理引擎启动中，时间较长，请耐心等待...");
	m_oLog.OnLogText(__FUNCTION__,(char*)"The image processing engine is starting for a long time. Please wait patiently...");
		
	memset(sPath,0,sizeof(sPath));
	oConfig.iniGetString("System","ExcludePLCSite",sPath,sizeof(sPath),"");
	OnReadExcludePLC(sPath);
	//------------------------------------------------------------------------------
	//白名单
	memset(sPath,0,sizeof(sPath));
	oConfig.iniGetString("System","RealFindClass",sPath,sizeof(sPath),"");
	OnReadRealFindClass(sPath);
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	#ifdef EAOM_UBUNTU_PROC	
	m_nFastOCRText2Json = oConfig.iniGetInt("System", "FastOCRText2Json", 0);
	m_oLog.OnLogText(__FUNCTION__, (char*)"SeetaFace.OnInitialize()=%d",m_oSeetaFace.OnInitialize(oConfig.gFilename,"",""));
	if (m_nFastOCRText2Json >= 0)
	{
		memset(sInfo, 0, sizeof(sInfo));
		oConfig.iniGetString("ImageOCR", "ONNXModels", sInfo, sizeof(sInfo), "");
		int nGPUIndex = oConfig.iniGetInt("ImageOCR", "ONNXGPUIndex", -1);
		int nCPUCount = oConfig.iniGetInt("ImageOCR", "ONNXCPUCount", 4);
		nRet = m_xTextONNX.OnInitialize(sInfo, nGPUIndex, nCPUCount);
		m_oLog.OnLogText(__FUNCTION__, (char*)"ONNX init[%d(GPU:%d,CPU:%d,%s)]", nRet, nGPUIndex, nCPUCount, sInfo);
	}
	#endif
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
#ifdef USED_RKNN
	memset(sInfo, 0, sizeof(sInfo));
	memset(sPath, 0, sizeof(sPath));
	
	oConfig.iniGetString("System", "weights", sInfo, sizeof(sInfo), "");
	oConfig.iniGetString("System", "namelists", sPath, sizeof(sPath), "");
	m_oLog.OnLogText(__FUNCTION__, (char*)"int RKNN %d.",m_oRKNNYoloV5.OnInitialize(oConfig.gFilename,sInfo, sPath));
#endif
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	#ifdef USED_LUA_SCRIPT
	memset(sInfo,0,sizeof(sInfo));
	memset(sPath,0,sizeof(sPath));
	oConfig.iniGetString("System", "ScriptFileName", sInfo, sizeof(sInfo), "");
	if (sInfo[0] != 0)
	{
		m_pLuaRunner = new GEAOScript();
		if (!m_pLuaRunner->Initializtion(sInfo, this))
		{
			m_oLog.OnLogText(__FUNCTION__, (char*)"EAOScript init failed,%s.", m_pLuaRunner->GetSptLastError());
			delete m_pLuaRunner;
			m_pLuaRunner = NULL;
		}
		else
		{
			m_pLuaRunner->HandleInstanceInit();
			m_oLog.OnLogText(__FUNCTION__, (char*)"EAOScript init success,%s.", sInfo);
		}
		g_pEAOSoftLuaRunner = m_pLuaRunner;
		InitScriptBaseData(m_pLuaRunner);
	}
	#endif
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	//是否启用文字识别
	memset(sInfo, 0, sizeof(sInfo));
	memset(sPath, 0, sizeof(sPath));
	oConfig.iniGetString("System", "FastOCR", sInfo, sizeof(sInfo), "");
	oConfig.iniGetString("System", "FastOCRConfig", sPath, sizeof(sPath), "");
	#ifdef EAOM_UBUNTU_PROC	
	if (sInfo[0] != 0 || sPath[0] != 0)
	{
		m_pODText = new GMODVisionUnit();
		nRet = m_pODText->OnInitialize(sInfo, sPath, AfxGetInstanceHandle(), m_hMainWnd);
		if (nRet<=0)
		{
			m_oLog.OnLogText(__FUNCTION__, (char*)"FastOCR[%s]%s failed.", sInfo, sPath);
			delete m_pODText;
			m_pODText = NULL;
		}
		else
			m_oLog.OnLogText(__FUNCTION__, (char*)"FastOCR[%s]%s success.", sInfo, sPath);
	}
	#endif
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	memset(sInfo,0,sizeof(sInfo));
	memset(sPath,0,sizeof(sPath));
    
    oConfig.iniGetString("System","SaveOKImagePath",m_strSaveOKImagePath,sizeof(m_strSaveOKImagePath),"");
	#ifdef _WINDOWS
	if (strstr(m_strSaveOKImagePath, "./") != NULL)
		strcpy(m_strSaveOKImagePath, CJetDirectory::OnRelative2Absolutely(m_strSaveOKImagePath));
	#endif
	oConfig.iniGetString("System","SaveNGImagePath",m_strSaveNGImagePath,sizeof(m_strSaveNGImagePath),"");
	#ifdef _WINDOWS
	if(strstr(m_strSaveNGImagePath,"./")!=NULL)strcpy(m_strSaveNGImagePath,CJetDirectory::OnRelative2Absolutely(m_strSaveNGImagePath));
	#endif
    oConfig.iniGetString("System","SaveImageExt",m_strSaveImageExt,sizeof(m_strSaveImageExt),"bmp");
    oConfig.iniGetString("System","SaveImagePrefix", m_strSaveImagePrefix,sizeof(m_strSaveImagePrefix),"spinner");
	m_nSaveOKImage = oConfig.iniGetInt("System", "SaveOKImageUser", 0);
	m_nSaveNGImage = oConfig.iniGetInt("System", "SaveNGImageUser", 0);
	
	m_nSaveCropImageOffsetX = oConfig.iniGetInt("System", "SaveCropImageOffsetX", -1);
	m_nSaveCropImageOffsetY = oConfig.iniGetInt("System", "SaveCropImageOffsetY", -1);
	m_nSaveODTextDescribe = oConfig.iniGetInt("System", "SaveODTextDescribe", -1);

	m_nOKImageUploadConsol = oConfig.iniGetInt("System","OKImageUploadConsol",0);
    m_nImageMarkTarget = oConfig.iniGetInt("System","ImageMarkTarget",1);
	m_nImageNGShow = oConfig.iniGetInt("System","ImageNGShow",1);
    m_nUsedLibtorch = oConfig.iniGetInt("System","UsedLibtorch",0);
    m_nImageMarkSaveOriginal = oConfig.iniGetInt("System","ImageMarkSaveOriginal",1);
    m_nImageMarkLineWidth= oConfig.iniGetInt("System","ImageMarkLineWidth",3);
	m_nImageMarkLineColor = oConfig.iniGetInt("System","ImageMarkLineColor",255);//RGB(255,0,0)
	m_nMethodProcNG = oConfig.iniGetInt("System","MethodProcNG",3);
	
	m_nODUserFrameSkipCount = oConfig.iniGetInt("System","ODUserFrameSkipCount",-1);
	m_dblODUserFrameSkipTimeCount = oConfig.iniGetInt("System","ODUserFrameSkipTimeCount",-1);
	m_dblNGUserFrameSkipTimeCount = oConfig.iniGetInt("System","NGUserFrameSkipTimeCount",-1);

	m_nFrameAsynchronousProc = oConfig.iniGetInt("System", "FrameAsynchronousProc", 0);
	m_nJudgeTaskProcTargetMethod = oConfig.iniGetInt("System", "JudgeTaskProcTargetMethod", 0);
	m_dblBrightnessMin = oConfig.iniGetDouble("System", "ProcBrightnessMin", -1.0);
	m_dblBrightnessMax = oConfig.iniGetDouble("System", "ProcBrightnessMax", -1.0);
	m_dblDefinitionBrennerMin = oConfig.iniGetDouble("System", "ProcDefinitionBrennerMin", -1.0);
#ifdef _USED_NET_CLIENT_
	m_dblSystemStatusTimeCount = oConfig.iniGetInt("System","SystemStatusTimeCount",-1);
	m_dblSystemStatusTimeAnchor = 0;
	if (m_dblSystemStatusTimeCount > 0)
		m_dblSystemStatusTimeAnchor = GMRCSystemLog::OnTickCount() + m_dblSystemStatusTimeCount;
#endif
	//#ifdef USE_CUDA
	//m_oLog.OnLogText(__FUNCTION__, (char*)"Image Proc Used[%d] CUDA", m_nUsedLibtorch);
	//#endif

   if(m_nUsedLibtorch== OD_PROC_MODEL_PY_YOLOV5)
    {
#ifdef __USED_PYTHON_MODEL__
	    oConfig.iniGetString("System","PythonModel",sInfo,sizeof(sInfo),"od_detect");
	    oConfig.iniGetString("System","PythonMainPath",sPath,sizeof(sPath),"./");
	    oConfig.iniGetString("System","OSPythonHome", m_oPYModel.m_strHomeEnvironmentVariable,sizeof(m_oPYModel.m_strHomeEnvironmentVariable),"");
	    oConfig.iniGetString("System","OSPythonPath", m_oPYModel.m_strPathEnvironmentVariable,sizeof(m_oPYModel.m_strPathEnvironmentVariable),"");
		m_oPYModel.m_nModelSegment = oConfig.iniGetInt("System","PythonModelSegment",0);

		m_oPYModel.OnInitialize(sInfo,sPath,"");
		//m_oPYModel.m_nUserCheckDelectTwo = oConfig.iniGetInt("System", "UserCheckDelectTwo", 0);
		memset(sPath, 0, sizeof(sPath));
		oConfig.iniGetString("System", "ExcludeClassIndex", sPath, sizeof(sPath), "");
		m_oPYModel.SetExcludeClasIndex(sPath);
#endif

	}
	//========================================================================
	#ifdef USED_ORT_YOLOV5
	else if (EOD_PROC_MODEL_YOLOV58DEX == m_nUsedLibtorch)
	{
	   memset(sInfo, 0, sizeof(sInfo));
	   memset(sPath, 0, sizeof(sPath));
	   oConfig.iniGetString("Ort", "Weights", sInfo, sizeof(sInfo), "");
	   oConfig.iniGetString("Ort", "ClassNames", sPath, sizeof(sPath), "");
	   if (sInfo[0] == 0 || sPath[0] == 0)
		   m_oLog.OnLogText(__FUNCTION__, (char*)"[Error]Part Ort Weights:%s,ClassNames:%s.", sInfo, sPath);
	   else
	   {
		   m_pYolov58DetX = new GOrtYoloV58DetX();
		   m_pYolov58DetX->OnInitialize(oConfig.gFilename, sInfo, sPath);
	   }
	}
	else if (m_nUsedLibtorch == OD_PROC_MODEL_ORT_YOLOV5)
	{
		memset(sInfo, 0, sizeof(sInfo));
		memset(sPath, 0, sizeof(sPath));
		oConfig.iniGetString("Ort", "Weights", sInfo, sizeof(sInfo), "");
		oConfig.iniGetString("Ort", "ClassNames", sPath, sizeof(sPath), "");
		if (sInfo[0] == 0 || sPath[0] == 0)
			m_oLog.OnLogText(__FUNCTION__, (char*)"[Error]Part Ort Weights:%s,ClassNames:%s.", sInfo, sPath);
		else
			m_oPartOrtYolov5.OnInitialize(oConfig.gFilename, sInfo, sPath);
	}
	#endif
   //========================================================================
	#ifdef USED_OPEN_VINO
	else if (m_nUsedLibtorch == OD_PROC_MODEL_OPENVINO)
	{
		memset(sInfo, 0, sizeof(sInfo));
		memset(sPath, 0, sizeof(sPath));
		oConfig.iniGetString("System", "ModOpenVINO", sInfo, sizeof(sInfo), "");
		if (sInfo[0] == 0)strcpy(sInfo, "./GXOPENVINO.dll");
		oConfig.iniGetString("System", "ModOpenVINOConfig", sPath, sizeof(sPath), "");
		if (sPath[0] == 0)strcpy(sPath, "./GXOPENVINO.ini");
		if (sInfo[0] == 0 || sPath[0] == 0)
			m_oLog.OnLogText(__FUNCTION__, (char*)"[Error]OpenVINO:%s,ConfigName:%s.", sInfo, sPath);
		else
		{
		#ifdef _WINDOWS
			m_oLog.OnLogText(__FUNCTION__, (char*)"OpenVINO Init:%d[%s,%s]", m_oODUnit.OnInitialize(sInfo, sPath,AfxGetInstanceHandle(), m_hMainWnd), sInfo, sPath);
		#else
			m_oLog.OnLogText(__FUNCTION__, (char*)"OpenVINO Init:%d", m_oODUnit.OnInitialize(sInfo, sPath));
		#endif // _WINDOWS
		}
	}
	#endif
	#ifdef 	 USED_OD_HTTP
	else if (m_nUsedLibtorch == OD_PROC_MODEL_USERCTRL)
   {
	   memset(sInfo, 0, sizeof(sInfo));
	   memset(sPath, 0, sizeof(sPath));
	   oConfig.iniGetString("System", "ODHttpURL", sInfo, sizeof(sInfo), "127.0.0.1");
	   oConfig.iniGetString("System", "ODHttpType", sPath, sizeof(sPath), "1");
	   m_oHttpOD.OnInitialize(sInfo, sPath,"1*1");
   }
	#endif
	else if (m_nUsedLibtorch == OD_PROC_MODEL_MODETECT)
    {
		#ifdef USED_MOVE_DETECT
		m_pMDetecter = new GMRCMotionDetection();
		m_pMDetecter->OnInitialize(oConfig.gFilename,"","");
		#endif
    }
	else if (m_nUsedLibtorch == OD_PROC_MODEL_HUMANFALL)
   {
		#ifdef USED_OD_HUMAN_FALL
		m_pHumanFall = new GDevODHumanFall();
		m_pHumanFall->OnInitialize(oConfig.gFilename, "", "");
		#endif
   }
	else
  	{
	    oConfig.iniGetString("System","TorchWeight",sInfo,sizeof(sInfo),"");
	    oConfig.iniGetString("System","TorchNameList",sPath,sizeof(sPath),"");
#ifdef USED_LIB_TORCH
    	m_oLibtorch.OnInitialize("",sInfo,sPath);
    	m_oLibtorch.SetConfThreshold(oConfig.iniGetDouble("System","TorchConfThreshold",0.75));
    	m_oLibtorch.SetNmsThreshold(oConfig.iniGetDouble("System","TorchIouThreshold",0.5));
    	m_oLibtorch.m_nImageSize=oConfig.iniGetInt("System","TorchImageSize",640);
    	m_oLog.OnLogText(__FUNCTION__,(char*)"TorchNameList:%s",sPath);
    	m_oLog.OnLogText(__FUNCTION__,(char*)"TorchWeight:%s",sInfo);
    	m_oLog.OnLogText(__FUNCTION__,(char*)"TorchConfThreshold:%3.2f,TorchIouThreshold:%3.2f,TorchImageSize:%d",m_oLibtorch.GetConfThreshold(),m_oLibtorch.GetNmsThreshold(),m_oLibtorch.m_nImageSize);
#endif
  	}
  	//========================================================================
  	//这个鬼东西，第一张图比较慢,需要人为初始化一次
    memset(sInfo,0,sizeof(sInfo));
    oConfig.iniGetString("System","TorchInitImage0",sInfo,sizeof(sInfo),"");
    OnPreImageProsess((char*)"TorchInitImage0", sInfo);
    memset(sInfo,0,sizeof(sInfo));
    oConfig.iniGetString("System","TorchInitImage1",sInfo,sizeof(sInfo),"");
    OnPreImageProsess((char*)"TorchInitImage1",sInfo);
    memset(sInfo,0,sizeof(sInfo));
    oConfig.iniGetString("System","TorchInitImage2",sInfo,sizeof(sInfo),"");
    OnPreImageProsess((char*)"TorchInitImage2",sInfo);
  	//========================================================================
	m_nODUserSensitiveRegionsDraw = oConfig.iniGetInt("ImageOCR", "ODUserSensitiveRegionsDraw", 1);
	m_nODUserSensitiveRegions = oConfig.iniGetInt("System", "ODUserSensitiveRegions", 0);
	//if (m_nODUserSensitiveRegions)
	{
		memset(sInfo, 0, sizeof(sInfo));
		oConfig.iniGetString("System", "ODUserSensitiveRegionsClass", sInfo, sizeof(sInfo), "");
		OnReadODUserSensitiveRegionClass(sInfo);
		memset(sInfo, 0, sizeof(sInfo));
		snprintf(sInfo, sizeof(sInfo), OD_SENSITIVE_REGIONS_FILE_NAME);
		OnUserRegionLoad(m_oUserSensitiveRegions, sInfo);
	}
	m_oLog.OnLogText(__FUNCTION__, (char*)"--->>>ODUserSensitiveRegions:%d,m_nODUserSensitiveRegionClassCount:%d", m_nODUserSensitiveRegions, m_nODUserSensitiveRegionClassCount);
	for (int n = 0; n < m_oUserSensitiveRegions.size(); n++)
		m_oLog.OnLogText(__FUNCTION__, (char*)"--->>>ODUserSensitiveRegions[%d](%dx%d-%dx%d)",n+1, m_oUserSensitiveRegions[n].x, m_oUserSensitiveRegions[n].y, m_oUserSensitiveRegions[n].width, m_oUserSensitiveRegions[n].height);
	//========================================================================
	return  GMRCStocker::DevInit(oConfig);
}

int GMRCODSpinner::DevStart()
{
	#ifdef USED_LUA_SCRIPT
	if (m_pLuaRunner != NULL)
	{
		char strText[4096];

		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		m_pLuaRunner->OnMRCSetParameter("JudgeTaskProcTargetMethod", m_nJudgeTaskProcTargetMethod);
		m_pLuaRunner->OnMRCSetParameter("ODImageMarkLineColor", m_nImageMarkLineColor);
		m_pLuaRunner->OnMRCSetParameter("ODImageMarkLineWidth", m_nImageMarkLineWidth);
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		m_pLuaRunner->HandleSpinnerDeviceStart();
		//=========================================================================
		//绘制类别
		memset(strText,0,sizeof(strText));
		m_pLuaRunner->OnMRCGetParameter("DrawODClasses", strText,sizeof(strText));
		if (strText[0] != 0)
		{
		}
		//=========================================================================
		m_pLuaRunner->OnMRCGetParameter("JudgeTaskProcTargetMethod", m_nJudgeTaskProcTargetMethod);
		m_pLuaRunner->OnMRCGetParameter("ODImageMarkLineColor", m_nImageMarkLineColor);
		m_pLuaRunner->OnMRCGetParameter("ODImageMarkLineWidth", m_nImageMarkLineWidth);		
	}
	#endif

    return GMRCStocker::DevStart();
}
void GMRCODSpinner::DevStop()
{

	#ifdef USED_LUA_SCRIPT
	if (m_pLuaRunner != NULL)
		m_pLuaRunner->HandleSpinnerDeviceStop();
	#endif
	#ifdef USED_OPEN_VINO
	if (m_nUsedLibtorch == OD_PROC_MODEL_OPENVINO)
		m_oODUnit.OnUninitialize();
	#endif
	#ifdef 	 USED_OD_HTTP
	if (m_nUsedLibtorch == OD_PROC_MODEL_USERCTRL)m_oHttpOD.OnUninitialize();
	#endif
	#ifdef USED_ORT_YOLOV5
	if (m_nUsedLibtorch == OD_PROC_MODEL_ORT_YOLOV5)
		m_oPartOrtYolov5.OnUninitialize();
	if (m_pYolov58DetX != NULL)
	{
		m_pYolov58DetX->OnUninitialize();
		delete m_pYolov58DetX;
	}
	m_pYolov58DetX = NULL;
	#endif
	#ifdef EAOM_UBUNTU_PROC	
	if (m_pODText != NULL)
		delete m_pODText;
	m_pODText = NULL;
	#endif
	#ifdef USED_MOVE_DETECT
	if (m_nUsedLibtorch == OD_PROC_MODEL_MODETECT)
	{
		if (m_pMDetecter != NULL)
			delete m_pMDetecter;
	}
	m_pMDetecter = NULL;
	#endif

	#ifdef USED_LUA_SCRIPT
	if (m_pLuaRunner != NULL)
	{
		m_pLuaRunner->HandleInstanceShutdown();
		delete m_pLuaRunner;
	}
	m_pLuaRunner = NULL;
	#endif
	#ifdef USED_OD_HUMAN_FALL
	if (m_pHumanFall != NULL)
		delete m_pHumanFall;
	m_pHumanFall = NULL;
	#endif
	GMRCStocker::DevStop();
}
int	GMRCODSpinner::IsThreadProc()
{
	if (m_nUsedLibtorch == OD_PROC_MODEL_PY_YOLOV5)
		return 0;/* Python必须在主进程里干活 */
	return 1;
}
int	GMRCODSpinner::ODLoop()
{
	if (m_nODUserFrameSkipCount > 0 || m_dblODUserFrameSkipTimeCount > 0 || m_dblNGUserFrameSkipTimeCount > 0)
		return 0;
	return 1;
}
int GMRCODSpinner::OnProcesserCenter()
{
    SImgProcTask*	pTask;

	if (m_nUsedLibtorch == OD_PROC_MODEL_PY_YOLOV5 || m_pCCTV == NULL|| CheckFinish())
		return 0;
	if (GetFrameAsynchronousProc() > 0 )
	{
		if (!CheckObjectDetect())
			return 0;
	}
	//if (m_pCCTV->GetImageProcTaskSize()<1)return 0;
	//m_oLog.OnLogText(__FUNCTION__,(char*)"GMRCODSpinner[Task Size:%d]", m_pCCTV->GetImageProcTaskSize());
    for(;;)
    {
		if (CheckFinish())break;
        pTask = m_pCCTV->m_oFrameMgr.GetUsed();
		if (pTask == NULL || CheckFinish())
			break;
		OnTaskProc(pTask);
		if (m_pCCTV == NULL)break;
		m_pCCTV->m_oFrameMgr.SetFree(pTask);
		if (GetFrameAsynchronousProc ()>0)break;//处理完成，需要下一次异步触发再执行
	}
	SetObjectDetectFinish();

#ifdef _USED_NET_CLIENT_
	if (m_pNetClient != NULL && m_dblSystemStatusTimeCount > 0)/* 需要隔一段时间取系统信息数据 */
	{
		if (GMRCSystemLog::OnTickCount()> m_dblSystemStatusTimeAnchor)
		{
			m_pNetClient->ODSetSystemInfo(0, 0);
			m_dblSystemStatusTimeAnchor = GMRCSystemLog::OnTickCount() + m_dblSystemStatusTimeCount;
		}
	}
#endif
	return 1;
}
int GMRCODSpinner::OnProcesserCenter(GBaseObjectStore<SImgProcTask>& oTaskX)
{
	SImgProcTask* pTask;

	//SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE); //设置为 最低
	for (;;)
	{
		pTask = oTaskX.GetUsed();
		if (pTask == NULL || CheckFinish())
			return 0; 
		m_oLog.OnLogText(__FUNCTION__, (char*)"GMRCODSpinner[Task Size:%d/%d]", oTaskX.GetUsedSize(), oTaskX.GetFreeSize());
		OnTaskProc(pTask);
		oTaskX.SetFree(pTask);
	}
}
void GMRCODSpinner::OnTaskProc(SImgProcTask* pTask)
{
    try
    {
		double	dblVale;
		int		iOK=0;
        if(pTask==NULL) return;
        if(pTask->pImage == NULL) return;
        //=======================================================================
        //=======================================================================
		m_pTaskProcTarget =NULL;
		m_nTaskProcTargetCount =0;

        m_nPLCDevID = pTask->nDataIndex;
        m_nPLCDevBlock = pTask->nTryCount;	
        
		cv::Mat oFrame = cv::cvarrToMat(pTask->pImage, true);


		pTask->nState = EFTASK_PROC_WAIT;
		auto ximg_start = std::chrono::high_resolution_clock::now();
		auto ximg_end = std::chrono::high_resolution_clock::now();
		auto ximg_duration = std::chrono::duration_cast<std::chrono::milliseconds>(ximg_end - ximg_start);
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		if (GetFrameAsynchronousProc() <= 0)//只有在连续数据帧处理模式下才有本模块控制跳帧
		{if (ODFrameSkip() > 0)goto PROC_COMPLETE;}//用户要求跳过		
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		if (m_fnEAOSoftCBFrameTaskProcBefore != NULL)//回调函数
		{
			if(((m_fnEAOSoftCBFrameTaskProcBefore)(m_pEAOSoftCBFrameTaskProcSender,pTask,oFrame))<0)
				goto PROC_COMPLETE;
		}
		if (m_dblBrightnessMax > 0 || m_dblBrightnessMin > 0)
		{
			dblVale = GMRCMatchShape::GetImageBrightness(oFrame);
			if (dblVale > m_dblBrightnessMax || dblVale < m_dblBrightnessMin)
			{
				m_oLog.OnLogText(__FUNCTION__, (char*)"Frame Brightness:%5.4f[%5.4f～%5.4f],not proc", dblVale, m_dblBrightnessMin, m_dblBrightnessMax);
				goto PROC_COMPLETE;
			}
		}
		if (m_dblDefinitionBrennerMin > 0)
		{
			dblVale = GMRCImageEnhancement::GetDefinitionBrenner(oFrame);
			if (dblVale < m_dblDefinitionBrennerMin)
			{
				m_oLog.OnLogText(__FUNCTION__, (char*)"Frame DefinitionBrenner:%5.4f,user min:%5.4f,not proc", dblVale, m_dblDefinitionBrennerMin);
				goto PROC_COMPLETE;
			}
		}
		//===========================================================================================================
		#ifdef _WINDOWS
		m_oLog.OnLogText(__FUNCTION__, (char*)"@@@start detect object Mat[%s],Frame[%dx%d]-[%dx%d]", pTask->sGUID,oFrame.cols, oFrame.rows,pTask->nDataIndex,pTask->nTryCount);
		#else
		m_oLog.OnLogText(__FUNCTION__, (char*)"@@@start detect object Mat[%s],tid:%lu,%d", pTask->sGUID, syscall(SYS_gettid), pTask->nClassIndex);
		#endif
		#ifdef USED_LUA_SCRIPT
		if (m_pLuaRunner != NULL)//脚本要求跳过
		{
			if(9999 == m_pLuaRunner->HandleImageObjectDetectBefore(oFrame.cols, oFrame.rows, oFrame.channels(), oFrame.depth()))
				goto PROC_COMPLETE;
		}
		#endif
		ximg_start = std::chrono::high_resolution_clock::now();
        if(OnCheckExcludePLC(pTask->nDataIndex,pTask->nTryCount)<0)
        {	
			
			#ifdef _WINDOWS
			m_oLog.OnLogText(__FUNCTION__, (char*)"--->>> Mat[%s],tid:%d,%d,ClassIndex:%d[%d]", pTask->sGUID, ::GetCurrentThreadId(), m_nTotalFrameCount++, pTask->nClassIndex, m_nODUserFrameSkipAnchor);
			#else
			m_oLog.OnLogText(__FUNCTION__, (char*)"--->>> Mat[%s],tid:%d,%d,ClassIndex:%d[%d]", pTask->sGUID, syscall(SYS_gettid), m_nTotalFrameCount++, pTask->nClassIndex, m_nODUserFrameSkipAnchor);
			#endif
			switch (m_nUsedLibtorch)
			{
			case OD_PROC_MODEL_HUMANFALL:
			{
				#ifdef USED_OD_HUMAN_FALL
				if (m_pHumanFall == NULL)
					break;
				//m_pHumanFall->OnClear();
				m_pHumanFall->OnRunDetect(oFrame, 0);
				m_nTaskProcTargetCount = m_pHumanFall->GetTargetCount();
				m_pTaskProcTarget = m_pHumanFall->GetTargets();
				GMRCSystemLog::EAOSoftCharCopy(m_pHumanFall->GetODKindName(),pTask->szKindName,sizeof(pTask->szKindName));
				GMRCSystemLog::EAOSoftCharCopy(m_pHumanFall->GetODKindCaption(),pTask->szKindCaption,sizeof(pTask->szKindCaption));
				pTask->nODKind = m_pHumanFall->GetODKind();
				#endif
			}break;
			case OD_PROC_MODEL_PY_YOLOV5:
			{
				#ifdef __USED_PYTHON_MODEL__
				m_oPYModel.OnRunDetect(oFrame, 0);
				m_nTaskProcTargetCount = m_oPYModel.GetTargetCount();
				m_pTaskProcTarget = m_oPYModel.GetTargets();
				//GMRCSystemLog::EAOSoftCharCopy(m_oPYModel->GetODKindName(), pTask->szKindName, sizeof(pTask->szKindName));
				//GMRCSystemLog::EAOSoftCharCopy(m_oPYModel->GetODKindCaption(), pTask->szKindCaption, sizeof(pTask->szKindCaption));
				//pTask->nODKind = m_oPYModel->GetODKind();
				#endif			
			}break;
			case EOD_PROC_MODEL_YOLOV58DEX:
			{
				#ifdef USED_ORT_YOLOV5
				if (m_pYolov58DetX == NULL)break;
				m_pYolov58DetX->OnClear();
				m_pYolov58DetX->OnRunDetect(oFrame, m_nImageMarkLineWidth);
				m_nTaskProcTargetCount = m_pYolov58DetX->GetTargetCount();
				m_pTaskProcTarget = m_pYolov58DetX->GetTargets();
				GMRCSystemLog::EAOSoftCharCopy(m_pYolov58DetX->GetODKindName(), pTask->szKindName, sizeof(pTask->szKindName));
				GMRCSystemLog::EAOSoftCharCopy(m_pYolov58DetX->GetODKindCaption(), pTask->szKindCaption, sizeof(pTask->szKindCaption));
				pTask->nODKind = m_pYolov58DetX->GetODKind();
				#endif
			}break;
			case OD_PROC_MODEL_ORT_YOLOV5:
			{
				#ifdef USED_ORT_YOLOV5
				m_oPartOrtYolov5.OnClear();
				m_oPartOrtYolov5.OnRunDetect(oFrame, m_nImageMarkLineWidth);
				m_nTaskProcTargetCount = m_oPartOrtYolov5.GetTargetCount();
				m_pTaskProcTarget = m_oPartOrtYolov5.GetTargets();
				GMRCSystemLog::EAOSoftCharCopy(m_oPartOrtYolov5.GetODKindName(), pTask->szKindName, sizeof(pTask->szKindName));
				GMRCSystemLog::EAOSoftCharCopy(m_oPartOrtYolov5.GetODKindCaption(), pTask->szKindCaption, sizeof(pTask->szKindCaption));
				pTask->nODKind = m_oPartOrtYolov5.GetODKind();
				#endif
			}break;
			case OD_PROC_MODEL_OPENVINO:
			{
				#ifdef USED_OPEN_VINO
				m_oODUnit.OnGMODVClear(); snprintf(m_strErrorText,sizeof(m_strErrorText),"%d",m_nImageMarkLineWidth);
				m_oODUnit.OnGMODVSetAttrib("ObjectBoundRectDrawer", m_strErrorText);
				m_nTaskProcTargetCount = m_oODUnit.OnGMODVDetect(oFrame);
				m_pTaskProcTarget = m_oODUnit.GetTargets();
				GMRCSystemLog::EAOSoftCharCopy(m_oODUnit.GetODKindName(), pTask->szKindName, sizeof(pTask->szKindName));
				GMRCSystemLog::EAOSoftCharCopy(m_oODUnit.GetODKindCaption(), pTask->szKindCaption, sizeof(pTask->szKindCaption));
				pTask->nODKind = m_oODUnit.GetODKind();
				#endif	
			}break;
			case OD_PROC_MODEL_USERCTRL:
			{
				#ifdef 	 USED_OD_HTTP
				m_oHttpOD.OnRunDetect(oFrame, "", m_nImageMarkLineWidth);
				m_nTaskProcTargetCount = m_oHttpOD.GetTargetCount();
				m_pTaskProcTarget = m_oHttpOD.GetTargets();
				GMRCSystemLog::EAOSoftCharCopy(m_oHttpOD.GetODKindName(), pTask->szKindName, sizeof(pTask->szKindName));
				GMRCSystemLog::EAOSoftCharCopy(m_oHttpOD.GetODKindCaption(), pTask->szKindCaption, sizeof(pTask->szKindCaption));
				pTask->nODKind = m_oHttpOD.GetODKind();
				#endif	
			}break;
			case OD_PROC_MODEL_MODETECT:
			{
				#ifdef USED_MOVE_DETECT
				if (m_pMDetecter != NULL)
				{
					m_nTaskProcTargetCount = m_pMDetecter->OnRunDetect(pTask,oFrame,m_nImageMarkLineWidth);
					m_pTaskProcTarget = m_pMDetecter->GetTargets();
				}
				#endif
			}break;
			case OD_PROC_MODEL_RKNN_YOLOV5:
			{
				#ifdef USED_RKNN
				m_oRKNNYoloV5.OnRunDetect(oFrame, 0);
				m_nTaskProcTargetCount = m_oRKNNYoloV5.GetTargetCount();
				m_pTaskProcTarget = m_oRKNNYoloV5.GetTargets();
				#endif
			}break;
			default:
			{
				#ifdef USED_LIB_TORCH
				m_oLibtorch.OnRunDetect(oFrame, m_nImageMarkLineWidth);
				m_nTaskProcTargetCount = m_oLibtorch.GetTargetCount();
				m_pTaskProcTarget = m_oLibtorch.GetTargets();
				#endif
				#ifdef EAOM_UBUNTU_PROC
				m_oSeetaFace.OnClear();
				m_oSeetaFace.OnRunDetect(oFrame,m_nImageMarkLineWidth);
				m_nTaskProcTargetCount = m_oSeetaFace.GetTargetCount();
				m_pTaskProcTarget = m_oSeetaFace.GetTargets();
				#endif
				
			}
			}
      	}
		ximg_end = std::chrono::high_resolution_clock::now();
		ximg_duration = std::chrono::duration_cast<std::chrono::milliseconds>(ximg_end - ximg_start);
		m_oLog.OnLogText(__FUNCTION__,(char*)"@@@end detect object Mat[%s][%lldms][TargetCount:%d],ODCount:%d", pTask->sGUID,ximg_duration.count(), m_nTaskProcTargetCount, m_nTotalNGCount+ m_nTotalOKCount);
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		iOK = ODUserSensitiveRegions(oFrame,m_nTaskProcTargetCount, m_pTaskProcTarget);
		if (iOK == 0)
		{
			m_oLog.OnLogText(__FUNCTION__, (char*)"TargetCount:%d,ODUserSensitiveRegions:%d,Result:%d", m_nTaskProcTargetCount, m_nODUserSensitiveRegions, iOK);
			m_nTaskProcTargetCount = 0;//找到目标在敏感区域里没有目标
		}
		//iOK = ODUserRealFindClass(m_nTaskProcTargetCount, m_pTaskProcTarget);//只关心是否找到
		//m_oLog.OnLogText(__FUNCTION__,(char*)"TargetCount:%d,UserRealFindClassCount:%d,Result:%d",m_nTaskProcTargetCount, m_oUserRealFindClassCount,iOK);
		//if (iOK == 0)m_nTaskProcTargetCount = 0;
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		#ifdef USED_LUA_SCRIPT
		if (m_pLuaRunner != NULL)
		{
			memset(m_strUserTargetInfo,0,sizeof(m_strUserTargetInfo));
			MakeTaskProcTarget(m_nTaskProcTargetCount, m_pTaskProcTarget, m_strUserTargetInfo, sizeof(m_strUserTargetInfo));
			MakeTaskProcTarget(m_nTaskProcTargetCount, m_pTaskProcTarget, m_pLuaRunner);
			m_pLuaRunner->HandleImageObjectDetectAfter(m_nTaskProcTargetCount, m_strUserTargetInfo);
		}
		#endif
		if (m_fnEAOSoftCBFrameTaskProcAfter != NULL)//有回调
		{
			if(((m_fnEAOSoftCBFrameTaskProcAfter)(m_pEAOSoftCBFrameTaskProcSender, pTask, oFrame, m_nTaskProcTargetCount, m_pTaskProcTarget))<=0)
				m_nTaskProcTargetCount=0;
		}
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		PROC_COMPLETE:
		if (m_nJudgeTaskProcTargetMethod == 0)//找到为NG
		{if (m_nTaskProcTargetCount > 0){iOK = 0; pTask->nState = EFTASK_PROC_RET_NG;}else { iOK = 1; pTask->nState = EFTASK_PROC_RET_OK;}}
		else//找到为OK
		{if (m_nTaskProcTargetCount > 0){iOK = 1; pTask->nState = EFTASK_PROC_RET_OK;}else{ iOK = 0; pTask->nState = EFTASK_PROC_RET_NG;}}
		if(pTask->cFrameState != EFTASK_PROC_IDEL)
			OnSaveODImage(oFrame, m_nTaskProcTargetCount, iOK, m_pTaskProcTarget, pTask);
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		if (m_pCCTV != NULL)
			m_pCCTV->SetODTFrame(oFrame, pTask, m_nTaskProcTargetCount, m_pTaskProcTarget);
    }
    catch(cv::Exception& ecv)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)"opencv error,%s",ecv.what());
    }
    catch(std::exception& esd)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)"std error,%s",esd.what());
    }
    catch(...)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)"unknow error...");
    }
}
#ifdef USED_LUA_SCRIPT
//设备脚本中的全局变量，以防止在调用的时候全局变量为nil
//Create by jetleex 2023-11-09
void GMRCODSpinner::InitScriptBaseData(GEAOScript* pScript,int nMaxClassIndex)
{
	char	sInfo[200];
	int     n = 0;

	if (pScript == NULL)
		return;
	pScript->OnMRCSetParameter("ODImageTargetCount", 0);
	for (n = 0; n < nMaxClassIndex; n++)
	{
		snprintf(sInfo, sizeof(sInfo), "ODIIndex%03d", n);
		pScript->OnMRCSetParameter(sInfo,-1);
		snprintf(sInfo, sizeof(sInfo), "ODIProb%03d", n);
		pScript->OnMRCSetParameter(sInfo,-1);
		snprintf(sInfo, sizeof(sInfo), "ODIName%03d", n);
		pScript->OnMRCSetParameter(sInfo,"");
		snprintf(sInfo, sizeof(sInfo), "ODILeft%03d", n);
		pScript->OnMRCSetParameter(sInfo, -1);
		snprintf(sInfo, sizeof(sInfo), "ODITop%03d", n);
		pScript->OnMRCSetParameter(sInfo, -1);
		snprintf(sInfo, sizeof(sInfo), "ODIWidth%03d", n);
		pScript->OnMRCSetParameter(sInfo, -1);
		snprintf(sInfo, sizeof(sInfo), "ODIHeight%03d", n);
		pScript->OnMRCSetParameter(sInfo, -1);
	}
	for (n = 0; n < nMaxClassIndex; n++)
	{
		snprintf(sInfo, sizeof(sInfo), "ODIClass%03d", n);
		pScript->OnMRCSetParameter(sInfo, 0);
	}
}
int	GMRCODSpinner::MakeTaskProcTarget(int nTargetCount, GMODVTarget* pTarget, GEAOScript* pScript)
{
	#define MAC_CLASS_NUM	256

	char	sInfo[200];
	int     n = 0;
	int		nDataCount[MAC_CLASS_NUM];

	if (pTarget == NULL || pScript == NULL || nTargetCount <= 0)
	{
		pScript->OnMRCSetParameter("ODImageTargetCount", 0);
		for (n = 0; n < MAC_CLASS_NUM; n++)
		{
			snprintf(sInfo, sizeof(sInfo), "ODIClass%03d", n);
			pScript->OnMRCSetParameter(sInfo, 0);
		}
		return 0;
	}
	memset(nDataCount,0,sizeof(nDataCount));
	pScript->OnMRCSetParameter("ODImageTargetCount", nTargetCount);
	for (n = 0; n < nTargetCount; n++)
	{
		snprintf(sInfo, sizeof(sInfo), "ODIIndex%03d",n);
		pScript->OnMRCSetParameter(sInfo, pTarget[n].nIndex);
		snprintf(sInfo, sizeof(sInfo), "ODIProb%03d",n);
		pScript->OnMRCSetParameter(sInfo, pTarget[n].fProb);
		snprintf(sInfo, sizeof(sInfo), "ODIName%03d",n);
		pScript->OnMRCSetParameter(sInfo, pTarget[n].sName);
		snprintf(sInfo, sizeof(sInfo), "ODILeft%03d",n);
		pScript->OnMRCSetParameter(sInfo, pTarget[n].nLeft);
		snprintf(sInfo, sizeof(sInfo), "ODITop%03d",n);
		pScript->OnMRCSetParameter(sInfo, pTarget[n].nTop);
		snprintf(sInfo, sizeof(sInfo), "ODIWidth%03d",n);
		pScript->OnMRCSetParameter(sInfo, pTarget[n].nWidth);
		snprintf(sInfo, sizeof(sInfo), "ODIHeight%03d", n);
		pScript->OnMRCSetParameter(sInfo, pTarget[n].nHeight);
		if (pTarget[n].nIndex >= 0 && pTarget[n].nIndex < MAC_CLASS_NUM)
			nDataCount[pTarget[n].nIndex]++;
	}
	for (n = 0; n < MAC_CLASS_NUM; n++)
	{
		snprintf(sInfo, sizeof(sInfo), "ODIClass%03d", n);
		pScript->OnMRCSetParameter(sInfo, nDataCount[n]);
	}
	return n;
}
#endif//#ifdef USED_LUA_SCRIPT
int GMRCODSpinner::MakeTaskProcTarget(int nTargetCount, GMODVTarget* pTarget, char* sOutText, int nsOutTextSize)
{
	char	sInfo[2000];
	int		n,nLength,nSize = 0;

	nSize = 1; sOutText[0] = '[';
	for (n = 0; n < nTargetCount; n++)
	{
		memset(sInfo,0,sizeof(sInfo));
		if(n==0)
			snprintf(sInfo,sizeof(sInfo),"{\"index\":%d,\"prob\":%3.2f,\"name\":\"%s\",\"left\":%d,\"top\":%d,\"width\":%d,\"height\":%d}", pTarget[n].nIndex, pTarget[n].fProb, pTarget[n].sName, pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight);
		else
			snprintf(sInfo, sizeof(sInfo), ",{\"index\":%d,\"prob\":%3.2f,\"name\":\"%s\",\"left\":%d,\"top\":%d,\"width\":%d,\"height\":%d}", pTarget[n].nIndex, pTarget[n].fProb, pTarget[n].sName, pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight);
		nLength = strlen(sInfo);
		
		if ((nLength + nSize) >= nsOutTextSize)break;
		nSize += nLength;
		strcat(sOutText, sInfo);
	}
	strcat(sOutText, "]");
	nSize++;

	return nSize;
}
int GMRCODSpinner::GetODClassCount()
{
#ifdef USED_ORT_YOLOV5
	if(m_pYolov58DetX!=NULL)
		return m_pYolov58DetX->GetClassNameListSize();
	return m_oPartOrtYolov5.GetClassNameListSize();
#endif
	return 0;
}
char* GMRCODSpinner::GetODClassName(int nClassIndex)
{
#ifdef USED_ORT_YOLOV5
	if (m_pYolov58DetX != NULL)
		return m_pYolov58DetX->GetUserClassName(nClassIndex);
	return m_oPartOrtYolov5.GetUserClassName(nClassIndex);
#endif
	return "";
}
GMODVTarget* GMRCODSpinner::GetTaskProcTarget(int nIndex)
{
	if (nIndex >= 0 && nIndex < MAX_DETECT_OBJECT_COUNT && m_pTaskProcTarget != NULL)
		return &m_pTaskProcTarget[nIndex];
	return NULL;
}
int	GMRCODSpinner::SetTaskProcTarget(int nIndex, GMODVTarget* pTarget)
{
	if (nIndex >= 0 && nIndex < MAX_DETECT_OBJECT_COUNT && m_pTaskProcTarget != NULL)
	{
		memcpy(&m_pTaskProcTarget[nIndex], pTarget,sizeof(GMODVTarget));
		return nIndex;
	}
	return -1;
}
int GMRCODSpinner::SetTaskProcTarget(int nIndex, int nDataIndex, char* sCaption, float fProb)
{
	if (nIndex >= 0 && nIndex < MAX_DETECT_OBJECT_COUNT && m_pTaskProcTarget != NULL)
	{
		m_pTaskProcTarget[nIndex].nIndex = nDataIndex;
		m_pTaskProcTarget[nIndex].fProb = fProb;
		GMRCSystemLog::EAOSoftCharCopy(sCaption, m_pTaskProcTarget[nIndex].sName, sizeof(m_pTaskProcTarget[nIndex].sName));
		return nIndex;
	}
	return -1;
}
int	GMRCODSpinner::GetTaskProcTargetCount()
{
	return m_nTaskProcTargetCount;
}
int	GMRCODSpinner::SetTaskProcTargetCount(int nCount)
{
	if (nCount < 0 || nCount >= MAX_DETECT_OBJECT_COUNT)
		return -1;
	m_nTaskProcTargetCount = nCount;
	return m_nTaskProcTargetCount;
}
int GMRCODSpinner::GetSaveImageName(char* sOutFileName, int nOutFileNameSize)
{
	snprintf(sOutFileName, nOutFileNameSize, "%s",GMRCSystemLog::GetUserArchiveFileName(m_strSaveImagePrefix, m_strSaveImageExt));
	return 1;
}
char* GMRCODSpinner::GetSaveNGImageFullPath(char* sFileName, int nIncludeFileName, int nMakeDir)
{
	static char sODFullFile[400];

	memset(sODFullFile, 0, sizeof(sODFullFile));
	if (sFileName == NULL)
		return sODFullFile;
	if (sFileName[0] == 0)
		return sODFullFile;
	if (strstr(sFileName, m_strSaveNGImagePath) != NULL)
		return sFileName;
	GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sFileName, m_strSaveNGImagePath), sODFullFile, sizeof(sODFullFile));
	if (nMakeDir)
		GMRCSystemLog::OnCreatDir(sODFullFile);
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
char* GMRCODSpinner::GetSaveOKImageFullPath(char* sFileName, int nIncludeFileName, int nMakeDir)
{
	static char sODFullFile[400];

	memset(sODFullFile, 0, sizeof(sODFullFile));
	if (sFileName == NULL)
		return sODFullFile;
	if (sFileName[0] == 0)
		return sODFullFile;

	GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sFileName, m_strSaveOKImagePath), sODFullFile, sizeof(sODFullFile));
	if (nMakeDir)
		GMRCSystemLog::OnCreatDir(sODFullFile);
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
void GMRCODSpinner::OnSaveOCRImage(SImgProcTask* pTask,cv::Mat& oFrame, char* sImage, char* sImagePath, char* sOutText)
{
	GMODVTarget*	pTarget;
	FILE*			fp;
	char			sOCRFileName[400];
	int				n, nTargetCount;

	try
	{
#ifdef EAOM_UBUNTU_PROC
		if (m_pODText == NULL)
			return;
		if (oFrame.empty() || sImagePath == NULL || sImage == NULL)
			return;
		m_pODText->OnGMODVClear();
		nTargetCount = m_pODText->OnGMODVDetect(oFrame);
		pTarget = m_pODText->GetTargets();
#endif
#ifdef EAOM_UBUNTU_PROC	
		if (m_nFastOCRText2Json < 0)return;
		m_xTextONNX.OnClear();
		m_xTextONNX.OnRunDetect(oFrame);
		pTarget = m_xTextONNX.GetTargets();
		nTargetCount = m_xTextONNX.GetTargetCount();
		if (nTargetCount <= 0 || pTarget == NULL)
			return;
		memset(sOCRFileName, 0, sizeof(sOCRFileName));
		snprintf(sOCRFileName, sizeof(sOCRFileName), "%s%s_ocr.txt", sImagePath, sImage);
		fp = fopen(sOCRFileName, "wb"); if (fp == NULL)return;
		if (m_nFastOCRText2Json)
		{
			if (pTask != NULL)
				fprintf(fp, "{\"TotalFrameCount\":%d,\"CurrentFrameCount\":%d,TotalLine:%d,", pTask->nDataIndex, pTask->nTryCount, nTargetCount);
			else
				fprintf(fp, "{\"TotalLine\":%d,", pTask->nDataIndex, pTask->nTryCount, nTargetCount);
		}
		if (sOutText != NULL)
		{
			snprintf(m_strErrorText,sizeof(m_strErrorText),",\"OCRText\":{\"LineCount\":%d,\"Text\":[", nTargetCount);
			strcat(sOutText, m_strErrorText);
		}
		for (n = 0; n < nTargetCount; n++)
		{
			if (m_nFastOCRText2Json == 0)
				fprintf(fp, "%d,%3.2f,%3.2f,%3.2f,%3.2f,%3.2f%dx%d-%dx%d,%s\r\n", n + 1, pTarget[n].fProb * 100, pTarget[n].fAngle, pTarget[n].fArea, pTarget[n].fPerimeter, pTarget[n].fWHRatio, pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight, pTarget[n].sName);
			else
				fprintf(fp, "{\"Line\":%d,\"prob\":%3.2f,\"Angle\":%3.2f,\"Area\":%3.2f,\"Perimeter\":%3.2f,\"Ratio\":%3.2f,\"Rect\":\"%dx%d-%dx%d\",\"Text\":\"%s\"},\r\n", n + 1, pTarget[n].fProb * 100, pTarget[n].fAngle, pTarget[n].fArea, pTarget[n].fPerimeter, pTarget[n].fWHRatio, pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight, pTarget[n].sName);
			if (sOutText != NULL)
			{
				memset(m_strErrorText, 0, sizeof(m_strErrorText));
				if(n>0)snprintf(m_strErrorText,sizeof(m_strErrorText),",\"%s\"", pTarget[n].sName);
				else snprintf(m_strErrorText, sizeof(m_strErrorText), "\"%s\"", pTarget[n].sName);
				strcat(sOutText, m_strErrorText);
			}
		}
		if (sOutText != NULL)strcat(sOutText, "]}");
		if (m_nFastOCRText2Json)
			fprintf(fp, "\"Time\":\"%s\"}", GMRCSystemLog::GetCurrentDataTime());
		else
			fprintf(fp, "Time:%s\r\n", GMRCSystemLog::GetCurrentDataTime());
		fclose(fp);
		//=====================================================================================================================================
		snprintf(sOCRFileName, sizeof(sOCRFileName), "%s%s.%s", sImagePath, sImage, m_strSaveImageExt);
		cv::imwrite(sOCRFileName, oFrame);
		#endif
	}
	catch (cv::Exception& exc)
	{
		m_oLog.OnLogText(__FUNCTION__, "ocv[%d],%s", exc.code, (char*)exc.what());
	}
	catch (std::exception& ext)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)ext.what());
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"unkow error ...........");
	}
}
void GMRCODSpinner::OnSaveODImage(cv::Mat& oFrame, int nTargetCount, int nOK, GMODVTarget* pTarget, SImgProcTask* pTask)
{
	cv::Rect		imgRect;
    char            sFilePath[200],sFileName[80],strImageFileName[800];
	char			strOriginal[400], strOriginalPath[400];
	int				n;

	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	if (m_dblNGUserFrameSkipTimeCount > 0 && nOK==0)//用户要求NG后多少毫秒内不检测
		m_dblNGUserFrameSkipTimeAnchor = GMRCSystemLog::OnTickCount() + m_dblNGUserFrameSkipTimeCount;
	if (m_fnEAOSoftCBFrameTaskProcInfo != NULL)
	{
		memset(m_strUserTargetInfo, 0, sizeof(m_strUserTargetInfo));
		if (pTask == NULL)
			snprintf(m_strUserTargetInfo, sizeof(m_strUserTargetInfo), "{\"Frame\":%d,\"ranges\":%ds-%ds",m_nPLCDevBlock, m_nPLCDevBlock, m_nPLCDevBlock);
		else
			snprintf(m_strUserTargetInfo, sizeof(m_strUserTargetInfo), "{\"Frame\":%d,\"ranges\":%ds-%ds", pTask->nTryCount, pTask->nClassIndex/1000, pTask->nClassIndex/1000);
	}
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	memset(sFileName, 0, sizeof(sFileName));//只有名称没有扩展名，没有路径
	memset(sFilePath, 0, sizeof(sFilePath));//只有路径没有名称
	memset(m_strODRImagePath, 0, sizeof(m_strODRImagePath));
	if (pTask == NULL)
		snprintf(sFileName, sizeof(sFileName), "%s_%02d_%02d", GMRCSystemLog::GetUserArchiveFileName(m_strSaveImagePrefix, NULL), m_nPLCDevID, m_nPLCDevBlock);
	else
		snprintf(sFileName, sizeof(sFileName), "%s_%02d_%02d", GMRCSystemLog::GetUserArchiveFileName(m_strSaveImagePrefix, NULL), pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount);
	if (nOK)
	{
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sFileName, m_strSaveOKImagePath), sFilePath, sizeof(sFilePath));
		m_nTotalOKCount++; OnSaveOCRImage(pTask,oFrame, sFileName, sFilePath, m_strUserTargetInfo);
		if (m_nSaveOKImage == 0)//用户不要求保存
			return;
	}
	else
	{
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sFileName, m_strSaveNGImagePath), sFilePath, sizeof(sFilePath));
		m_nTotalNGCount++; OnSaveOCRImage(pTask,oFrame, sFileName,sFilePath, m_strUserTargetInfo);
		if (m_nSaveNGImage == 0)//用户不要求保存
			return;
	}	
	if(pTask!=NULL)
		GMRCSystemLog::EAOSoftCharCopy(sFileName, pTask->sImgName, sizeof(pTask->sImgName));
	GMRCSystemLog::OnCreatDir(sFilePath);
	//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
	try
	{
		cv::Mat oUserFrame = oFrame;
		if (pTask != NULL)
		{
			if(pTask->pImage!=NULL)
				oUserFrame = cv::cvarrToMat(pTask->pImage);
		}
		if (m_nImageMarkSaveOriginal && !oUserFrame.empty())//保存原始图像
		{

			snprintf(strImageFileName, sizeof(strImageFileName), "%s%s_ori.%s", sFilePath, sFileName, m_strSaveImageExt);
			#ifdef _WINDOWS
			if (_stricmp(m_strSaveImageExt, "jpg") == 0)
			#else
			if (strcasecmp(m_strSaveImageExt, "jpg") == 0)
			#endif // _WINDOWS
			{
				std::vector<int> compress_params;
				compress_params.push_back(cv::IMWRITE_JPEG_QUALITY);
				compress_params.push_back(95);
				cv::imwrite(strImageFileName, oUserFrame, compress_params);
			}
			else
				cv::imwrite(strImageFileName, oUserFrame);
			if (m_fnEAOSoftCBFrameTaskProcInfo != NULL)
			{
				memset(m_strErrorText, 0, sizeof(m_strErrorText));
				snprintf(m_strErrorText, sizeof(m_strErrorText), ",\"image\":%s", strImageFileName);
				strcat(m_strUserTargetInfo, m_strErrorText);
			}
		}
		if (m_nSaveCropImageOffsetX >= 0 && m_nSaveCropImageOffsetY >= 0 && pTarget!=NULL && !oUserFrame.empty())//要求保存目标的切分图像
		{
			for (n = 0; n < nTargetCount; n++)
			{
				imgRect = cv::Rect(pTarget[n].nLeft- m_nSaveCropImageOffsetX, pTarget[n].nTop- m_nSaveCropImageOffsetY, pTarget[n].nWidth+ m_nSaveCropImageOffsetX*2, pTarget[n].nHeight+ m_nSaveCropImageOffsetY*2);
				GMRCMatchShape::EAONormalizeRect(oUserFrame,imgRect);
				cv::Mat oimg = oUserFrame(imgRect);
				snprintf(strImageFileName,sizeof(strImageFileName),"%s%s_crop_%03d.%s", sFilePath, sFileName,n, m_strSaveImageExt);
				cv::imwrite(strImageFileName,oimg);
				if (m_fnEAOSoftCBFrameTaskProcInfo != NULL)
				{
					memset(m_strErrorText, 0, sizeof(m_strErrorText));
					snprintf(m_strErrorText, sizeof(m_strErrorText), ",\"img_crop%d\":%s",n, strImageFileName);
					strcat(m_strUserTargetInfo, m_strErrorText);
				}
			}
		}
		if (m_nSaveODTextDescribe && nTargetCount > 0 && nTargetCount < MAX_DETECT_OBJECT_COUNT && pTarget != NULL)//存储文字描述
		{
			snprintf(strImageFileName, sizeof(strImageFileName), "%s%s.txt", sFilePath, sFileName);
			FILE* fp = fopen(strImageFileName,"wb");
			if (fp != NULL)
			{
				if (m_fnEAOSoftCBFrameTaskProcInfo != NULL)
					strcat(m_strUserTargetInfo, ",\"target\":{");
				for (n = 0; n < nTargetCount; n++)
				{
					//memset(m_strErrorText,0,sizeof(m_strErrorText));
					//snprintf(m_strErrorText, sizeof(m_strErrorText), "%03d,%03d,%03d,%04d,%04d,%04d,%04d,%04d,%s,%s,%s\r\n", n + 1, pTarget[n].nIndex, (int)(pTarget[n].fProb * 1000), pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight, pTarget[n].nDataSize, pTarget[n].sName, pTarget[n].sWGUID, pTarget[n].sTGUID);
					//													   No,Index,Prob,left,top,width,height,datasize,name,w,t
					//fwrite(m_strErrorText, 1, strlen(m_strErrorText), fp);
					fprintf(fp, "%03d,%03d,%03d,%04d,%04d,%04d,%04d,%04d,%s,%s,%s\r\n", n + 1, pTarget[n].nIndex, (int)(pTarget[n].fProb * 1000), pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight, pTarget[n].nDataSize, pTarget[n].sName, pTarget[n].sWGUID, pTarget[n].sTGUID);
					if (m_fnEAOSoftCBFrameTaskProcInfo != NULL)
					{
						memset(m_strErrorText, 0, sizeof(m_strErrorText));
						snprintf(m_strErrorText, sizeof(m_strErrorText), "[\"type\":\"%s\",\"prob\":%4.3f,\"position\":\"%dx%d,%dx%d\",%s]", pTarget[n].sName, pTarget[n].fProb, pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight, pTarget[n].sWGUID);
						strcat(m_strUserTargetInfo, m_strErrorText);
					}
				}
				if (m_fnEAOSoftCBFrameTaskProcInfo != NULL)
					strcat(m_strUserTargetInfo, "}");
				fclose(fp);
			}
		}
		if(m_fnEAOSoftCBFrameTaskProcSave!=NULL)(m_fnEAOSoftCBFrameTaskProcSave)(m_pEAOSoftCBFrameTaskProcSender, pTask, oFrame, nTargetCount, pTarget);
		if (m_nImageMarkLineWidth > 0 && !oFrame.empty())
		{
			for (n = 0; n < nTargetCount; n++)
			{
				if (pTarget[n].nIndex < 0)continue;
				imgRect = cv::Rect(pTarget[n].nLeft, pTarget[n].nTop, pTarget[n].nWidth, pTarget[n].nHeight);
				GMRCMatchShape::EAONormalizeRect(oFrame, imgRect);
				cv::rectangle(oFrame, imgRect, m_nImageMarkLineColor, m_nImageMarkLineWidth);
				snprintf(m_strErrorText, sizeof(m_strErrorText), "[%3.2f]%s", pTarget[n].fProb, pTarget[n].sName);
				if(pTarget[n].nTop>=64)
					cv::putText(oFrame, m_strErrorText, imgRect.tl(), cv::FONT_HERSHEY_SIMPLEX, 1.0, m_nImageMarkLineColor);
				else
					cv::putText(oFrame, m_strErrorText, cv::Point2i(pTarget[n].nLeft, pTarget[n].nTop+64), cv::FONT_HERSHEY_SIMPLEX, 1.0, m_nImageMarkLineColor);
			}
		}
		snprintf(strImageFileName, sizeof(strImageFileName), "%s%s.%s", sFilePath, sFileName,  m_strSaveImageExt);
		if (!oFrame.empty())
		{
			cv::imwrite(strImageFileName, oFrame);
			strcpy(m_strODRImagePath,strImageFileName);
		}
		m_oLog.OnLogText(__FUNCTION__, "[OK:%d]ImageFile:%s", nOK, strImageFileName);
		if(m_pCCTV!=NULL)
			m_pCCTV->MakeUploadInfo(pTarget, nTargetCount, strImageFileName, pTask);
		if (m_fnEAOSoftCBFrameTaskProcInfo != NULL)
		{
			strcat(m_strUserTargetInfo, "}");
			(m_fnEAOSoftCBFrameTaskProcInfo)(m_pEAOSoftCBFrameTaskProcSender, pTask, oFrame, m_strUserTargetInfo);
		}
	}
	catch (cv::Exception& exc)
	{
		m_oLog.OnLogText(__FUNCTION__, "ocv[%d],%s",exc.code,(char*)exc.what());
	}
	catch (std::exception& ext)
	{
		m_oLog.OnLogText(__FUNCTION__,(char*)ext.what());
	}
	catch (...)
	{
		#ifdef _WINDOWS
		m_oLog.OnLogText(__FUNCTION__, "WinError[%d],%s",::GetLastError(),CChineseCodeLib::GetLastErrorDescription().GetBuffer(0));
		#endif // _WINDOWS

	}
}
void GMRCODSpinner::OnSaveNGImage(cv::Mat& oFrame,int nTargetCount,GMODVTarget* pTarget,SImgProcTask* pTask)
{
    char            sODFullFile[400],sImg[400],strImageFileName[400];
	char			strOriginal[400], strOriginalPath[400];
	try
	{
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
		if (m_dblNGUserFrameSkipTimeCount > 0)//用户要求NG后多少毫秒内不检测
			m_dblNGUserFrameSkipTimeAnchor = GMRCSystemLog::OnTickCount() + m_dblNGUserFrameSkipTimeCount;
		//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ 
		if (pTask != NULL)
		{
			#ifdef SECOND_CAMERA
			if (pTask->sGUID[0] == 'A' || pTask->sGUID[0] == 'a')
			{pTask->nCameraIndex = 0; m_nATotalNGCount++;}
			else
			{pTask->nCameraIndex = 1; m_nBTotalNGCount++;}
			#else
			if (pTask != NULL) { pTask->nCameraIndex = 0; m_nTotalNGCount++; }
			#endif
		}
		memset(strOriginal, 0, sizeof(strOriginal));
		memset(strOriginalPath, 0, sizeof(strOriginalPath));
		memset(strImageFileName, 0, sizeof(strImageFileName));
#ifndef MRC_WIN
		if (m_nImageNGShow && !oFrame.empty())
		{
			memset(sImg, 0, sizeof(sImg));
			sprintf(sImg, "Monitor NG [%dx%d]", m_nPLCDevID, m_nPLCDevBlock);
			if (pTask != NULL)
				strcat(sImg, pTask->sGUID);
			cv::namedWindow(sImg, cv::WINDOW_NORMAL);
			cv::imshow(sImg, oFrame);
			cv::waitKey(5);
		}
#endif
#ifdef __USED_OMRON_PLC__
		if (m_pGDevOmroPLC != NULL && pTask != NULL)
		{
			std::unique_lock<std::mutex> lock(m_oMutexFinish);
			if (m_nMethodProcNG &  EODM_NG_PROC_LOCAL)
				m_pGDevOmroPLC->OnSetNG(pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount);
		}
#endif
		#ifdef USED_MODNBUS
		if (m_pAMSModbusClient != NULL)
			m_pAMSModbusClient->OnRegisterValueWrite(m_pAMSModbusClient->m_nAddrRegTrigger, pTask->nTryCount);
		#endif
		memset(sImg, 0, sizeof(sImg));
		memset(sODFullFile, 0, sizeof(sODFullFile));
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchiveFileName(m_strSaveImagePrefix, NULL), sImg, sizeof(sImg));
		strcpy(strImageFileName, sImg);
#ifdef _USED_QT_
		if (pTask == NULL)
			snprintf(pTask->sInfo, sizeof(pTask->sInfo), "%s_%02d_%02d.%s", sImg, m_nPLCDevID, m_nPLCDevBlock, m_strSaveImageExt);
		else
			snprintf(pTask->sInfo, sizeof(pTask->sInfo), "%s_%s_%02d_%02d.%s", sImg, pTask->sGUID, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, m_strSaveImageExt);
#endif
		if (oFrame.empty() || m_strSaveNGImagePath[0] == 0)
		{
#ifdef _USED_NET_CLIENT_
			if (m_pNetClient != NULL)
				m_pNetClient->OnCreateODInfo(pTask->nCameraIndex, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, NULL, nTargetCount, pTarget);
#endif
			return;
		}
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sImg, m_strSaveNGImagePath), sODFullFile, sizeof(sODFullFile));
		GMRCSystemLog::OnCreatDir(sODFullFile);
		{
			std::unique_lock<std::mutex> lock(m_oMutexFinish);
			if (m_nSaveNGImage == 0)
			{
#ifdef _USED_NET_CLIENT_
				if (m_pNetClient != NULL)
					m_pNetClient->OnCreateODInfo(pTask->nCameraIndex, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, NULL, nTargetCount, pTarget);
#endif
				return;
			}
		}

		strcat(sODFullFile, sImg);
		strcpy(strOriginalPath, sODFullFile);
#ifdef SECOND_CAMERA
		if (pTask == NULL)
		{
			snprintf(sImg, sizeof(sImg), "_%02d_%02d.%s", m_nPLCDevID, m_nPLCDevBlock, m_strSaveImageExt);
			snprintf(strOriginal, sizeof(strOriginal), "_%02d_%02d_O.%s", m_nPLCDevID, m_nPLCDevBlock, m_strSaveImageExt);
		}
		else
		{
			snprintf(sImg, sizeof(sImg), "_%s_%02d_%02d.%s", pTask->sGUID, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, m_strSaveImageExt);
			snprintf(strOriginal, sizeof(strOriginal), "_%s_%02d_%02d_O.%s", pTask->sGUID, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, m_strSaveImageExt);
			memset(pTask->sInfo, 0, sizeof(pTask->sInfo));
			strcpy(pTask->sInfo, sODFullFile);
			strcat(pTask->sInfo, sImg);
		}
#else
		if (pTask == NULL)
		{
			snprintf(sImg, sizeof(sImg), "_%02d_%02d.%s", m_nPLCDevID, m_nPLCDevBlock, m_strSaveImageExt);
			snprintf(strOriginal, sizeof(strOriginal), "_%02d_%02d_O.%s", m_nPLCDevID, m_nPLCDevBlock, m_strSaveImageExt);
		}	
		else
		{
			memset(pTask->sImgName, 0, sizeof(pTask->sImgName));
			GMRCSystemLog::EAOSoftCharCopy(sImg, pTask->sImgName, sizeof(pTask->sImgName));
			snprintf(sImg, sizeof(sImg), "_%02d_%02d.%s", pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, m_strSaveImageExt);
			snprintf(strOriginal, sizeof(strOriginal), "_%02d_%02d_O.%s", pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, m_strSaveImageExt);
			GMRCSystemLog::EAOSoftCharCate(sImg, pTask->sImgName, sizeof(pTask->sImgName));
		}
#endif
		strcat(strImageFileName,sImg);
		strcat(sODFullFile,sImg);
		strcat(strOriginalPath, strOriginal);
		cv::imwrite(sODFullFile,oFrame);
		if (m_nImageMarkSaveOriginal > 0 && strOriginalPath[0] != 0 && pTask != NULL)
			cv::imwrite(strOriginalPath, cv::cvarrToMat(pTask->pImage));

		//if (m_pCCTV != NULL)//采集后上传
		//	m_pCCTV->MakeUploadInfo(pTarget, nTargetCount, sODFullFile);
		#ifdef _USED_NET_CLIENT_
		if (m_pNetClient != NULL)
		{
			if((m_nMethodProcNG & EODM_NG_PROC_REPRAT_NO )==0)/* 重复不处理，不上传处理 */
				m_pNetClient->OnCreateODInfo(pTask->nCameraIndex, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, strImageFileName, nTargetCount, pTarget);
			else
			{
				#ifdef __USED_OMRON_PLC__
				if(m_pGDevOmroPLC!=NULL)
				if(m_pGDevOmroPLC->DevIsStop(pTask->nDataIndex + 5 * pTask->nCameraIndex)==0)
					m_pNetClient->OnCreateODInfo(pTask->nCameraIndex, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, strImageFileName, nTargetCount, pTarget);
				#endif
			}
		}
		#endif

        if(nTargetCount>0 && nTargetCount<=MAX_DETECT_OBJECT_COUNT && pTarget!=NULL)
        {
	        strcat(sODFullFile,".txt");
	        FILE* fp = fopen(sODFullFile,"wb");
	        char  sData[1024];
	        if(fp == NULL)
				return;
			for(int n=0;n<nTargetCount;n++)
			{
				snprintf(sData,sizeof(sData),"#%3d),[%d][%3.2f][%s][%dx%d,%dx%d]\r\n",n+1,pTarget[n].nIndex,pTarget[n].fProb,pTarget[n].sName,pTarget[n].nLeft,pTarget[n].nTop,pTarget[n].nWidth,pTarget[n].nHeight);
				fwrite(sData,1,strlen(sData),fp);
			}
			fwrite(strOriginalPath, 1, strlen(strOriginalPath), fp);
	        fclose(fp);
      	}
    }
    catch(cv::Exception& exc)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)exc.what());

    }
    catch(std::exception& ext)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)ext.what());

    }
}
void GMRCODSpinner::OnSaveOKImage(cv::Mat& oFrame,int nTargetCount,GMODVTarget* pTarget,SImgProcTask* pTask)
{
    char            sODFullFile[400],sImg[400];
	try
	{
		if (pTask != NULL)
		{
			#ifdef SECOND_CAMERA
			if (pTask->sGUID[0] == 'A' || pTask->sGUID[0] == 'a')
			{pTask->nCameraIndex = 0; m_nATotalOKCount++;}
			else
			{pTask->nCameraIndex = 1; m_nBTotalOKCount++;}
			#else
			if (pTask != NULL) { pTask->nCameraIndex = 0; m_nTotalOKCount++; }
			#endif
		}

		memset(sImg, 0, sizeof(sImg));
		memset(sODFullFile, 0, sizeof(sODFullFile));
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchiveFileName(m_strSaveImagePrefix, NULL), sImg, sizeof(sImg));
#ifdef _USED_QT_
		if (pTask == NULL)
			snprintf(pTask->sInfo, sizeof(pTask->sInfo), "%s_%02d_%02d.%s", sImg, m_nPLCDevID, m_nPLCDevBlock, m_strSaveImageExt);
		else
			snprintf(pTask->sInfo, sizeof(pTask->sInfo), "%s_%s_%02d_%02d.%s", sImg, pTask->sGUID, pTask->nDataIndex + pTask->nCameraIndex*5, pTask->nTryCount, m_strSaveImageExt);
#endif
		if (oFrame.empty() || m_strSaveOKImagePath[0] == 0)
		{
			#ifdef _USED_NET_CLIENT_
			if (m_pNetClient != NULL && m_nOKImageUploadConsol>0)
				m_pNetClient->OnCreateODInfo(pTask->nCameraIndex, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, NULL, 0, NULL);
			#endif
			return;
		}
		{
			std::unique_lock<std::mutex> lock(m_oMutexFinish);
			if (m_nSaveOKImage == 0)
			{
				#ifdef _USED_NET_CLIENT_
				if (m_pNetClient != NULL && m_nOKImageUploadConsol>0)
					m_pNetClient->OnCreateODInfo(pTask->nCameraIndex, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, NULL, 0, NULL);
				#endif
				return;
			}
		}
		GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetUserArchivePath(sImg,m_strSaveOKImagePath),sODFullFile,sizeof(sODFullFile));
        GMRCSystemLog::OnCreatDir(sODFullFile);

        strcat(sODFullFile,sImg);
#ifdef SECOND_CAMERA
		if(pTask==NULL)
			snprintf(sImg,sizeof(sImg),"_%02d_%02d.%s",m_nPLCDevID,m_nPLCDevBlock,m_strSaveImageExt);
		else
		{
			snprintf(sImg, sizeof(sImg), "_%s_%02d_%02d.%s", pTask->sGUID, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, m_strSaveImageExt);
			memset(pTask->sInfo, 0, sizeof(pTask->sInfo));
			strcpy(pTask->sInfo, sODFullFile);
			strcat(pTask->sInfo, sImg);
		}
#else
		if(pTask==NULL)
	        snprintf(sImg,sizeof(sImg),"_%02d_%02d.%s",m_nPLCDevID,m_nPLCDevBlock,m_strSaveImageExt);
		else
		{
			memset(pTask->sImgName,0,sizeof(pTask->sImgName));
			GMRCSystemLog::EAOSoftCharCopy(sImg, pTask->sImgName, sizeof(pTask->sImgName));
			snprintf(sImg, sizeof(sImg), "_%02d_%02d.%s", pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, m_strSaveImageExt);
			GMRCSystemLog::EAOSoftCharCate(sImg, pTask->sImgName, sizeof(pTask->sImgName));
		}
#endif
        strcat(sODFullFile,sImg);
        cv::imwrite(sODFullFile,oFrame);
		if (m_pCCTV != NULL)//采集后上传
			m_pCCTV->MakeUploadInfo(pTarget, nTargetCount, sODFullFile,pTask);

		if(nTargetCount>0 && nTargetCount<=MAX_DETECT_OBJECT_COUNT && pTarget!=NULL)
        {
	        strcat(sODFullFile,".txt");
	        FILE* fp = fopen(sODFullFile,"wb");
	        char  sData[1024];
	        if(fp == NULL)
				return;
			for(int n=0;n<nTargetCount;n++)
			{
				snprintf(sData,sizeof(sData),"#%3d),[%d][%3.2f][%s][%dx%d,%dx%d]\r\n",n+1,pTarget[n].nIndex,pTarget[n].fProb,pTarget[n].sName,pTarget[n].nLeft,pTarget[n].nTop,pTarget[n].nWidth,pTarget[n].nHeight);
				fwrite(sData,1,strlen(sData),fp);
			}
	        fclose(fp);
      	}
#ifdef _USED_NET_CLIENT_
		if(m_pNetClient != NULL && m_nOKImageUploadConsol>0)
			m_pNetClient->OnCreateODInfo(pTask->nCameraIndex, pTask->nDataIndex + 5 * pTask->nCameraIndex, pTask->nTryCount, sImg, nTargetCount, pTarget);
#endif
    }
    catch(cv::Exception& exc)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)exc.what());

    }
    catch(std::exception& ext)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)ext.what());

    }
}









int	GMRCODSpinner::ODUserRealFindClass(int nTargetCount, GMODVTarget* pTarget)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	
	int	iCount, i;
	
	if (nTargetCount <= 0 || pTarget == NULL || m_oUserRealFindClassCount < 1)
		return -1; 
	iCount = 0;
	for (i = 0; i < nTargetCount; i++)
	{
		for (int n = 0; n < m_oUserRealFindClassCount; n++)
		{
			if (m_oUserRealFindClass[n] == pTarget[i].nIndex)
			{iCount++; break;}
		}
	}
	return iCount;
}
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@4
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
/* 返回
   <0则表示无需检测 
   =0在敏感区域没有检测到指定类别
   >0在敏感区域检测到指定类别
*/
int	GMRCODSpinner::ODUserSensitiveRegions(cv::Mat& oUserFrame,int nTargetCount, GMODVTarget* pTarget)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);


	/* 1、没有数据；2、没有敏感区域；3、用户不要求区域检测；4、没有敏感区域类别 */
	if (nTargetCount <= 0 || pTarget == NULL || m_oUserSensitiveRegions.size() < 1 || m_nODUserSensitiveRegions == 0 || m_nODUserSensitiveRegionClassCount <= 0)
		return -1;

	cv::Rect						oRC, oDstRC;
	int								m, n, iCount = 0;

	for (n = 0; n < nTargetCount; n++)
	{
		//if (IsODUserSensitiveRegionClass(pTarget[n].nIndex) == 0)
		//	continue;

		GMRCMatchShape::RectWindow2OpenCV(oRC,pTarget[n].nLeft,pTarget[n].nTop, pTarget[n].nLeft + pTarget[n].nWidth, pTarget[n].nTop + pTarget[n].nHeight);
		/*
		oRC.left = pTarget[n].nLeft; oRC.top = pTarget[n].nTop;
		oRC.right = pTarget[n].nLeft + pTarget[n].nWidth;
		oRC.bottom = pTarget[n].nTop + pTarget[n].nHeight;
		*/
		for (m = 0; m < m_oUserSensitiveRegions.size(); m++)
		{
			//if (0 != ::IntersectRect(&oDstRC, &m_oUserSensitiveRegions[m], &oRC))//如果矩形存在交集，返回值是非0，否则是0。
			if(GMRCMatchShape::ocvRectIntersect(oRC, m_oUserSensitiveRegions[m]))
			{
				pTarget[n].nDataSize++;
				iCount++;
			}
		}
	}
	if (m_nODUserSensitiveRegionsDraw > 0)
	{
		for (m = 0; m < m_oUserSensitiveRegions.size(); m++)
		{
			GMRCMatchShape::OnDrawOutline(oUserFrame, m_oUserSensitiveRegions[m], cv::Scalar(0, 0, 255), 2 * m_nImageMarkLineWidth);
			//cv::rectangle(oUserFrame, m_oUserSensitiveRegions[m], cv::Scalar(0, 0, 255), 2 * m_nImageMarkLineWidth);
		}
	}
	return iCount;
}
#ifdef _WINDOWS
int GMRCODSpinner::GetUserSensitiveRegions(std::vector<CRect>& oRegions)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	CRect wRect;
	for (int n = 0; n < m_oUserSensitiveRegions.size(); n++)
	{
		GMRCMatchShape::RectOpenCV2Window(m_oUserSensitiveRegions[n], wRect);
		oRegions.push_back(wRect);
	}
	return oRegions.size();
}
int	GMRCODSpinner::SetUserSensitiveRegions(std::vector<CRect>& oRegions)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_oUserSensitiveRegions.clear();
	cv::Rect oRect;
	for (int n = 0; n < m_oUserSensitiveRegions.size(); n++)
	{
		GMRCMatchShape::RectWindow2OpenCV(oRect,oRegions[n]);
		m_oUserSensitiveRegions.push_back(oRect);
	}
	OnUserRegionSave(m_oUserSensitiveRegions, OD_SENSITIVE_REGIONS_FILE_NAME);
	return oRegions.size();
}
#endif

int	GMRCODSpinner::GetUserSensitiveRegions(std::vector<cv::Rect>& oRegions)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	oRegions.assign(m_oUserSensitiveRegions.begin(), m_oUserSensitiveRegions.end());//清空原数据，赋予新数据
	return oRegions.size();
}
int	GMRCODSpinner::SetUserSensitiveRegions(std::vector<cv::Rect>& oRegions)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_oUserSensitiveRegions.assign(oRegions.begin(), oRegions.end());//清空原数据，赋予新数据
	OnUserRegionSave(m_oUserSensitiveRegions, OD_SENSITIVE_REGIONS_FILE_NAME);
	return oRegions.size();
}
int	GMRCODSpinner::GetODUserSensitiveRegions()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return m_nODUserSensitiveRegions;
}
int	GMRCODSpinner::SetODUserSensitiveRegions(int nRequestOD)/* 设置是否检测 */
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_nODUserSensitiveRegions = nRequestOD;
#ifdef _WINDOWS
	GMRCSystem::OnEAOConfigWrite("System", "ODUserSensitiveRegions", m_nODUserSensitiveRegions);
#else
#endif
	return m_nODUserSensitiveRegions;
}
int	GMRCODSpinner::OnReadODUserSensitiveRegionClass(char* sText)
{
	m_nODUserSensitiveRegionClassCount = 0;
	memset(m_nODUserSensitiveRegionClass, 0, sizeof(m_nODUserSensitiveRegionClass));
	if (sText == 0)
		return m_nODUserSensitiveRegionClassCount;
	if (sText[0] == NULL)
		return m_nODUserSensitiveRegionClassCount;
	const char s[2] = ",";
	char *token;
	//================================================
	/* 获取第一个子字符串 */
	token = strtok(sText, s);

	/* 继续获取其他的子字符串 */
	while (token != NULL)
	{
		if (m_nODUserSensitiveRegionClassCount >= MAX_EXCLUDE_PLC_SITE)
			break;
		m_nODUserSensitiveRegionClass[m_nODUserSensitiveRegionClassCount] = atol(token);
		token = strtok(NULL, s);
		m_nODUserSensitiveRegionClassCount++;
	}
	return m_nODUserSensitiveRegionClassCount;
}

int	GMRCODSpinner::IsODUserSensitiveRegionClass(int nClass)
{
	for (int n = 0; n < m_nODUserSensitiveRegionClassCount; n++)
	{
		if (m_nODUserSensitiveRegionClass[n] == nClass)
			return 1;
	}
	return 0;
}
int	GMRCODSpinner::OnUserText2Region(char* sText, cv::Rect& oRect)
{
	int n;
	if (sText == NULL)
		return -1;
	if (sText[0] == 0)
		return -2;
	char* str = strtok(sText, ","); n = 0;
	while (str != NULL)
	{
		switch (n)
		{
		case 0:oRect.x = atoi(str); break;
		case 1:oRect.y = atoi(str); break;
		case 2:oRect.width = atoi(str); break;
		case 3:oRect.height = atoi(str); break;
		default:break;
		}
		//printf("%s\n", str);
		str = strtok(NULL, ","); n++;
	}
	return 1;
}
int GMRCODSpinner::OnUserRegionLoad(std::vector<cv::Rect>& oRegions, char* sFileName)
{
	FILE*	fp;
	char	sInfo[1024];
	int		n;

	if (sFileName == NULL)
		return -1;
	if (sFileName[0] == 0)
		return -2;
	std::ifstream classNamesFile(sFileName);
	oRegions.clear();
	if (classNamesFile.is_open())
	{
		std::string className = "";
		cv::Rect		oRC;
		while (getline(classNamesFile, className))
		{
			memset(sInfo, 0, sizeof(sInfo));
			strcpy(sInfo, className.c_str());
			if (OnUserText2Region(sInfo, oRC) > 0)
				oRegions.push_back(oRC);
		}
	}
	return oRegions.size();
}

int GMRCODSpinner::OnUserRegionSave(std::vector<cv::Rect>& oRegions, char* sFileName)
{
	char						 sInfo[200];
	FILE*						 fp;
	int							n;

	if (sFileName == NULL)
		return -1;
	if (sFileName[0] == 0)
		return -2;
	fp = fopen(sFileName, "wb");
	for (n = 0; n < oRegions.size(); n++)
	{
		memset(sInfo, 0, sizeof(sInfo));
		snprintf(sInfo, sizeof(sInfo), "%d,%d,%d,%d\r\n", oRegions[n].x, oRegions[n].y, oRegions[n].width, oRegions[n].height);
		fwrite(sInfo, 1, strlen(sInfo), fp);
	}
	fclose(fp);
	return 1;
}
int	GMRCODSpinner::RefreshODUserSensitiveRegions()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	OnUserRegionLoad(m_oUserSensitiveRegions, OD_SENSITIVE_REGIONS_FILE_NAME);
	return m_oUserSensitiveRegions.size();
}