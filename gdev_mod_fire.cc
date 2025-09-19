#include "stdafx.h"
#include "gdev_mod_fire.h"
#include "gmrc_mgr_camera.h"
#include "gmrc_dev_ffmpeg.h"
#ifdef USED_HK_CAMERA
#include "gmrc_hk_camera.h"
#endif


GMRCDevODFire::GMRCDevODFire()
{
	m_nRestartODSVideo = 0;
	m_pCamera = NULL;
	memset(m_oTaskData,0,sizeof(SODTaskData)*EMAX_TASK_DATA_COUNT);
	m_nTaskDataCount = 0;
	m_fnCBFireWarning = NULL;
	m_pUserSender = NULL;
#ifdef _WIN32
	m_hMainWnd = NULL;
	m_nUserMsg = WM_USER + 251;
#endif
	m_nCameraAreaNo = 0;
	m_nUsedMoveFrame = 1;
	m_pFlameDiscoverer = NULL;
	m_pWait2ProcTask = NULL;
}
#ifdef _WIN32
void GMRCDevODFire::SetUserMessage(HWND hWnd, UINT msg)
{
	m_hMainWnd = hWnd;
	m_nUserMsg = msg;
}
#endif

void GMRCDevODFire::SetCBFireWarning(void* pSender, EAOSoftCBFireWarning fn)
{
	m_fnCBFireWarning = fn;
	m_pUserSender = pSender;
}
GMRCDevODFire::~GMRCDevODFire()
{
	for (int n = 0; n < EMAX_TASK_DATA_COUNT; n++)
	{
		if (m_oTaskData[n].oTask.pImage != NULL)
			cvReleaseImage(&m_oTaskData[n].oTask.pImage);
	}
}
SODTaskData* GMRCDevODFire::GetEmptyTaskData()
{
	if (m_nTaskDataCount >= EMAX_TASK_DATA_COUNT || m_nTaskDataCount < 0)
		return NULL;
	m_nTaskDataCount++;
	return &m_oTaskData[m_nTaskDataCount-1];
}
int	GMRCDevODFire::OnFire2Warning()
{
	double	dblLastTime;
	int		iFireFrameCount;

	if (m_nTaskDataCount < 2)
		return 0;
	iFireFrameCount = 0;
	dblLastTime = GMRCSystemLog::OnTickCount();
	for (int n = m_nTaskDataCount - 1; n >= 0; n--)
	{
		if ((dblLastTime - m_oTaskData[n].oTask.dblTime) > 15000)/* 最近15秒的 */
			continue;
		iFireFrameCount++;
	}
	if (iFireFrameCount > 10)
		return 1;
	return 0;
}
SODTaskData* GMRCDevODFire::GetTaskData(int nIndex)
{
	if (nIndex < 0 || nIndex >= m_nTaskDataCount)
		return NULL;
	return &m_oTaskData[nIndex];
}
void GMRCDevODFire::ODEAOSoftCBFrameTaskDelete(void* pSender, void* xObject)
{
	if (xObject == NULL)
		return;
	try
	{
		SImgProcTask* pTask = (SImgProcTask*)xObject;
		if (pTask->pImage != NULL)
			cvReleaseImage(&pTask->pImage);
	}
	catch (cv::Exception & ocvx){}
}
void GMRCDevODFire::ODEAOSoftCBFrameTaskCreate(void* pSender, void* xObject)
{
	if (xObject == NULL)
		return;
	SImgProcTask* pTask = (SImgProcTask*)xObject;
	pTask->pImage = NULL;
}
void GMRCDevODFire::CBFrameTaskCreate(char* sCameraGUID, SImgProcTask** pTask)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	int nDataRetrieveCount = 0;

	*pTask = m_oFrameMgr.GetFree(sizeof(SImgProcTask), &nDataRetrieveCount);

	if ((*pTask) != NULL)
		(*pTask)->cFrameState = EFTASK_PROC_WAIT;
	else
		m_oLog.OnLogText(__FUNCTION__, "FrameMgr is null.nDataRetrieveCount=%d", nDataRetrieveCount);
}
void GMRCDevODFire::CBFrameTaskSetFree(SImgProcTask* pTask)
{
	m_oFrameMgr.SetFree(pTask);
}
void GMRCDevODFire::CBFrameTaskSetUsed(SImgProcTask* pTask)
{
	if (pTask != NULL)
	{//纯粹是为了加锁
		//std::unique_lock<std::mutex> lock(m_oMutexFinish);
		//m_lTotalFrameCount++;
	}
	m_oFrameMgr.SetUsed(pTask);
	//m_oLog.OnLogText(__FUNCTION__, "UB%08d)->ALL:%d,FREE:%d,Used:%d",::GetCurrentThreadId(), m_oFrameMgr.GetAllSize(), m_oFrameMgr.GetFreeSize(), m_oFrameMgr.GetUsedSize());

}
int GMRCDevODFire::CBFrameError(SImgProcTask* pTask, long w, const char* s)
{
	if (pTask != NULL)
		m_oLog.OnLogText(__FUNCTION__, "Camera[%s]%lld.error:%s", pTask->sGUID, w, s);
	m_oLog.OnLogText(__FUNCTION__, "Camera Error %lld,%s.", w,s);
	SetODSVideoRestart(1);
	return EAO_ODV_ERROR_FINISH;
}
int GMRCDevODFire::CBFrameComplete(SImgProcTask* pTask, long w, long l)
{
	if (pTask != NULL)
		m_oLog.OnLogText(__FUNCTION__, "Camera[%s]%lld/%lld.", pTask->sGUID, w, l);
	m_oLog.OnLogText(__FUNCTION__, "Camera Complete %lld/%lld.",  w, l);
	SetODSVideoRestart(1);
	return EAO_ODV_ERROR_FINISH;// EAO_ODV_ERROR_RESTART
}
void GMRCDevODFire::CBFrame(char* sCameraGUID, cv::Mat& oFrame, long lFrameCount, long lFrameTotalCount)
{
}
void GMRCDevODFire::SetODSVideoRestart(int nRestart)
{
	std::unique_lock<std::mutex>	lock(m_oMutexObjectDetect);//锁数据
	m_nRestartODSVideo = nRestart;
}
int	GMRCDevODFire::GetODSVideoRestart()
{
	std::unique_lock<std::mutex>	lock(m_oMutexObjectDetect);//锁数据
	return m_nRestartODSVideo;
}
GMRCBaseCameraDev* GMRCDevODFire::CameraCreate(GBaseIni& oConfig, char* sAppName, int nStartThread)
{
	GMRCBaseCameraDev*      xCamera = NULL;
	char                    strInfo[400], strVInfo[400];
	int                     nRet;

	memset(strInfo, 0, sizeof(strInfo));
	memset(strVInfo, 0, sizeof(strVInfo));

	m_oLog.OnLogText(__FUNCTION__, (char*)"AppName:%s,dev_kind:%d", sAppName, oConfig.iniGetInt(sAppName, "dev_kind", 0));
	switch (oConfig.iniGetInt(sAppName, "dev_kind", 0))
	{
	default:return NULL;
	case EAO_DEVK_CAMERA_OCV:xCamera = new GMRCBaseCameraDev(); break;
	case EAO_DEVK_CAMERA_FFMPEG:xCamera = new GMRCDevFFMpeg(); break;
	#ifdef USED_HK_CAMERA
	case EAO_DEVK_CAMERA_HAIKANG:xCamera = new GMRCHKCamera(); break;
	#endif	
	}
	GMRCSystemLog::EAOSoftCharCopy(sAppName, xCamera->m_strConfigUserAppName, sizeof(xCamera->m_strConfigUserAppName));
	GMRCSystemLog::EAOSoftCharCopy(oConfig.gFilename, xCamera->m_strConfigUserFileName, sizeof(xCamera->m_strConfigUserFileName));
	xCamera->OnInitialize(sAppName, sAppName, oConfig.iniGetInt(sAppName, "ODScoutTime", 40));
	xCamera->OnConfigLoad(oConfig.gFilename, sAppName);
	if (xCamera->GetScountTime() <= 0 || xCamera->m_strVideoFileName.size() < 1)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"failed Camera[%s] ScountTime:%d,VideoFileName:%s", xCamera->m_strConfigUserAppName, xCamera->GetScountTime(), xCamera->m_strVideoFileName.data());
		delete xCamera;
		return NULL;
	}
	nRet = xCamera->DevInit(strInfo, strVInfo);
	//===================================================================================================================================
	GMRCSystemLog::EAOSoftCharCopy(oConfig.gFilename, xCamera->m_strConfigUserFileName, sizeof(xCamera->m_strConfigUserFileName));
	GMRCSystemLog::EAOSoftCharCopy(sAppName, xCamera->m_strConfigUserAppName, sizeof(xCamera->m_strConfigUserAppName));

	xCamera->SetCBFrameTaskCreate(this, GMRCDevODFire::OnCallbankFrameTaskCreate);
	xCamera->SetCBFrameTaskSetFree(this, GMRCDevODFire::OnCallbankFrameTaskSetFree);
	xCamera->SetCBFrameTaskSetUsed(this, GMRCDevODFire::OnCallbankFrameTaskSetUsed);
	xCamera->SetCBFrameTaskComplete(this, GMRCDevODFire::OnCallbankFrameTaskComplete);
	xCamera->SetCBFrameTaskError(this, GMRCDevODFire::OnCallbankFrameTaskError);
	xCamera->SetCBFrame(this, GMRCDevODFire::OnCallbankFrame);
	xCamera->m_lODCountFrameTotal = 0;
	xCamera->m_lODCountFrame = 0;
	xCamera->m_pThreadHandle = NULL;
	xCamera->m_nCameraIndex = 0;

	m_oLog.OnLogText(__FUNCTION__, (char*)"success Camera[%s] ScountTime:%d,VideoFileName:%s", xCamera->m_strConfigUserAppName, xCamera->GetScountTime(), xCamera->m_strVideoFileName.data());
	if (nStartThread > 0)
	{
		xCamera->OnFrameContinue();
		xCamera->DevStart();
		xCamera->m_pThreadHandle = new std::thread(&GMRCBaseCameraDev::OnRun, xCamera);
		xCamera->DevReady();
		m_oLog.OnLogText(__FUNCTION__, (char*)"success Camera[%s],threadID:%d", xCamera->m_strConfigUserAppName, xCamera->m_nThreadID);
	}
	return xCamera;
}
int GMRCDevODFire::CBFrameTaskGetUsed(char* sDevGUID, SImgProcTask** pTask)
{
	if(m_oFrameMgr.GetHomeSize()>0)
		*pTask = m_oFrameMgr.GetHome();
	return 1;
}
int GMRCDevODFire::CBFrameTaskSetFree(char* sDevGUID, SImgProcTask*  pTask)
{
	if(pTask!=NULL)
		m_oFrameMgr.SetFree(pTask);
	return 1;
}
int	GMRCDevODFire::OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* 毫秒 */)
{
	m_oFrameMgr.SetUserCallback(this, ODEAOSoftCBFrameTaskCreate, ODEAOSoftCBFrameTaskDelete, NULL);
	m_oFrameMgr.OnInitialize(32, 64,sizeof(SImgProcTask));
	return GMRCStocker::OnInitialize(sCaption, sDevGUID, nScoutTime);
}
void GMRCDevODFire::CBFrameTaskProcODResult(char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, int iOK, int nTargetCount, GMODVTarget* pTarget, char* strInfo, char* sImageMarkFileName, char* strImageOriginalFileName)
{
	//if (iOK == 0)//没有找到
	//	return;
	if (GMRCSystemLog::FileExist(sImageMarkFileName))
	{
		if (m_fnCBFireWarning != NULL)
			(m_fnCBFireWarning)(m_pUserSender, this, pTask, oFrame, iOK, nTargetCount, pTarget, strInfo, sImageMarkFileName, strImageOriginalFileName);
	}
	//m_oLog.OnLogText(__FUNCTION__, (char*)"iOK:%d,nTargetCount:%d,Info:%s", iOK, nTargetCount, strInfo);
	//m_oMoveFrame.OnDisplayImage(oFrame,"CBFrameTaskProcODResult");
}
void GMRCDevODFire::CBFrameTaskProcSave(char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget)
{
}
void GMRCDevODFire::CBFrameTaskProcInfo(char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, char* strInfo)
{
}
void GMRCDevODFire::OnUninitialize()
{
	DevStop();
}
int	GMRCDevODFire::DevInit(GBaseIni& oCfg, const char* sAppName)
{
	if (sAppName == NULL)sAppName = "odx_fire";
	//============================================================
	m_nCameraAreaNo = oCfg.iniGetInt(sAppName,"CtrlAreaNo",0);
	m_nUsedMoveFrame = oCfg.iniGetInt(sAppName,"UsedMoveFrame",0);
	//============================================================
	m_oMoveFrame.SetConfigAppName((char*)sAppName); 
	m_oMoveFrame.OnInitialize("","","");
	//============================================================
	m_pFlameDiscoverer = new GMRCODInspector();
	m_pFlameDiscoverer->OnInitialize("eaosoft_odx_fire", "", 0/*通知执行*/);
	m_pFlameDiscoverer->DevInit(oCfg, (char*)sAppName);
	m_pFlameDiscoverer->SetEAOSoftCBFrameTaskFetch(this, GMRCDevODFire::EAOSoftCBFrameTaskSetFree, GMRCDevODFire::EAOSoftCBFrameTaskGetUsed);
	m_pFlameDiscoverer->SetEAOSoftCBFrameTaskProc(this, NULL, NULL, GMRCDevODFire::EAOSoftCBFrameTaskProcSave, GMRCDevODFire::EAOSoftCBFrameTaskProcODResult, GMRCDevODFire::EAOSoftCBFrameTaskProcInfo);
	//============================================================
	m_pCamera = CameraCreate(oCfg, (char*)sAppName,0);
	m_oLog.OnLogText(__FUNCTION__, (char*)"CtrlAreaNo:%d,UsedMoveFrame:%d", m_nCameraAreaNo, m_nUsedMoveFrame);
	//============================================================
	#ifdef _DEBUGx
	m_oMoveFrame.SetShowImage(true);
	#endif
	return GMRCStocker::DevInit(oCfg, sAppName);
}
int	GMRCDevODFire::DevStart()
{
	//================================================================================================
	if (m_pFlameDiscoverer != NULL)
	{
		m_pFlameDiscoverer->DevStart();
		m_pFlameDiscoverer->m_pThreadHandle = new std::thread(&GMRCODInspector::OnRun, m_pFlameDiscoverer);
		m_pFlameDiscoverer->DevReady();
	}
	//================================================================================================
	if (m_pCamera != NULL)
	{
		m_pCamera->OnFrameContinue();
		m_pCamera->DevStart();
		m_pCamera->m_pThreadHandle = new std::thread(&GMRCBaseCameraDev::OnRun, m_pCamera);
		m_pCamera->DevReady();
	}
	return GMRCStocker::DevStart();
}
void GMRCDevODFire::DevStop()
{
	if (m_pCamera != NULL)
	{
		if (m_pCamera->m_pThreadHandle != NULL)
			m_pCamera->OnWaitFinish();
		delete m_pCamera;
		m_pCamera = NULL;
	}
	if (m_pFlameDiscoverer != NULL)
	{
		if (m_pFlameDiscoverer->m_pThreadHandle != NULL)
			m_pFlameDiscoverer->OnWaitFinish();
		delete m_pFlameDiscoverer;
		m_pFlameDiscoverer = NULL;
	}
}
int GMRCDevODFire::CameraRetsart()
{
	if (m_pCamera == NULL)
		return -1;
	try
	{
		std::string appName = m_pCamera->m_strConfigUserAppName;
		std::string cfgName = m_pCamera->m_strConfigUserFileName;
		m_oLog.OnLogText(__FUNCTION__, (char*)"Camera:%s->%s shutdown...", m_pCamera->m_strConfigUserAppName, m_pCamera->m_strConfigUserFileName);
		GBaseIni oConfig(cfgName.data());
		if (m_pCamera->m_pThreadHandle != NULL)
			m_pCamera->OnWaitFinish();
		delete m_pCamera;
		m_pCamera = CameraCreate(oConfig, (char*)appName.data(), 1);
		if (m_pCamera == NULL)
			return -2;
		m_oLog.OnLogText(__FUNCTION__, (char*)"Camera:%s->%s start...", m_pCamera->m_strConfigUserAppName, m_pCamera->m_strConfigUserFileName);
	}catch(...)
	{ }
	return 1;
}

