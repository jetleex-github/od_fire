#ifndef __EAOSOFT_JETLEEX_DEVICE_BASE_CAMERA_20200418_185378_HXX__
#define __EAOSOFT_JETLEEX_DEVICE_BASE_CAMERA_20200418_185378_HXX__

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui_c.h>
#include "gbase_stocker.h"
#include "gmrc_od_base.h"

#ifdef _WINDOWS
#include "stdafx.h"
#endif
#ifdef _USED_QT_
#include <QImage>
#include <QLabel>
#include <QString>
#include <QTimer>
class MainWindow;
#endif
//==============================================================
//==============================================================
#define EAO_ODV_ERROR_FINISH			0xFFff/* 退出 */
#define EAO_ODV_ERROR_RESTART			0x00ff/* 重启 */
#define EAO_ODV_ERROR_REMIND			0x000f/* 重头再来 */
//==============================================================
#define EAO_TRG_CAM_MODBUS				9999
#define EAO_TRG_CAM_SOFTWARE			7
#define EAO_TRG_CAM_HARDWARE			2
#define EAO_TRG_CAM_TIMER				8888
//==============================================================
#define EAO_CAMERA_BASE					0x00/* 基础相机 */
#define EAO_CAMERA_HAIKANG				0x01/* 海康相机 */
#define EAO_CAMERA_MAIDWEI				0x02/* 麦德卫视相机 */
//==============================================================
#define EAO_CAMERA_STATUS_CLOSE			0/* 关闭中 */
#define EAO_CAMERA_STATUS_CONNECTING	1/* 链接中 */
#define EAO_CAMERA_STATUS_IDEL			2/* 空闲中 */
#define EAO_CAMERA_STATUS_WORKING		3/* 工作中 */
//==============================================================
//==============================================================
typedef void (*EAOSoftCBFrameTaskCreate)(void* pSender,char* sCameraGUID,  SImgProcTask**);
typedef void (*EAOSoftCBFrameTaskSetFree)(void* pSender, SImgProcTask* pTask);
typedef void (*EAOSoftCBFrameTaskSetUsed)(void* pSender, SImgProcTask* pTask);
typedef int  (*EAOSoftCBFrameTaskComplete)(void* pSender, SImgProcTask* pTask,  long lFrameCount,  long lTotalFrameCount);
typedef int  (*EAOSoftCBFrameTaskError)(void* pSender, SImgProcTask* pTask,  long lErrorCode,  const char* sErrorText);
typedef void (*EAOSoftCBFrame)(void* pSender, char* sCameraGUID, cv::Mat& oFrame, long lFrameCount, long lFrameTotalCount);
//==============================================================
/* 
相机触发模式：
9999、由Modbus信号触发拍照，然后做识别处理。

7、由相机软触发拍照.
2、由相机硬触发拍照 
 */
