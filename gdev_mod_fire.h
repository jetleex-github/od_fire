#ifndef __EAOSOFT_JETLEEX_DEVICE_ODM_FIRE_20250915_182478_HXX__
#define __EAOSOFT_JETLEEX_DEVICE_ODM_FIRE_20250915_182478_HXX__
#pragma once
#include "gmrc_od_inspector.h"
#include "gbase_dev_camera.h"
#include "gbase_stocker.h"
#include "gmrc_move_frame.h"
//====================================================================================================================
class GMRCDevODFire;
typedef struct _tgaSODTaskData
{
	SImgProcTask	oTask;
	SXFrameData		oData;
}SODTaskData;
#define EMAX_TASK_DATA_COUNT		16
//====================================================================================================================
typedef void(*EAOSoftCBFireWarning)(void* pSender, GMRCDevODFire* pDevODFire, SImgProcTask* pTask, cv::Mat& oFrame, int iOK, int nTargetCount, GMODVTarget* pTarget, char* strInfo, char* sImageMarkFileName, char* strImageOriginalFileName);
//====================================================================================================================
class GMRCDevODFire : public GMRCStocker
{
public:
	GMRCDevODFire();
	~GMRCDevODFire();
public:
	int									OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* 毫秒 */);
	void  								OnUninitialize();
	virtual int							DevInit(GBaseIni& oCfg, const char* sAppName);
	virtual int							DevStart();
	virtual void						DevStop();
	void								SetCBFireWarning(void* pSender, EAOSoftCBFireWarning fn);
	#ifdef _WIN32
	void								SetUserMessage(HWND hWnd, UINT msg);
	#endif
public:
	GMRCBaseCameraDev*					GetCamera() { return m_pCamera; };
	SODTaskData*						GetTaskData(int nIndex = 0);
	int									GetTaskDataCount() { return m_nTaskDataCount; };
	int									GetAreaNo() { return m_nCameraAreaNo; }
protected:
	virtual int 						OnProcesserCenter();
private:
	GBaseObjectStore<SImgProcTask>		m_oFrameMgr;
	GMRCBaseCameraDev*					m_pCamera;
	GMRCBaseCameraDev*					CameraCreate(GBaseIni& oConfig, char* sAppName, int nStartThread);
	int									CameraRetsart();
	char								m_strLastStartTime[40];
	int									m_nRestartODSVideo;/* 重新启动所有视频源 */
private:
	EAOSoftCBFireWarning				m_fnCBFireWarning;
	void*								m_pUserSender;
#ifdef _WIN32
	HWND								m_hMainWnd;
	UINT								m_nUserMsg;
#endif
public:
	GMRCODInspector*					m_pFlameDiscoverer;	/* 火焰发现者 */
	GBaseMoveFrame						m_oMoveFrame;		/* 过滤帧是否有移动 */
	int									m_nCameraAreaNo;	/* 地区编号 */
	int									m_nUsedMoveFrame;	/* 做移动帧检测 */
private:
	SImgProcTask*						m_pWait2ProcTask;
private:
	SODTaskData							m_oTaskData[EMAX_TASK_DATA_COUNT];
	int									m_nTaskDataCount;
	SODTaskData*						GetEmptyTaskData();
	int									OnFire2Warning();/* 是否发出警告 */
public:
	static void							ODEAOSoftCBFrameTaskDelete(void* pSender, void* xObject);
	static void							ODEAOSoftCBFrameTaskCreate(void* pSender, void* xObject);
public:
	void								SetODSVideoRestart(int nRestart);
	int									GetODSVideoRestart();
