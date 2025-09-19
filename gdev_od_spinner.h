#ifndef __EAOSOFT_JETLEEX_OBJECT_DETECT_SPINNER_20210306_090878_HXX__
#define __EAOSOFT_JETLEEX_OBJECT_DETECT_SPINNER_20210306_090878_HXX__
//=============================================================================================
#ifdef __USED_PYTHON_MODEL__
#include "gmrc_py_model.h"
#endif
#include "gbase_object_store.h"
#include "gmrc_od_base.h"
#ifdef USED_LIB_TORCH
#include "gmrc_lib_torch.h"
#endif
#ifdef USED_ORT_YOLOV5
#include "gmrc_ort_part_yolov5.h"
#include "gmrc_yolov58_detx.h"

#endif
#include "gbase_stocker.h"
#include "gmrc_base_def.h"
#ifdef USED_MOVE_DETECT
#include "gmrc_md_video.h"
#endif
#ifdef USED_OD_HUMAN_FALL
#include "gdev_od_human_fall.h"
#endif
#ifdef __USED_OMRON_PLC__
#include "gdev_omron_plc.h"
#endif
#include "gbase_ini.h"
#ifdef _USED_NET_CLIENT_
	#include "gdev_net_client.h"
#endif
#ifdef USED_LUA_SCRIPT
#include "GEAOScript.h"
#pragma comment(lib,"MRCScript.lib")
#endif
#ifdef USED_OPEN_VINO
#include "GMODVisionMgr.h"
#endif
#ifdef USED_OD_HTTP
#include "gmrc_od_xhttp_curl.h"
#endif
#ifdef USED_RKNN
#include "gmrc_yolov5_rknn.h"
#endif
//=============================================================================================
#define EAO_OCR_MODEL_ONNX					0x01
#define EAO_OCR_MODEL_PADDLE				0x02
#define EAO_OCR_MODEL_DU_ONNX				0x04
//=============================================================================================

#define EODA_IDLE							0x00/* 空闲状态 */
#define EODA_PACK							0x01/* 打包中 */
#define EODA_WAIT							0x02/* 请求发出等待回应 */
#define EODA_PROC							0x03/* 请求回应处理中 */
//0->1->2->3->0
#define MAX_IMG_PROC_TASK_COUT				1024
#define MAX_USER_MARK_COUNT					20
//============================================================================================
#define MAX_EXCLUDE_PLC_SITE				256
#define OD_SENSITIVE_REGIONS_FILE_NAME		"ODUserSensitiveRegions.txt"
//============================================================================================
#define EODM_NG_PROC_LOCAL					0x01//本地处理
#define EODM_NG_PROC_REMOTE					0x02//远程处理
#define EODM_NG_PROC_REPRAT_NO				0x04//重复不处理
//============================================================================================
#ifdef EAOM_UBUNTU_PROC						/* 这个是在ubuntu下处理 */
#include "gmrc_dev_staface.h"
#include "gmrc_ocr_onnx.h"
#endif
//============================================================================================
#ifdef USED_MODNBUS
class GDevAmxCtrl;
#endif