class GMRCBaseCameraDev : public GMRCStocker
{
public:
        GMRCBaseCameraDev();
        ~GMRCBaseCameraDev();
		
public:
	virtual int						OnInitialize(char* sCaption,char* sDevGUID,int nScoutTime/* 毫秒 */);
	virtual void  					OnUninitialize();
	virtual int						DevInit(std::string strVideoFileName,std::string strVideoPath);
	virtual int						DevStart();
	virtual void					DevStop();	
	virtual int						MakeCBFrameTask(SImgProcTask* pTask,cv::Mat& xFrame,char* sInfo=NULL,int nDataIndex=0,int nTryCount=0);
	virtual int						MakeCBFrameTask(SImgProcTask* pTask, IplImage* xFrame, char* sInfo = NULL, int nDataIndex = 0, int nTryCount = 0);
	virtual int						MakeCBFrameTask(SImgProcTask* pTask, std::string strImageName, char* sInfo = NULL, int nDataIndex = 0, int nTryCount = 0);
	virtual long					GetFrameCount() { return m_lFrameCount; };
	virtual long					GetFrameTotalCount() { return m_lTotalFrameCount; };
public:
	virtual double					GetFrameLastSnapTimeSpan();//距离最后一次获得正常数据帧的时间差,单位毫秒
	virtual double					LastFrameSnapTime();
	virtual bool					IsDeviceSnapTimeout() ;
	virtual bool					IsVideoPlayComplete() { return 0; };
	virtual bool					IsDeviceConnected() { return false; };
	double							GetDeviceSnapTimeout() { return m_dblDeviceSnapTimeout; };
public:/* 数据帧之后回调 */
	virtual SImgProcTask*			OnCBFrameTaskCreate(SImgProcTask**);/*  */
	virtual void					OnCBFrameTaskSetFree(SImgProcTask*);/* 回收 */
	virtual void					OnCBFrameTaskSetUsed(SImgProcTask*);/* 收获 */
	virtual int 					OnCBFrameTaskComplete(SImgProcTask*, long, long);/* 结束 */
	virtual int 					OnCBFrameTaskError(SImgProcTask*, long, const char*);/* 错误了 */
	virtual void					OnCBFrameTask(cv::Mat& oFrame);/* 图像 */
	void							SetCBFrameTaskCreate(void* pSender, EAOSoftCBFrameTaskCreate pfn) { m_pCallbackSender= pSender; m_fnEAOSoftCBFrameTaskCreate = pfn; };
	void							SetCBFrameTaskSetFree(void* pSender, EAOSoftCBFrameTaskSetFree pfn) { m_pCallbackSender = pSender; m_fnEAOSoftCBFrameTaskSetFree = pfn; };
	void							SetCBFrameTaskSetUsed(void* pSender, EAOSoftCBFrameTaskSetUsed pfn) { m_pCallbackSender = pSender; m_fnEAOSoftCBFrameTaskSetUsed = pfn; };
	void							SetCBFrameTaskComplete(void* pSender, EAOSoftCBFrameTaskComplete pfn) { m_pCallbackSender = pSender; m_fnEAOSoftCBFrameTaskComplete = pfn; };
	void							SetCBFrameTaskError(void* pSender, EAOSoftCBFrameTaskError pfn) { m_pCallbackSender = pSender; m_fnEAOSoftCBFrameTaskError = pfn; };
	void							SetCBFrame(void* pSender, EAOSoftCBFrame pfn) { m_pCallbackSender = pSender; m_fnEAOSoftCBFrame = pfn; };
protected:
	EAOSoftCBFrameTaskComplete		m_fnEAOSoftCBFrameTaskComplete;
	EAOSoftCBFrameTaskSetUsed		m_fnEAOSoftCBFrameTaskSetUsed;
	EAOSoftCBFrameTaskSetFree		m_fnEAOSoftCBFrameTaskSetFree;
	EAOSoftCBFrameTaskCreate		m_fnEAOSoftCBFrameTaskCreate;
	EAOSoftCBFrameTaskError			m_fnEAOSoftCBFrameTaskError;
	EAOSoftCBFrame					m_fnEAOSoftCBFrame;
	void*							m_pCallbackSender;
public:/* camera control xxx */
    virtual int                     OnSoftTriggerSnap(){return 0;};/* 软触发一次（接口仅在已选择的触发源为软件触发时有效） */
    virtual void                    SetSnapTriggerMode(int nTriggerMod){m_nCameraTriggerMod=nTriggerMod;};
    virtual int                     GetSnapTriggerMode(){return m_nCameraTriggerMod;};
	virtual double					GetExposureTime() { return m_dblExposureTime; };
	virtual void					SetExposureTime(double dblTime) { m_dblExposureTime = dblTime; };
	virtual double					GetUserAnalogGain() { return m_iUserAnalogGain; }
	virtual void					SetUserAnalogGain(double dblGain) { m_iUserAnalogGain = dblGain; };
	virtual double					GetUserGamma() { return m_dblGamma; }
	virtual void					SetUserGamma(double dblGain) { m_dblGamma = dblGain; };