public:
	static void 						OnCallbankFrameTaskCreate(void* pSender, char* sCameraGUID, SImgProcTask** pTask) { if (pSender)((GMRCDevODFire*)pSender)->CBFrameTaskCreate(sCameraGUID, pTask); }
	static void 						OnCallbankFrameTaskSetFree(void* pSender, SImgProcTask* pTask) { if (pSender)((GMRCDevODFire*)pSender)->CBFrameTaskSetFree(pTask); }
	static void 						OnCallbankFrameTaskSetUsed(void* pSender, SImgProcTask* pTask) { if (pSender)((GMRCDevODFire*)pSender)->CBFrameTaskSetUsed(pTask); }
	static void 						OnCallbankFrame(void* pSender, char* sCameraGUID, cv::Mat& oFrame, long lFrameCount, long lFrameTotalCount) { if (pSender)((GMRCDevODFire*)pSender)->CBFrame(sCameraGUID, oFrame, lFrameCount, lFrameTotalCount); }
	static int  						OnCallbankFrameTaskComplete(void* pSender, SImgProcTask* pTask, long lFrameCount, long lTotalFrameCount) { if (pSender)return ((GMRCDevODFire*)pSender)->CBFrameComplete(pTask, lFrameCount, lTotalFrameCount); return 0; }
	static int							OnCallbankFrameTaskError(void* pSender, SImgProcTask* pTask, long nErrorCode, const char* s) { if (pSender)return ((GMRCDevODFire*)pSender)->CBFrameError(pTask, nErrorCode, s); return 0; }
protected:
	virtual void						CBFrameTaskCreate(char* sCameraGUID, SImgProcTask**);
	virtual void						CBFrameTaskSetFree(SImgProcTask*);
	virtual void						CBFrameTaskSetUsed(SImgProcTask*);
	virtual int 						CBFrameError(SImgProcTask* pTask, long w, const char* s);
	virtual int 						CBFrameComplete(SImgProcTask* pTask, long w, long l);
	virtual void						CBFrame(char* sCameraGUID, cv::Mat& oFrame, long lFrameCount, long lFrameTotalCount);
public://图像获取回调
	static int  						EAOSoftCBFrameTaskGetUsed(void* pSender, char* sDevGUID, SImgProcTask** pTask)/* 取需要处理的任务 */
	{if (pSender != NULL)return ((GMRCDevODFire*)pSender)->CBFrameTaskGetUsed(sDevGUID, pTask); return 1;}
	static int  						EAOSoftCBFrameTaskSetFree(void* pSender, char* sDevGUID, SImgProcTask*  pTask)/* 处理完成后给回收单位 */
	{if (pSender != NULL)return ((GMRCDevODFire*)pSender)->CBFrameTaskSetFree(sDevGUID, pTask);return 1;}
	int CBFrameTaskGetUsed(char* sDevGUID, SImgProcTask** pTask);
	int CBFrameTaskSetFree(char* sDevGUID, SImgProcTask*  pTask);
public://图像处理回调
	static void EAOSoftCBFrameTaskProcSave(void* pSender, char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget)
	{if (pSender != NULL)((GMRCDevODFire*)pSender)->CBFrameTaskProcSave(sDevGUID, pTask, oFrame, nTargetCount, pTarget);}
	static void EAOSoftCBFrameTaskProcInfo(void* pSender, char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, char* strInfo)
	{if (pSender != NULL)((GMRCDevODFire*)pSender)->CBFrameTaskProcInfo(sDevGUID, pTask, oFrame, strInfo); }
	static void EAOSoftCBFrameTaskProcODResult(void* pSender, char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, int iOK, int nTargetCount, GMODVTarget* pTarget, char* strInfo, char* sImageMarkFileName, char* strImageOriginalFileName)
	{if (pSender != NULL)((GMRCDevODFire*)pSender)->CBFrameTaskProcODResult(sDevGUID, pTask,oFrame, iOK, nTargetCount, pTarget, strInfo, sImageMarkFileName, strImageOriginalFileName); }

	void CBFrameTaskProcODResult(char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, int iOK, int nTargetCount, GMODVTarget* pTarget, char* strInfo, char* sImageMarkFileName, char* strImageOriginalFileName);
	void CBFrameTaskProcSave(char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget);
	void CBFrameTaskProcInfo(char* sDevGUID, SImgProcTask* pTask, cv::Mat& oFrame, char* strInfo);
};
#endif // !__EAOSOFT_JETLEEX_DEVICE_ODM_FIRE_20250915_182478_HXX__