class GMRCODCtrlCenter;
//============================================================================================
#define EOD_PROC_MODEL_YOLOV58DEX	9981	/* YoloV5.8.0 Detect */
#define OD_PROC_MODEL_ORT_YOLOV5	9999	/* 用OnnxRuntime 模型处理 */
#define OD_PROC_MODEL_PY_YOLOV5		9998	/* 用Python脚本处理模型 */
#define OD_PROC_MODEL_OPENVINO		9997	/* 用OpenVINO处理结果 */
#define OD_PROC_MODEL_USERCTRL		9000	/* 用户自己定义 */
#define OD_PROC_MODEL_MODETECT		8999	/* 移动侦测 */
#define OD_PROC_MODEL_HUMANFALL		8998	/* 人员摔倒 */
#define OD_PROC_MODEL_X86_STFACE	8997	/* seat face in x86 */
#define OD_PROC_MODEL_X86_FASTOCR	8996	/* paddle fast OCR */
#define OD_PROC_MODEL_X86_ONNX_OCR	8995	/* OCR ONNX */
#define OD_PROC_MODEL_RKNN_YOLOV5	7999	/* RKNN_YOLOV5 */
#define OD_PROC_MODEL_RKNN_STFACE	7998	/* RK3588 seat face  */
//============================================================================================
typedef int(*EAOSoftCBFrameTaskProcBefore)(void* pSender, SImgProcTask* pTask, cv::Mat& oFrame);
typedef int(*EAOSoftCBFrameTaskProcAfter) (void* pSender, SImgProcTask* pTask, cv::Mat& oFrame,int nTargetCount, GMODVTarget* pTarget);
typedef void(*EAOSoftCBFrameTaskProcInfo) (void* pSender, SImgProcTask* pTask, cv::Mat& oFrame,char* strInfo);
typedef void(*EAOSoftCBFrameTaskProcSave) (void* pSender, SImgProcTask* pTask, cv::Mat& oFrame, int nTargetCount, GMODVTarget* pTarget);
//============================================================================================
class GMRCODSpinner : public GMRCStocker
{
public:
	GMRCODSpinner() noexcept;
	virtual ~GMRCODSpinner();
public:
	int								OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime);
	void  							OnUninitialize();
	virtual int						DevInit(GBaseIni& oConfig);
	virtual int						DevStart();
	virtual void					DevStop();
	int								GetImageSaveOK();
	int								GetImageSaveNG();
	int								SetImageSaveOK(int nSave = 1);
	int								SetImageSaveNG(int nSave = 1);
	char*                           GetSaveNGImagePath() { return m_strSaveNGImagePath; };
	char*                           GetSaveOKImagePath() { return m_strSaveOKImagePath; };
	char*                           GetSaveNGImageFullPath(char* sFileName, int nIncludeFileName = 1, int nMakeDir = 0);
	char*                           GetSaveOKImageFullPath(char* sFileName, int nIncludeFileName = 1, int nMakeDir = 0);
	int								GetSaveImageName(char* sOutFileName, int nOutFileNameSize);
	float							GetUserConfThres();
	float							SetUserConfThres(float dblUserConfThres, int nModify = 0/*-1减少，1增加，0修改 */);
	int								SetUserWorkingStatus(int n);
	int								GetUserWorkingStatus();
	int								GetMethodProcNG();
	int								SetMethodProcNG(int n);
	int								IsThreadProc();//是否为线程处理
	//void							GetODCount(XODCamera& a, XODCamera &b) {};
	int								GetFrameAsynchronousProc();
	int								SetFrameAsynchronousProc(int n);
	int								GetJudgeTaskProcTargetMethod();
	int								SetJudgeTaskProcTargetMethod(int n);
	int								GetImageMarkLineWidth() { return m_nImageMarkLineWidth; };
	int								SetImageMarkLineWidth(int n) { m_nImageMarkLineWidth = n; return m_nImageMarkLineWidth; };
	char*							GetUserTargetInfo(){return m_strUserTargetInfo;}
	char*							GetODRImagePath() {return m_strODRImagePath;}
public:
	void							SetCBFrameTaskProc(void* pSender,EAOSoftCBFrameTaskProcBefore fna, EAOSoftCBFrameTaskProcAfter fnb, EAOSoftCBFrameTaskProcInfo fnc, EAOSoftCBFrameTaskProcSave fnd);
public:
	GMODVTarget*					GetTaskProcTarget(int nIndex);
	int								SetTaskProcTarget(int nIndex, GMODVTarget* pTarget);
	int								SetTaskProcTarget(int nIndex,int nDataIndex,char* sCaption, float fProb);
	int								GetTaskProcTargetCount();
	int								SetTaskProcTargetCount(int nCount);
	int								MakeTaskProcTarget(int nTargetCount, GMODVTarget* pTarget,char* sOutText,int nsOutTextSize);
#ifdef USED_LUA_SCRIPT
	void							InitScriptBaseData(GEAOScript* pScript, int nMaxClassIndex=256);
	int								MakeTaskProcTarget(int nTargetCount, GMODVTarget* pTarget, GEAOScript* pScript);
#endif
public:
    virtual int 					OnProcesserCenter();
	virtual int 					OnProcesserCenter(GBaseObjectStore<SImgProcTask>& oTaskX);
	virtual int						ODLoop();/* 是否无线循环下去 */
	int								GetODClassCount();
	char*							GetODClassName(int nClassIndex);
#ifdef _USED_NET_CLIENT_
	GMRCNetClient*					m_pNetClient;
	double							m_dblSystemStatusTimeAnchor;/*  */
	double							m_dblSystemStatusTimeCount;/* 用户要求跳几毫秒以后读取系统信息 */