    virtual void                    OnDeviceCheckResult(int nOK);/*  */
    virtual void                    SetCheckResultLineOut(int nLine){m_nCameraLineOut=nLine;};
    virtual int                     GetCheckResultLineOut(){return m_nCameraLineOut;};
	virtual int                     ODImageCreate(char* sImgFileName, SImgProcTask* pTask);
	virtual void                    SetLineTriggerDelay(double dblTime) { m_dblCameraLineTriggerDelay= dblTime; };
	virtual double                  GetLineTriggerDelay() { return m_dblCameraLineTriggerDelay; };
public:
    int                             m_nCameraTriggerMod;/* 相机触发模式 */
	int								m_nCameraIndex;
	int                             m_nCameraLineOut;
	int								m_nCameraSite;
	int								m_nCameraBlock;
public:
    virtual void                    OnConfigLoad(std::string,std::string strSectionName="Camera" );
    virtual void                    OnConfigSave(std::string, std::string strSectionName = "Camera");
	char*							GetUserIPAddress() { return m_strUserIPAddress; };
	char*							GetUserDefinedName() { return m_strUserDefinedName; };
	char*							GetUserSerialNumber() { return m_strUserSerialNumber; };
	int								GetDeviceStatus();
	void							SetDeviceStatus(int nDeviceStatus);
private:
    void							OnPreImageProcThreshold(cv::Mat& oUserFrame);
    int								OnPreMat2Image(cv::Mat& oUserFrame,IplImage** dst);
public:
    void							OnFrameCreate(cv::Mat& oFrame,int nWidth,int nHeight,int nDepth,unsigned char* sData);
    int								OnFrameFetch(cv::Mat& oImg);
    void							OnFrameContinue(bool bContinue=true);
    void							OnFrameShow(std::string sWinName,cv::Mat& oFrame,int nWinFlag=0);
    virtual int						OnFrameSnap(cv::Mat& oFrame,std::string sImg);
    virtual cv::Mat					OnFrameRead(int nPreProcess=1);
	virtual SImgProcTask*			OnFrameReadCreateTask(int nPreProcess = 1);
    cv::Mat							OnPreImageProcess(cv::Mat& oUserFrame);
#ifdef _USED_QT_
    QLabel*							m_pVideoWnd;
    MainWindow*						m_pMainWindow;
	void							OnDrawText2Image(QPixmap& pixmap,char* sText);
#endif
#ifdef _WINDOWS
		HWND									m_hWndVideo;
#endif
        cv::Mat                     OnEAOSoftImageResize(cv::Mat& oimg, int nWidth, int nHeight);
        void                        OnDrawImage2Window(cv::Mat* pFrame);
        void						OnDevSetStatus(int nOK);
protected:
    std::mutex						m_oMutexFrameFetch;
    bool							m_bVideoSuspend;
    bool							isSuspend();
protected:
	virtual int 					OnProcesserCenter();
public:
        cv::Mat 							m_oFrame;
        long								m_lFrameCount;
		int									m_nLastFrameObjectDetectOK;/* 最后一帧是否为OK */
		long								m_lODCountFrame;/* OD->OK */
		long								m_lODCountFrameTotal;
public:/* 图像质量评估，清晰度 Create by jetleex 2023-12-06,给定时间间隔做出给定检测时间，超过规定异常帧数则为异常  */
		//=========================================================================================================
		virtual bool						ODDefinitionExcepEvaluate(cv::Mat& oUserFrame);/* 返回true表示异常 */
		double								m_dblFrameODDefinition;/* 检测结果 */
		long								m_lTimeoutODDefinition;/* 检测清晰度时间间隔,单位毫秒，小于等于0则不检测 */
		long								m_lTimeoutODDefinitionUser;/* 检测时间长度 */
		long								m_lTimeoutODDefinitionAnchorStart;/* 检测清晰度时间间隔，小于等于0则不检测 */
		long								m_lTimeoutODDefinitionAnchorFinish;/* 检测清晰度时间间隔，小于等于0则不检测 */
		double								m_dblLastFrameDefinition;	/* 帧清晰度->GetDefinitionBrenner */
		double								m_dblUserFrameDefinitionMin;/* 低于该数值则表示异常,低于85 */
		int									m_nUserFrameDefinitionCount;/* 连续低于该异常数值则个数 */
		int									m_nUserFrameDefinitionCountMin;/* 用户要求高数该数值则需要做清晰度异常处理 */
		double								m_dblCameraLineTriggerDelay = 0;
public:
		//============================================================================================================
		double								m_dblFrameODBrightness;
		long								m_lTimeoutODBrightness;
		long								m_lTimeoutODBrightnessAnchor;
public:/* 增加视频基础处理能力 */
	int										m_nImagePretreatment;/* 图像预处理开关 */
		int									m_nImgFlipCode;/* -1,0,1 */
		int 								m_nImgContrastValue; /* 对比度值 */
		int 								m_nImgBrightValue;  /* 亮度值 */
		int									m_nImgMarginsLeft;
		int									m_nImgMarginsWidth;
		int									m_nImgMarginsTop;
		int									m_nImgMarginsHeight;
		int									m_nImgBitwiseNot;/* 反色 */

        int                                 m_nImgThresholdMethod;/* 灰度处理方法 */
        int                                 m_nImgThresholdType;/* 阀值类型 */
        int                                 m_nThresholdBlockSize;
        int                                 m_nThresholdAdaptiveMethod;
        double                              m_dblThresholdValueMin;
        double                              m_dblThresholdValueMax;


		double								m_dblImgZoom;
		int									m_nImgXRotate;
        int									m_nOrinalShowImage;
        int									m_nCameraDeviceStatus;