int GMRCDevODFire::OnProcesserCenter()
{
	SImgProcTask*	pTask;
	SXFrameData*	xMoveFrameData;
	SODTaskData*	xTaskData;
	cv::Mat			oFrame;
	int				nMoveObjectCount;

	for (;;)
	{
		if (CheckFinish())break;
		//================================================
		if (GetODSVideoRestart())//相机停止工作了
		{
			if (CameraRetsart() < 0) 
			{RequestFinish(); return 0;}
			SetODSVideoRestart(0); 
		}
		//================================================
		//是否有数据帧
		pTask = m_oFrameMgr.GetUsed();
		if (pTask == NULL)break;
		if (m_nUsedMoveFrame == 0)//不做移动检测
		{
			if (m_pFlameDiscoverer != NULL)
			{
				if (m_pFlameDiscoverer->CheckObjectDetect() == false)/* 目前处于空闲状态 */
				{
					if (m_oFrameMgr.GetHomeSize() >= 32)
					{
						m_oLog.OnLogText(__FUNCTION__, (char*)"Too many home:%d", m_oFrameMgr.GetHomeSize());
						for (;;)
						{
							if (m_oFrameMgr.GetHomeSize() <= 16)break;
							m_oFrameMgr.SetFree(m_oFrameMgr.GetHome());
						}
						m_pFlameDiscoverer->RequestObjectDetect();/* 催促抓紧处理 */
						goto NEXT_TASK;
					}
					m_oFrameMgr.SetHome(pTask);
					m_pFlameDiscoverer->RequestObjectDetect();
					continue;
				}
				else /* 正在忙 */
					goto NEXT_TASK;
			}
			else /* 没有检测器 */
				goto NEXT_TASK;
		}
		else
		{
			oFrame = cv::cvarrToMat(pTask->pImage);
			nMoveObjectCount = m_oMoveFrame.OnRunDetect(oFrame);
			if (nMoveObjectCount <= 0)/* 没有移动东西 */
				goto NEXT_TASK;
			if (m_oFrameMgr.GetHomeSize() >= 32)
			{
				m_oLog.OnLogText(__FUNCTION__, (char*)"MOF->Too many home:%d", m_oFrameMgr.GetHomeSize());
				for (;;)
				{
					if (m_oFrameMgr.GetHomeSize() <= 16)break;
					m_oFrameMgr.SetFree(m_oFrameMgr.GetHome());
				}
				m_pFlameDiscoverer->RequestObjectDetect();/* 催促抓紧处理 */
				goto NEXT_TASK;
			}
			m_oFrameMgr.SetHome(pTask);
			m_pFlameDiscoverer->RequestObjectDetect();
			continue;
			//=====================================================
			/*
			if (m_pFlameDiscoverer->OnTaskProc(pTask) > 0)
			{
				xTaskData = GetEmptyTaskData();
				if (xTaskData != NULL)
				{
					GMRCBaseCameraDev::CloneCBFrameTask(pTask,&xTaskData->oTask);
					memcpy(&xTaskData->oData, m_oMoveFrame.GetTargets(),sizeof(SXFrameData));
				}
				if (OnFire2Warning() > 0)
				{
					if(m_fnCBFireWarning!=NULL)(m_fnCBFireWarning)(m_pUserSender,m_pCamera,m_oTaskData,m_nTaskDataCount);
					#ifdef _WIN32
					if (m_hMainWnd != NULL)SendMessage(m_hMainWnd, m_nUserMsg,(WPARAM)this,(LPARAM)m_pCamera);
					#endif	
					m_nTaskDataCount = 0;
				}
			}*/
			//=====================================================
		}
		NEXT_TASK:
		m_oFrameMgr.SetFree(pTask);
	}
	return 1;
}