#endif
private:
    void                            OnSaveNGImage(cv::Mat& oFrame,int nTargetCount,GMODVTarget* pTarget, SImgProcTask* pTask=NULL);
    void                            OnSaveOKImage( cv::Mat& oFrame,int nTargetCount,GMODVTarget* pTarget,SImgProcTask* pTask=NULL);
	void                            OnSaveODImage(cv::Mat& oFrame, int nTargetCount,int nOK, GMODVTarget* pTarget, SImgProcTask* pTask = NULL);
	void							OnSaveOCRImage(SImgProcTask* pTask,cv::Mat& oFrame,char* sImage,char* sImagePath,char* sOutText=NULL);
#ifdef __USED_PYTHON_MODEL__ /* Python调用必须在主进程中，待验证 */
#endif
public:
#ifdef USED_LUA_SCRIPT
GEAOScript*								m_pLuaRunner;
#endif
public:
    void                            OnTaskProc(SImgProcTask* pTask);
    //$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
    void							OnPreImageProsess(char* sTitle,char* sImgFileName);
public:
#ifdef 	 	USED_MOVE_DETECT
	GMRCMotionDetection*			m_pMDetecter;
#endif
	GMRCODCtrlCenter*				m_pCCTV;
#ifdef 	 USED_OD_HUMAN_FALL
	GDevODHumanFall*				m_pHumanFall;
#endif
#ifdef 	 USED_OD_HTTP
	 GMRCHttpOD						m_oHttpOD;
#endif
#ifdef __USED_PYTHON_MODEL__
     GMRCPythonModel                m_oPYModel;
#endif
#ifdef USED_LIB_TORCH
     GMRCLibtorch					m_oLibtorch;
#endif
#ifdef _WINDOWS
	 HWND							m_hMainWnd;
#endif
#ifdef USED_ORT_YOLOV5
	 GOrtYoloV58DetX*				m_pYolov58DetX;
	 GPartOrtYolov5					m_oPartOrtYolov5;
#endif
#ifdef USED_RKNN
	 GMRCYolov5Rknn					m_oRKNNYoloV5;
#endif
#ifdef USED_OPEN_VINO
	 GMODVisionUnit					m_oODUnit;
	 GMODVisionUnit*				m_pODText;//启动文字识别
#endif
#ifdef EAOM_UBUNTU_PROC	
	 int							m_nFastOCRText2Json;/* 以JSON格式存储 */
#endif
#ifdef USED_MODNBUS
	 GDevAmxCtrl*					m_pAMSModbusClient;
#endif
public:
#ifdef __USED_OMRON_PLC__
    GDevOmroPLC*                    m_pGDevOmroPLC;
#endif
    int															m_nPLCDevID;
    int															m_nPLCDevBlock;
    int															m_nUsedLibtorch;
	int															m_nExcludeIndex;
private:
	int									m_nTotalOKCount;
	int									m_nTotalNGCount;
	int									m_nMethodProcNG;/* NG处理方法 */
	int									m_nTotalFrameCount;
public:
	int									ODFrameSkip();/* 是否需要调帧检测,<=0表示没有 */
	//int								OnUserFrameSkip();/* 用户要求跳几帧处理>=0表示需要继续跳帧 */
	//int								OnUserFrameSkipTime();/* 用户要求跳多长时间后再处理 */
	//int								ODNGUserFrameSkipTime();/* NG之后是否跳到时间了,>=0表示没有到 */
    char							m_strSaveImageExt[20];
	char							m_strSaveImagePrefix[20];
private:
	int								m_nODUserFrameSkipAnchor;/*  */
	int								m_nODUserFrameSkipCount;/* 用户要求跳几帧处理 */
	double							m_dblODUserFrameSkipTimeAnchor;/*  */
	double							m_dblODUserFrameSkipTimeCount;/* 用户要求跳几毫秒以后处理 */
	double							m_dblNGUserFrameSkipTimeAnchor;
	double							m_dblNGUserFrameSkipTimeCount;/* NG之后毫秒内不再做检测识别 */
private:
	EAOSoftCBFrameTaskProcAfter		m_fnEAOSoftCBFrameTaskProcAfter;
	EAOSoftCBFrameTaskProcBefore	m_fnEAOSoftCBFrameTaskProcBefore;
	EAOSoftCBFrameTaskProcInfo		m_fnEAOSoftCBFrameTaskProcInfo;
	EAOSoftCBFrameTaskProcSave		m_fnEAOSoftCBFrameTaskProcSave;
	void*							m_pEAOSoftCBFrameTaskProcSender;