        int									m_nDilateElementSize;/* 膨胀操作 */
        int									m_nDilateIterations;/* 膨胀操作的次数，默认为一次 */
        int									m_nErodeElementSize;
        int									m_nErodeIterations;/* ：腐蚀操作的次数，默认为一次 */
		/* Create By jetleex 2023-12-10保留最后数据帧，0-不保留，-1-保留所有帧，1-保留主帧 */
		int									m_nReserveLastFrame;/*  */
protected:
        double                              m_dblLastTimeSnap;/* 最后拍照的时间戳[毫秒] */
		double								m_dblDeviceSnapTimeout;
		int									m_nWaitFrameScoutTime;/* 是否等候帧间时间差 */
public:
		cv::VideoCapture 			m_oCapture;			
		std::string					m_strVideoImage;
		std::string					m_strCameraIndex;
        std::string					m_strVideoFileName;
		std::string					m_strUserName;
		std::string					m_strPassword;
		long						m_lTotalFrameCount;	
		int							m_nVideoSourceFromFile;	
        int                         m_nDevStatus;
        int                         m_nDeviceSortVal;
        double                      m_dblExposureTime;/* 用户设置曝光时间 */
        double                      m_iUserAnalogGain;/* 用户设置增益 */
        int							m_iBalanceRatioRed;/* 设置的白平衡 红 */
        int							m_iBalanceRatioGreen;/* 设置的白平衡 红 */
        int							m_iBalanceRatioBlue;/* 设置的白平衡 红 */
        double						m_dblGamma;
        int                         m_iAeState;/* 自动模式还是手动模式【0】 */
        int							m_iUserImageResolution;/* 用户设置预设分辨率 */
        char						m_strParameterFileName[320];
        char                        m_strFrameShowName[40];
		int							m_nReadFrameDataTimeout;/* 从相机里取数据需要消耗的时间 */
		float						m_fUserFrameRate;/* 用户要求征率 */
public:
	char							m_strUserDataInfo[400];  /* 用户数据 */
	bool							ODDefinition(cv::Mat& oFrame);/* 做清晰度检测,true表示异常。 */
	//=========================================================================================================
	double							m_dblLastFrameBrightness;/* 帧亮度 */
	double							m_dblLastFrameDateTime;  /* 最后检测时间 */

public:/* 用户设置 */
	char							m_strConfigUserAppName[200];
	char							m_strConfigUserFileName[200];
	char							m_strUserDefinedName[200]; /* 相机中用户设置的名称 */
	char							m_strUserIPAddress[200];   /* 用户要求的IP地址 */
	char							m_strUserSerialNumber[200];/* 用户要求的相机序列号 */
	int								m_nMinFrameInterval;       /* 最小取图像间隔【毫秒】 */
	int								m_nUserFrameWidth;
	int								m_nUserFrameHeight;
	int								m_nFrameWidth;
	int								m_nFrameHeight;
	float							m_dblUserFrameRate; /* 视频帧率 */
	char							m_strFourCC[8];/* 用户设置的颜色空间或者压缩 */
public:
        static void                 MaxEntropy(IplImage *src, IplImage *dst);
        static int                  BasicGlobalThreshold(int*pg, int start, int end);
        static int                  otsu2(IplImage *image);
        static int                  DetectThreshold(IplImage*img, int nMaxIter, int& iDiffRec);
		static int                  cvMat2Image(cv::Mat& xMat, IplImage** dst);
		static int                  cvImageClone(IplImage* src, IplImage** dst);
		static cv::Mat				NormalImgROI(cv::Mat& xFrame, cv::Rect  oRC);
		static void					EAOSoftThresholdIntegral(cv::Mat inputMat, cv::Mat& outputMat);
#ifdef _WINDOWS
		static std::vector<std::string>		EAOSoftListCameraDevices();
		static int  						EAOSofthWnd2Mat(HWND hWnd, cv::Mat& oImg);/* opencv读取电脑桌面实时屏幕画面 */
#endif
		static int					OnMRDImageEqual(IplImage** dst, int nWidth, int nHeight, int nDepth, int nChannels, int nCreateImage);
		static int					OnMRDImageEqual(IplImage* src, IplImage** dst, int nCloneSrc = 0);//比较2个图像是否相等
public:/* OpenCV ->cv::cvtColor不断的产生内存泄漏  Create by jetleex 2023-09-30   */
	static void						odvEAOSoftcvtColor(cv::Mat&  src, cv::Mat&  dst, int code, int dstCn = 0);
	static int						CloneCBFrameTask(SImgProcTask* pTask, SImgProcTask* dst);
};
#endif// __EAOSOFT_JETLEEX_DEVICE_BASE_CAMERA_20200418_185378_HXX__