private:
	char							m_strUserTargetInfo[16384];
    char                            m_strSaveNGImagePath[200];
    char                            m_strSaveOKImagePath[200];
	char							m_strODRImagePath[400];
	int															m_nImageMarkTarget;/* 是否标记找到的目标 */
	int															m_nImageMarkSaveOriginal;/* 是否保留原始图像 */
	int															m_nImageMarkLineWidth;/* 标记线宽 */
	int															m_nImageMarkLineColor;/* 标记线颜色 */
	int															m_nImageNGShow;/* 显示NG图像 */
private:
	int																m_nSaveOKImage;/* 保存OK图片 */
	int																m_nSaveNGImage;/* 保存NG图片 */
	int																m_nUserWorkingStatus;/* 工作状态 */
	int																m_nOKImageUploadConsol;/* OK图像是否上传到控制中心 */
private:
		int															m_oExcludePLC[MAX_EXCLUDE_PLC_SITE];	
		int															m_nExcludePLCCount;		
		int															OnReadExcludePLC(char* sText);
		int															OnCheckExcludePLC(int nPLCDevID,int nPLCDevBlock);
private:/* 用户关心的类别，2023-09-19 */
	int																m_oUserRealFindClass[MAX_EXCLUDE_PLC_SITE];
	int																m_oUserRealFindClassCount;/* -1表示找到所有 */
	int																ODUserRealFindClass(int nTargetCount, GMODVTarget* pTarget);
public:
	int																OnReadRealFindClass(char* sText);
	int																IsReadRealFindClass(int nClass);
private:
	GMODVTarget*													m_pTaskProcTarget;
	int																m_nTaskProcTargetCount;
	/* 异步处理数据帧，意思是：数据处理一帧就退出等待其它线程要求再处理一帧Create by jetleex 2023-02-14 */
	int																m_nFrameAsynchronousProc;
	/* 判断结果的方法，0-找到即为NG，1-找到则为OK Create by jetleex 2023-08-05  */
	int																m_nJudgeTaskProcTargetMethod;
	/* 单独存储目标分割图像 Create by jetleex 2023-08-19 */
	int																m_nSaveCropImageOffsetX;
	int																m_nSaveCropImageOffsetY;
	int																m_nSaveODTextDescribe;/* 是否保存结果文字描述 */


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@4
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
private:/* 目标在敏感区域 Create by jetleex 2022-11-10 */
	std::vector<cv::Rect>											m_oUserSensitiveRegions;/* 用户敏感区域 */
	int																m_nODUserSensitiveRegions;/* 是否对敏感区域检测 */
	int																m_nODUserSensitiveRegionsDraw;/* 是否对敏感区域画出来 */
	int																m_nODUserSensitiveRegionClass[MAX_EXCLUDE_PLC_SITE];/* 敏感区域类别 */
	int																m_nODUserSensitiveRegionClassCount;/* 敏感区域类别个数 */
	int																OnReadODUserSensitiveRegionClass(char* sText);/* 读取敏感区域类别 */
	int																IsODUserSensitiveRegionClass(int nClass);/* 是否为敏感区域的敏感类别 */
	int																ODUserSensitiveRegions(cv::Mat& oFrame,int nTargetCount, GMODVTarget* pTarget);
public:
	static int														OnUserText2Region(char* sText, cv::Rect& oRect);
	static int														OnUserRegionLoad(std::vector<cv::Rect>& oRegions, char* sFileName);
	static int														OnUserRegionSave(std::vector<cv::Rect>& oRegions, char* sFileName);
	int																SetODUserSensitiveRegions(int nRequestOD);/* 设置是否检测 */
	int																GetODUserSensitiveRegions();
	int																RefreshODUserSensitiveRegions();/* 刷新内存中的数值 */
	int																GetUserSensitiveRegions(std::vector<cv::Rect>& oRegions);
	int																SetUserSensitiveRegions(std::vector<cv::Rect>& oRegions);
	#ifdef _WINDOWS
	int																GetUserSensitiveRegions(std::vector<CRect>& oRegions);
	int																SetUserSensitiveRegions(std::vector<CRect>& oRegions);
	#endif
#ifdef EAOM_UBUNTU_PROC	
private:
	GEAOSoftOCR::GOCROnnx											m_xTextONNX;
	GMRCSeetaFace													m_oSeetaFace;
#endif
private://为推理图像自做一个过滤Create BY jetleex 2023-12-22
	double															m_dblBrightnessMin;
	double															m_dblBrightnessMax;
	double															m_dblDefinitionBrennerMin;/* 最低清晰度 */
};
#endif // __EAOSOFT_JETLEEX_OBJECT_DETECT_SPINNER_20210306_090878_HXX__
