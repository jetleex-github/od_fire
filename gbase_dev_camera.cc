#include "stdafx.h"

#include "gbase_dev_camera.h"
#include "gbase_img_enhancement.h"
#include <iostream>
// ================================================================
#include "gbase_log.h"
#include "gbase_ini.h"
extern GMRCSystemLog		m_oLog;
#ifdef _USED_QT_
#include <QApplication>
#include "mainwindow.h"
#include <QPainter>
#include <QPen>
#include <QBrush>
#endif
// ================================================================
/*https://www.stubbornhuang.com/1603/
// 将opencv的mat转为Gdiplus的Bitmap
cv::Mat cameraFrame_copy_new;
cv::cvtColor(cameraFrame_copy, cameraFrame_copy_new, CV_BGR2BGRA);
Gdiplus::Bitmap bitmap(cameraFrame_copy_new.cols, cameraFrame_copy_new.rows, cameraFrame_copy_new.step1(), PixelFormat32bppRGB, cameraFrame_copy_new.data);
*/
// ================================================================
GMRCBaseCameraDev::GMRCBaseCameraDev()
{
#ifdef _USED_QT_
    m_pVideoWnd = NULL;
    m_pMainWindow = NULL;
#endif
		m_nImgFlipCode = 9999;/* -1,0,1  */
		m_nImgContrastValue=1; /* 对比度值 */
		m_nImgBrightValue=0;  /* 亮度值 */
		m_nImgMarginsLeft=-1;
		m_nImgMarginsWidth=-1;
		m_nImgMarginsTop=-1;
		m_nImgMarginsHeight=-1;
		m_dblImgZoom=1;
		m_lTotalFrameCount = 0;
		m_nVideoSourceFromFile = 0;
		m_nCameraDeviceStatus = 0x7FffFFff;
		m_nImgXRotate = 0;
        m_nOrinalShowImage = 1;
		m_fUserFrameRate = -1;
        m_dblExposureTime=-100000;
        m_iUserAnalogGain = -8;
        m_iAeState=0;
        m_iBalanceRatioBlue=0;
        m_iBalanceRatioGreen=0;
        m_iBalanceRatioRed=0;
        m_dblGamma=0;
        memset(m_strFourCC,0,sizeof(m_strFourCC));
        memset(m_strParameterFileName,0,sizeof(m_strParameterFileName));
        memset(m_strFrameShowName,0,sizeof(m_strFrameShowName));
        strcpy(m_strFrameShowName,"dev_camera 00");
        m_nDevStatus=0;
        m_nDeviceSortVal=0;
        /* CreateBy JetLeeX 2021-06-01 */
        m_nImgThresholdMethod=-1;/* 灰度处理方法 */
        m_nImgThresholdType=CV_THRESH_BINARY;/* 阀值类型 */
        m_dblThresholdValueMin=70;
        m_dblThresholdValueMax=255;
        m_nThresholdBlockSize=3;
        m_nThresholdAdaptiveMethod=CV_ADAPTIVE_THRESH_MEAN_C;
		m_nImgBitwiseNot = 0;

        m_nErodeElementSize=1;
        m_nErodeIterations=0;
        m_nDilateElementSize=1;
        m_nDilateIterations=0;
        m_nImagePretreatment=0;
		m_nReadFrameDataTimeout = 500;
		memset(m_strUserDefinedName, 0, sizeof(m_strUserDefinedName));
		memset(m_strUserIPAddress, 0, sizeof(m_strUserIPAddress));
		memset(m_strUserSerialNumber, 0, sizeof(m_strUserSerialNumber));
		memset(m_strConfigUserAppName, 0, sizeof(m_strConfigUserAppName));
		memset(m_strConfigUserFileName, 0, sizeof(m_strConfigUserFileName));
		
		memset(m_strUserDataInfo, 0, sizeof(m_strUserDataInfo));
		m_dblCameraLineTriggerDelay = 0;
		m_dblLastFrameDateTime = 0;
		m_dblLastFrameDefinition = 0;
		m_nUserFrameDefinitionCount = 0;

		m_nUserFrameWidth  = -1;
		m_nUserFrameHeight = -1;
		m_nDeviceSortVal = 0;
#ifdef _WINDOWS
		m_hWndVideo = NULL;
#endif
		m_fnEAOSoftCBFrameTaskComplete = NULL;
		m_fnEAOSoftCBFrameTaskSetUsed = NULL;
		m_fnEAOSoftCBFrameTaskSetFree = NULL;
		m_fnEAOSoftCBFrameTaskCreate = NULL;
		m_fnEAOSoftCBFrameTaskError = NULL;
		m_fnEAOSoftCBFrame = NULL;
		m_pCallbackSender = NULL;
		m_nCameraIndex = 0;
		m_nLastFrameObjectDetectOK = 1;
		m_lODCountFrameTotal = 0;
		m_lODCountFrame = 0;
		m_dblDeviceSnapTimeout = 120000;
		m_nWaitFrameScoutTime = 0;
		
		m_dblFrameODDefinition = -1;
		m_lTimeoutODDefinition = -1;
		m_lTimeoutODDefinitionUser = -1;
		m_lTimeoutODDefinitionAnchorStart = -1;
		m_lTimeoutODDefinitionAnchorFinish = -1;

		m_dblFrameODBrightness = -1;
		m_lTimeoutODBrightness = -1;
		m_lTimeoutODBrightnessAnchor = -1;
		m_nReserveLastFrame = 0;
		m_nFrameHeight = 0;
		m_nFrameWidth = 0;
}
GMRCBaseCameraDev::~GMRCBaseCameraDev()
{
	OnUninitialize();
}

int	GMRCBaseCameraDev::OnInitialize(char* sCaption,char* sDevGUID,int nScoutTime)
{
	memset(m_strUserDataInfo,0,sizeof(m_strUserDataInfo));
   return GMRCStocker::OnInitialize(sCaption,sDevGUID,nScoutTime);
}
void GMRCBaseCameraDev::OnUninitialize()
{
    DevStop();
    GMRCStocker::OnUninitialize();
}
bool GMRCBaseCameraDev::ODDefinition(cv::Mat& oFrame)
{
	m_dblLastFrameDefinition = GMRCImageEnhancement::GetDefinitionBrenner(oFrame);
	if (m_dblLastFrameDefinition > m_dblUserFrameDefinitionMin)
	{
		m_nUserFrameDefinitionCount = 0;
		return false;
	}
	//==清晰度异常
	m_nUserFrameDefinitionCount++;
	if (m_nUserFrameDefinitionCount >= m_nUserFrameDefinitionCountMin)
		return true;
	return false;
}
int	GMRCBaseCameraDev::MakeCBFrameTask(SImgProcTask* pTask, IplImage* xFrame, char* sInfo, int nDataIndex, int nTryCount)
{
	if (pTask == NULL)return -1;
	memset(pTask->sInfo, 0, sizeof(pTask->sInfo));
	memset(pTask->sTime, 0, sizeof(pTask->sTime));
	memset(pTask->sGUID, 0, sizeof(pTask->sGUID));
#ifdef _WINDOWS
	SYSTEMTIME ost;
	::GetLocalTime(&ost);
	snprintf(pTask->sTime, sizeof(pTask->sTime), "%04d-%02d-%02d %02d:%02d:%02d %03d", ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond, ost.wMilliseconds);
#else
	GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetCurrentDataTime(), pTask->sTime, sizeof(pTask->sTime));
#endif
	pTask->dblTime = GMRCSystemLog::OnTickCount();
	if(xFrame!=NULL)
		cvImageClone(xFrame, &pTask->pImage);
	pTask->nDataIndex = nDataIndex;
	pTask->nTryCount = nTryCount;
	pTask->nCameraIndex = m_nCameraIndex;
	GMRCSystemLog::EAOSoftCharCopy(GetDevGUID(), pTask->sGUID, sizeof(pTask->sGUID));
	if (sInfo == NULL)
		GMRCSystemLog::EAOSoftCharCopy(GetCaption(), pTask->sInfo, sizeof(pTask->sInfo));
	else
		GMRCSystemLog::EAOSoftCharCopy(sInfo, pTask->sInfo, sizeof(pTask->sInfo));
	return 1;

}
void GMRCBaseCameraDev::OnDeviceCheckResult(int nOK)
{
	m_lODCountFrameTotal++;
	m_nLastFrameObjectDetectOK = nOK;
	if(nOK)m_lODCountFrame++;
}
int	GMRCBaseCameraDev::MakeCBFrameTask(SImgProcTask* pTask, std::string strImageName, char* sInfo, int nDataIndex, int nTryCount)
{
	try
	{
		cv::Mat oFrame;
		if (strImageName.size() < 1)
			return -1;
		oFrame = cv::imread(strImageName);
		if (oFrame.empty())
		{
			m_oLog.OnLogText(__FUNCTION__, (char*)"file[%s],read failed....", strImageName.data());
			return -1;
		}
		return MakeCBFrameTask(pTask, oFrame, (char*)strImageName.data(), nDataIndex, nTryCount);
	}
	catch (cv::Exception& cvexp)
	{
		m_oLog.OnLogText(__FUNCTION__, "file[%s],error:%s", strImageName.data(),cvexp.what());
		return -9999;
	}
}
//#define _DEBUG_IMAGEX_ 1
int	GMRCBaseCameraDev::MakeCBFrameTask(SImgProcTask* pTask, cv::Mat& xFrame, char* sInfo, int nDataIndex, int nTryCount)
{
	if (pTask == NULL)
		return -1;
	if(m_nReserveLastFrame<0)
		m_oFrame = xFrame.clone();
	memset(pTask->sInfo, 0, sizeof(pTask->sInfo));
	memset(pTask->sTime, 0, sizeof(pTask->sTime));
	memset(pTask->sGUID, 0, sizeof(pTask->sGUID));
	#ifdef _WINDOWS
	SYSTEMTIME ost;
	::GetLocalTime(&ost);
	snprintf(pTask->sTime, sizeof(pTask->sTime), "%04d-%02d-%02d %02d:%02d:%02d.%03d", ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond, ost.wMilliseconds);
	#else
	GMRCSystemLog::EAOSoftCharCopy(GMRCSystemLog::GetCurrentDataTime(), pTask->sTime, sizeof(pTask->sTime));
	#endif
	pTask->dblTime = GMRCSystemLog::OnTickCount();
	#ifdef _DEBUG_IMAGEX_
	static cv::Mat oTestFrame;
	if (oTestFrame.empty())
	{
		oTestFrame = cv::imread("D:\\project\\TM\\eLineOrder\\app\\images\\Image_20241220135330747.bmp");
		cv::resize(oTestFrame, xFrame,cv::Size(1024,768));
		xFrame.copyTo(oTestFrame);
	}
	if (!oTestFrame.empty())
		cvMat2Image(oTestFrame, &pTask->pImage);
	#else
	if (!xFrame.empty())
		cvMat2Image(xFrame, &pTask->pImage);
	#endif


	pTask->nDataIndex = nDataIndex;
	pTask->nTryCount = nTryCount;
	pTask->nCameraIndex = m_nCameraIndex;
	GMRCSystemLog::EAOSoftCharCopy(GetDevGUID(), pTask->sGUID, sizeof(pTask->sGUID));
	if(sInfo==NULL)
		GMRCSystemLog::EAOSoftCharCopy(GetCaption(), pTask->sInfo, sizeof(pTask->sInfo));
	else
		GMRCSystemLog::EAOSoftCharCopy(sInfo, pTask->sInfo, sizeof(pTask->sInfo));
	return 1;
}
int	GMRCBaseCameraDev::CloneCBFrameTask(SImgProcTask* pTask, SImgProcTask* dst)
{
	if (pTask == NULL || dst == NULL)
		return -1;
	memcpy(dst, pTask,992);//头的992个字节
	return cvImageClone(pTask->pImage,&dst->pImage);
}
int GMRCBaseCameraDev::cvImageClone(IplImage* src, IplImage** dst)
{
	if (src == NULL)
		return -1;
    if ((*dst) == NULL)
        (*dst)=cvCreateImage(cvSize(src->width, src->height), IPL_DEPTH_8U, src->nChannels);
	else
	{
		if ((*dst)->width != src->width || (*dst)->height != src->height || IPL_DEPTH_8U != (*dst)->depth || src->nChannels != (*dst)->nChannels)
		{
			cvReleaseImage(dst);
			(*dst) = cvCreateImage(cvSize(src->width, src->height), IPL_DEPTH_8U, src->nChannels);
		}
	}
	memcpy((*dst)->imageData, src->imageData, (*dst)->height * (*dst)->widthStep);
	return 1;
}
int GMRCBaseCameraDev::cvMat2Image(cv::Mat& xMat,IplImage** dst)
{
    try
    {
        if(xMat.empty())
            return 0;
        if ((*dst) == NULL)
        {
            (*dst)=cvCreateImage(cvSize(xMat.cols, xMat.rows), IPL_DEPTH_8U, xMat.channels());
            /* std::cout<<"0->mat create size:"<<xMat.cols* xMat.rows*xMat.channels()<<std::endl; */
        }
        else
        {
            if ((*dst)->width != xMat.cols || (*dst)->height != xMat.rows || IPL_DEPTH_8U != (*dst)->depth || xMat.channels() != (*dst)->nChannels)
            {
                cvReleaseImage(dst);
                (*dst)=cvCreateImage(cvSize(xMat.cols, xMat.rows), IPL_DEPTH_8U, xMat.channels());
                /* std::cout<<"1->mat create size:"<<xMat.cols* xMat.rows*xMat.channels()<<std::endl; */
            }
        }
		if ((xMat.cols*xMat.channels()) == (*dst)->widthStep)//四字节对齐的
			memcpy((*dst)->imageData, xMat.data, (*dst)->height * (*dst)->widthStep);
		else
		{
			int nWidthStep = xMat.cols*xMat.channels();
			for (int i = 0; i < xMat.rows; i++)
			{
				char* p1 = &(*dst)->imageData[i*(*dst)->widthStep];
				memcpy(p1, &xMat.data[i*nWidthStep], nWidthStep);
			}
		}
		return 1;
    }
    catch(cv::Exception& ocve)
    {
        return -1*ocve.code;
    }
    return 0;
}
void GMRCBaseCameraDev::OnFrameShow(std::string sWinName,cv::Mat& oFrame,int nWinFlag)
{
    cv::namedWindow(sWinName,nWinFlag);
    cv::imshow(sWinName,oFrame);
    cv::waitKey(1);
}
int	GMRCBaseCameraDev::GetDeviceStatus()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nCameraDeviceStatus;
}
void GMRCBaseCameraDev::SetDeviceStatus(int nDeviceStatus)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nCameraDeviceStatus = nDeviceStatus;
}
void GMRCBaseCameraDev::OnDevSetStatus(int nOK)/* 相机工作状态 */
{
	if(m_nCameraDeviceStatus == nOK)
		return;
	m_nCameraDeviceStatus = nOK;	
    #ifdef _USED_QT_
	if(m_pMainWindow==NULL)
		return;
    #endif
}
int GMRCBaseCameraDev::OnFrameSnap(cv::Mat& oFrame,std::string sImg)
{
    if(sImg.length()<1)
    {
        if(m_oFrame.empty())
        {
            if(!m_oCapture.isOpened())
                return 0;
            m_oCapture >> oFrame;
            m_oFrame = OnPreImageProcess(oFrame);
            m_dblLastTimeSnap = GMRCSystemLog::OnTickCount();
        }
        m_oFrame.copyTo(oFrame);
        return 1;
    }
    try
    {
        oFrame = cv::imread(sImg);
        if(oFrame.empty())
            return 0;
    }
    catch (cv::Exception& e)
    {
       const char* err_msg = e.what();
       m_oLog.OnLogText(__FUNCTION__,(char*)(char*)err_msg);
       return -1*e.code;
    }
    return 1;
}
int GMRCBaseCameraDev::OnProcesserCenter()
{
    if(isSuspend() || isFinished())
        return 0;
    cv::Mat oFrame,*pFrame=NULL;
    try
    {
            if(!m_oCapture.isOpened())
	    	{
	    		m_oLog.OnLogText(__FUNCTION__,(char*)"%03d).CVCapture is not open!",m_lFrameCount);
	    		OnDevSetStatus(0);
				DevInit(m_strVideoFileName,m_strCameraIndex);
	    		return 0;
	    	}
			if (CheckFinish())return 0;
	    	m_oCapture >> oFrame;
			if (CheckFinish())return 0;
	    	if(m_lFrameCount<0 || oFrame.empty() || m_lFrameCount>=m_lTotalFrameCount)
	    	{
				m_oLog.OnLogText(__FUNCTION__, (char*)"%s,FrameCount:%lld,oFrame.empty()=%d,TotalFrameCount=%lld", GetDevGUID(), m_lFrameCount, oFrame.empty(), m_lTotalFrameCount);
				SImgProcTask oTask;
				memset(&oTask,0,sizeof(oTask));
				GMRCSystemLog::EAOSoftCharCopy(GetDevGUID(), oTask.sGUID, sizeof(oTask.sGUID));
				if(EAO_ODV_ERROR_FINISH==OnCBFrameTaskError(&oTask, m_lFrameCount,GetDevGUID()))
					RequestFinish();
				return 0;
	    	}
	    	if(oFrame.empty())
	    		return -3;
			if (m_nImagePretreatment)
			{
				cv::Mat xxxFrame = OnPreImageProcess(oFrame);
				 
				if (!xxxFrame.empty())
				{
					std::unique_lock<std::mutex> lock(m_oMutexFrameFetch);
					m_oFrame = xxxFrame.clone();
				}
			}
			else
			{
				std::unique_lock<std::mutex> lock(m_oMutexFrameFetch);
				m_oFrame = oFrame.clone();
			}
	    	m_lFrameCount++;

	 }
    catch (cv::Exception& e)
	{
		const char* err_msg = e.what();
		m_oLog.OnLogText(__FUNCTION__,(char*)(char*)err_msg);
		return 0;
	}
    pFrame =&m_oFrame;
    if(m_nOrinalShowImage)
        pFrame = &oFrame;
	//=====================================================
	SImgProcTask* pTask = NULL;
	OnCBFrameTaskCreate(&pTask);
	if (pTask != NULL)
	{
		if (MakeCBFrameTask(pTask, *pFrame, NULL,(int)m_lFrameCount, (int)m_lTotalFrameCount) > 0)
			OnCBFrameTaskSetUsed(pTask);
		else
			OnCBFrameTaskSetFree(pTask);
	}
    return 1;
}
SImgProcTask* GMRCBaseCameraDev::OnCBFrameTaskCreate(SImgProcTask** pTask)
{
	if(m_fnEAOSoftCBFrameTaskCreate==NULL)
		return NULL;
	(m_fnEAOSoftCBFrameTaskCreate)(m_pCallbackSender, m_strDevGUID, pTask);
	return *pTask;
};
void GMRCBaseCameraDev::OnCBFrameTaskSetFree(SImgProcTask* pTask)
{
	if (m_fnEAOSoftCBFrameTaskSetFree != NULL)
		(m_fnEAOSoftCBFrameTaskSetFree)(m_pCallbackSender, pTask);
}
void GMRCBaseCameraDev::OnCBFrameTaskSetUsed(SImgProcTask* pTask)
{
	if (m_fnEAOSoftCBFrameTaskSetUsed != NULL)
		(m_fnEAOSoftCBFrameTaskSetUsed)(m_pCallbackSender, pTask);
}
void GMRCBaseCameraDev::OnCBFrameTask(cv::Mat& oFrame)
{
	if (m_fnEAOSoftCBFrame != NULL)
		(m_fnEAOSoftCBFrame)(m_pCallbackSender, m_strDevGUID, oFrame, m_lFrameCount, m_lTotalFrameCount);
}
int GMRCBaseCameraDev::OnCBFrameTaskComplete(SImgProcTask* pTask, long w, long l)
{
	if (m_fnEAOSoftCBFrameTaskComplete != NULL)
		return (m_fnEAOSoftCBFrameTaskComplete)(m_pCallbackSender, pTask,w,l);
	return 0;
}
int GMRCBaseCameraDev::OnCBFrameTaskError(SImgProcTask* pTask, long w, const char* s)
{
	if (m_fnEAOSoftCBFrameTaskError != NULL)
		return (m_fnEAOSoftCBFrameTaskError)(m_pCallbackSender, pTask,w,s);
	return 0;
}
void GMRCBaseCameraDev::OnDrawImage2Window(cv::Mat* pFrame)
{
    if(pFrame == NULL || isFinished())
        return;
    if(pFrame->empty())
        return;
#ifdef _WINDOWS
	if (m_hWndVideo != NULL)
	{
		::SendMessage(m_hWndVideo, WM_USER + 203, 1, (LPARAM)pFrame);
		return;
	}
#endif
#ifdef _USED_QT_
    if(m_pVideoWnd!=NULL)
    {
        try
        {
        char sText[80];
                strcpy(sText,"Free Software");
                CvScalar color;
            color.val[0] = 0xFF;
            color.val[1] = 0;
            color.val[2] = 0;
            color.val[3] = 0;

        cv::putText(*pFrame, sText, cv::Point(0,0), cv::FONT_HERSHEY_SIMPLEX, 10, color);

        /* cv::Mat oimg; */
        /* cv::resize(*pFrame,oimg,cv::Size(m_pVideoWnd->width(),m_pVideoWnd->height())); */
        /* QImage image = QImage((const uchar*)oimg.data,oimg.cols,oimg.rows,QImage::Format_RGB888).rgbSwapped(); */
        QImage image = QImage((const uchar*)pFrame->data,pFrame->cols,pFrame->rows,QImage::Format_RGB888).rgbSwapped();
        QPixmap pixmap = QPixmap::fromImage(image);

                /* OnDrawText2Image(pixmap,sText); */
        int with = m_pVideoWnd->width();
        int height = m_pVideoWnd->height();
        QPixmap fitpixmap = pixmap.scaled(with, height, Qt::KeepAspectRatio, Qt::SmoothTransformation);  /*  饱满填充 */
         m_pVideoWnd->setPixmap(fitpixmap);
         /* m_pVideoWnd->update(); */

      }
      catch(...)
      {}
    }
    else
    {
        cv::namedWindow(m_strFrameShowName,m_nOrinalShowImage);
        cv::imshow(m_strFrameShowName,*pFrame);
        cv::waitKey(1);
    }
#else
    cv::namedWindow(m_strFrameShowName,m_nOrinalShowImage);
    cv::imshow(m_strFrameShowName,*pFrame);
    cv::waitKey(1);
#endif
}
cv::Mat GMRCBaseCameraDev::OnEAOSoftImageResize(cv::Mat& oimg, int nWidth, int nHeight)
    {
        double fZoomX;
        double fZoomY;

        fZoomX = (oimg.cols*1.0) / (nWidth*1.0);
        fZoomY = (oimg.rows*1.0) / (nHeight*1.0);
        if (fZoomX > fZoomY)/* 选择小的一个 */
            fZoomX = fZoomY;
        cv::Mat ximg;
        cv::resize(oimg,ximg,cv::Size(oimg.cols*fZoomX, oimg.rows*fZoomX));
        return ximg;
    }
#ifdef _USED_QT_
void GMRCBaseCameraDev::OnDrawText2Image(QPixmap& pix,char* sText)
{
	/* 创建绘画对象 */

	QPainter painter(&pix);

	painter.begin(&pix);

	painter.setPen(Qt::white);

	/* 设置字体大小 */

	QFont font = painter.font();

	font.setPixelSize(12);/* 改变字体大小 */

	font.setFamily("Microsoft YaHei");

	painter.setFont(font);

	/* 将文字写在图片上 */

	painter.drawText(pix.rect(), Qt::AlignCenter, sText);

	QLabel* pLevelLable=new QLabel;

	pLevelLable->setPixmap(pix);
}
#endif
/* 积分二值化 */
void GMRCBaseCameraDev::EAOSoftThresholdIntegral(cv::Mat inputMat, cv::Mat& outputMat)
{

    int nRows = inputMat.rows;
    int nCols = inputMat.cols;

    /*  create the integral image */
    cv::Mat sumMat;
    integral(inputMat, sumMat);

    int S = MAX(nRows, nCols) / 8;
    double T = 0.15;

    /*  perform thresholding */
    int s2 = S / 2;
    int x1, y1, x2, y2, count, sum;

    int* p_y1, *p_y2;
    uchar* p_inputMat, *p_outputMat;

    for (int i = 0; i < nRows; ++i)
    {
        y1 = i - s2;
        y2 = i + s2;

        if (y1 < 0)
        {
            y1 = 0;
        }
        if (y2 >= nRows)
        {
            y2 = nRows - 1;
        }

        p_y1 = sumMat.ptr<int>(y1);
        p_y2 = sumMat.ptr<int>(y2);
        p_inputMat = inputMat.ptr<uchar>(i);
        p_outputMat = outputMat.ptr<uchar>(i);

        for (int j = 0; j < nCols; ++j)
        {
            /*  set the SxS region */
            x1 = j - s2;
            x2 = j + s2;

            if (x1 < 0)
            {
                x1 = 0;
            }
            if (x2 >= nCols)
            {
                x2 = nCols - 1;
            }

            count = (x2 - x1)* (y2 - y1);

            /*  I(x,y)=s(x2,y2)-s(x1,y2)-s(x2,y1)+s(x1,x1) */
            sum = p_y2[x2] - p_y1[x2] - p_y2[x1] + p_y1[x1];

            if ((int)(p_inputMat[j] * count) < (int)(sum* (1.0 - T)))
            {
                p_outputMat[j] = 0;
            }
            else
            {
                p_outputMat[j] = 255;
            }
        }
    }
}
cv::Mat GMRCBaseCameraDev::NormalImgROI(cv::Mat& xFrame,cv::Rect  oRC)
{
    if(xFrame.empty())
        return xFrame;
    if(oRC.x<0)oRC.x=0;
    if(oRC.y<0)oRC.y=0;
    if((oRC.x+oRC.width)>xFrame.cols)oRC.width=xFrame.cols-oRC.x;
    if((oRC.y+oRC.height)>xFrame.rows)oRC.height=xFrame.rows-oRC.y;
    if(oRC.height<=0||oRC.width<=0)return xFrame;
    return xFrame(oRC);
}
#define cvQueryHistValue_1D( hist, idx0 ) ((float)cvGetReal1D( (hist)->bins, (idx0)))
typedef enum { back, object } entropy_state;
/*  计算当前位置的能量熵 */
double caculateCurrentEntropy(CvHistogram * Histogram1, int cur_threshold, entropy_state state)
{
    int start, end;
    int  total = 0;
    double cur_entropy = 0.0;
    if (state == back)
    {
        start = 0;
        end = cur_threshold;
    }
    else
    {
        start = cur_threshold;
        end = 256;
    }
    for (int i = start; i<end; i++)
    {
        total += (int)cvQueryHistValue_1D(Histogram1, i);/* 查询直方块的值 P304 */
    }
    for (int j = start; j<end; j++)
    {
        if ((int)cvQueryHistValue_1D(Histogram1, j) == 0)
            continue;
        double percentage = cvQueryHistValue_1D(Histogram1, j) / total;
        /* 熵的定义公式 */
        cur_entropy += -percentage*logf(percentage);
        /* 根据泰勒展式去掉高次项得到的熵的近似计算公式
        cur_entropy += percentage*percentage; */
    }
    return cur_entropy;
    /*     return (1-cur_entropy); */
}
/* 寻找最大熵阈值并分割 */
void  GMRCBaseCameraDev::MaxEntropy(IplImage *src, IplImage *dst)
{
    int HistogramBins = 256;
    float HistogramRange1[2] = { 0, 255 };
    float *HistogramRange[1] = { &HistogramRange1[0] };

    assert(src != NULL);
    assert(src->depth == 8 && dst->depth == 8);
    assert(src->nChannels == 1);
    CvHistogram * hist = cvCreateHist(1, &HistogramBins, CV_HIST_ARRAY, HistogramRange);/* 创建一个指定尺寸的直方图 */
    /* 参数含义：直方图包含的维数、直方图维数尺寸的数组、直方图的表示格式、方块范围数组、归一化标志 */
    cvCalcHist(&src, hist);/* 计算直方图 */
    double maxentropy = -1.0;
    int max_index = -1;
    /*  循环测试每个分割点，寻找到最大的阈值分割点 */
    for (int i = 0; i<HistogramBins; i++)
    {
        double cur_entropy = caculateCurrentEntropy(hist, i, object) + caculateCurrentEntropy(hist, i, back);
        if (cur_entropy>maxentropy)
        {
            maxentropy = cur_entropy;
            max_index = i;
        }
    }
    /* cout << "The Threshold of this Image in MaxEntropy is:" << max_index << endl; */
    cvThreshold(src, dst, (double)max_index, 255, CV_THRESH_BINARY);
    cvReleaseHist(&hist);
}
int GMRCBaseCameraDev::BasicGlobalThreshold(int*pg, int start, int end)
{                                           /*   基本全局阈值法 */
    int  i, t, t1, t2, k1, k2;
    double u, u1, u2;
    t = 0;
    u = 0;
    for (i = start; i<end; i++)
    {
        t += pg[i];
        u += i*pg[i];
    }
    k2 = (int)(u / t);                          /*   计算此范围灰度的平均值 */
    do
    {
        k1 = k2;
        t1 = 0;
        u1 = 0;
        for (i = start; i <= k1; i++)
        {             /*   计算低灰度组的累加和 */
            t1 += pg[i];
            u1 += i*pg[i];
        }
        t2 = t - t1;
        u2 = u - u1;
        if (t1)
            u1 = u1 / t1;                     /*   计算低灰度组的平均值 */
        else
            u1 = 0;
        if (t2)
            u2 = u2 / t2;                     /*   计算高灰度组的平均值 */
        else
            u2 = 0;
        k2 = (int)((u1 + u2) / 2);                 /*   得到新的阈值估计值 */
    } while (k1 != k2);                           /*   数据未稳定，继续 */
    /* cout<<"The Threshold of this Image in BasicGlobalThreshold is:"<<k1<<endl; */
    return(k1);                              /*   返回阈值 */
}
/*======================================================================*/
/* OTSU global thresholding routine */
/*======================================================================*/
int GMRCBaseCameraDev::otsu2(IplImage *image)
{
    int w = image->width;
    int h = image->height;

    unsigned char*np; /*  图像指针 */
    unsigned char pixel;
    int thresholdValue = 1; /*  阈值 */
    int ihist[256]; /*  图像直方图，256个点 */

    int i, j, k; /*  various counters */
    int n, n1, n2, gmin, gmax;
    double m1, m2, sum, csum, fmax, sb;

    /*  对直方图置零... */
    memset(ihist, 0, sizeof(ihist));

    gmin = 255; gmax = 0;
    /*  生成直方图 */
    for (i = 0; i < h; i++)
    {
        np = (unsigned char*)(image->imageData + image->widthStep*i);
        for (j = 0; j < w; j++)
        {
            pixel = np[j];
            ihist[pixel]++;
            if (pixel > gmax) gmax = pixel;
            if (pixel < gmin) gmin = pixel;
        }
    }

    /*  set up everything */
    sum = csum = 0.0;
    n = 0;

    for (k = 0; k <= 255; k++)
    {
        sum += k * ihist[k]; /* x*f(x) 质量矩 */
        n += ihist[k]; /* f(x) 质量 */
    }

    if (!n)
    {
        /*  if n has no value, there is problems... */
        /* fprintf (stderr, "NOT NORMAL thresholdValue = 160\n"); */
        thresholdValue = 160;
        goto L;
    }

    /*  do the otsu global thresholding method */
    fmax = -1.0;
    n1 = 0;
    for (k = 0; k <255; k++)
    {
        n1 += ihist[k];
        if (!n1) { continue; }
        n2 = n - n1;
        if (n2 == 0) { break; }
        csum += k *ihist[k];
        m1 = csum / n1;
        m2 = (sum - csum) / n2;
        sb = n1 * n2 *(m1 - m2) * (m1 - m2);
        /* bbg: note: can be optimized. */
        if (sb > fmax)
        {
            fmax = sb;
            thresholdValue = k;
        }
    }

L:
    for (i = 0; i < h; i++)
    {
        np = (unsigned char*)(image->imageData + image->widthStep*i);
        for (j = 0; j < w; j++)
        {
            if (np[j] >= thresholdValue)
                np[j] = 255;
            else np[j] = 0;
        }
    }

    /* cout<<"The Threshold of this Image in Otsu is:"<<thresholdValue<<endl; */
    return(thresholdValue);
}
/*======================================================================*/
/*  nMaxIter：最大迭代次数；nDiffRec：使用给定阀值确定的亮区与暗区平均灰度差异值 */
int GMRCBaseCameraDev::DetectThreshold(IplImage*img, int nMaxIter, int& iDiffRec)  /* 阀值分割：迭代法 */
{
    /* 图像信息 */
    int height = img->height;
    int width = img->width;
    int step = img->widthStep / sizeof(uchar);
    uchar *data = (uchar*)img->imageData;

    iDiffRec = 0;
    int F[256] = { 0 }; /* 直方图数组 */
    int iTotalGray = 0;/* 灰度值和 */
    int iTotalPixel = 0;/* 像素数和 */
    unsigned char bt;/* 某点的像素值 */

    uchar iThrehold, iNewThrehold;/* 阀值、新阀值 */
    uchar iMaxGrayValue = 0, iMinGrayValue = 255;/* 原图像中的最大灰度值和最小灰度值 */
    uchar iMeanGrayValue1, iMeanGrayValue2;

    /* 获取(i,j)的值，存于直方图数组F */
    for (int i = 0; i<height; i++)
    {
        for (int j = 0; j<width; j++)
        {
            bt = data[i*step + j];
            if (bt<iMinGrayValue)
                iMinGrayValue = bt;
            if (bt>iMaxGrayValue)
                iMaxGrayValue = bt;
            F[bt]++;
        }
    }

    iThrehold = 0;/*  */
    iNewThrehold = (iMinGrayValue + iMaxGrayValue) / 2;/* 初始阀值 */
    iDiffRec = iMaxGrayValue - iMinGrayValue;

    for (int a = 0; (abs(iThrehold - iNewThrehold)>0.5) && a<nMaxIter; a++)/* 迭代中止条件 */
    {
        iThrehold = iNewThrehold;
        /* 小于当前阀值部分的平均灰度值 */
        for (int i = iMinGrayValue; i<iThrehold; i++)
        {
            iTotalGray += F[i] * i;/* F[]存储图像信息 */
            iTotalPixel += F[i];
        }
        iMeanGrayValue1 = (uchar)(iTotalGray / iTotalPixel);
        /* 大于当前阀值部分的平均灰度值 */
        iTotalPixel = 0;
        iTotalGray = 0;
        for (int j = iThrehold + 1; j<iMaxGrayValue; j++)
        {
            iTotalGray += F[j] * j;/* F[]存储图像信息 */
            iTotalPixel += F[j];
        }
        iMeanGrayValue2 = (uchar)(iTotalGray / iTotalPixel);

        iNewThrehold = (iMeanGrayValue2 + iMeanGrayValue1) / 2;        /* 新阀值 */
        iDiffRec = abs(iMeanGrayValue2 - iMeanGrayValue1);
    }

    /* cout<<"The Threshold of this Image in imgIteration is:"<<iThrehold<<endl; */
    return iThrehold;
}
cv::Mat GMRCBaseCameraDev::OnPreImageProcess(cv::Mat& oUserFrame)
{
	try
	{
		if(oUserFrame.empty())
			return oUserFrame;
        if(m_nImgMarginsLeft >=0 && m_nImgMarginsWidth>=0 && m_nImgMarginsTop>=0 && m_nImgMarginsHeight>=0)
        {
            if((m_nImgMarginsLeft+m_nImgMarginsWidth)<=oUserFrame.cols &&(m_nImgMarginsTop+m_nImgMarginsHeight)<=oUserFrame.rows )
            {
                cv::Mat oImg;
                oUserFrame.copyTo(oImg);
                oImg(cv::Rect(m_nImgMarginsLeft, m_nImgMarginsTop, m_nImgMarginsWidth, m_nImgMarginsHeight)).copyTo(oUserFrame);
            }
        }
        if(m_dblImgZoom>1.000001 || m_dblImgZoom<0.999999)
        {
			if (m_dblImgZoom >= 0.00000001)
			{
				cv::Mat oImg;
				oUserFrame.copyTo(oImg);
				cv::resize(oImg, oUserFrame, cv::Size(oImg.cols*m_dblImgZoom, oImg.rows*m_dblImgZoom), 0, 0, cv::INTER_AREA);
			}
        }
		if (m_nUserFrameWidth > 0 && m_nUserFrameHeight > 0 )
		{
			if(m_nUserFrameHeight!= oUserFrame.rows || m_nUserFrameWidth != oUserFrame.cols)
			{
				cv::Mat oImg;
				oUserFrame.copyTo(oImg);
				cv::resize(oImg, oUserFrame, cv::Size(m_nUserFrameWidth, m_nUserFrameHeight), 0, 0, cv::INTER_AREA);
			}
		}
        if(m_nImgFlipCode>=-1 && m_nImgFlipCode<=1)
			cv::flip(oUserFrame,oUserFrame,m_nImgFlipCode);
		if(m_nImgBrightValue!=0 && m_nImgContrastValue!=1)	
		{
			cv::Mat oImg;
			oUserFrame.copyTo(oImg);
			oImg.convertTo(oUserFrame, oImg.type(), m_nImgContrastValue, m_nImgBrightValue);
		}
        // ===========================================================================================
		/* 旋转 */
        switch(m_nImgXRotate)
		{
			case 90:/* 顺时针90°旋转时，transpose(src,tmp) + flip(tmp,dst,1) */
			{
				cv::Mat oImg;
				cv::transpose(oUserFrame,oImg);
				cv::flip(oImg,oUserFrame,1);	
			}break;
			case -90:/* 逆时针90°旋转时，transpose(src,tmp) + flip(tmp,dst,0) */
			{
				cv::Mat oImg;
				cv::transpose(oUserFrame,oImg);
				cv::flip(oImg,oUserFrame,0);	
			}break;
			case 180:/* 180°旋转时，直接flip(src,dst,-1) */
			{
				cv::flip(oUserFrame,oUserFrame,-1);	
			}break;
		}
        /* =================================================================================
        /* 图像阀值处理方法 */
        OnPreImageProcThreshold(oUserFrame);

        /* 调用膨胀API */
        if(m_nDilateIterations>0 && m_nDilateElementSize>=0)
        {
            int s = m_nDilateElementSize * 2 + 1;
            cv::Mat structureElement = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(s, s), cv::Point(-1, -1));      /* 创建结构元 */
            cv::dilate(oUserFrame, oUserFrame, structureElement, cv::Point(-1, -1), m_nDilateIterations);
        }
        /* 调用腐蚀API */
        if(m_nErodeIterations>0 && m_nErodeElementSize>=0)
        {
            int s = m_nErodeElementSize * 2 + 1;
            cv::Mat structureElement = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(s, s), cv::Point(-1, -1));      /* 创建结构元 */
            cv::erode(oUserFrame, oUserFrame, structureElement, cv::Point(-1, -1),m_nErodeIterations);
        }
		if (m_nImgBitwiseNot)
			cv::bitwise_not(oUserFrame, oUserFrame);
	}
	catch (cv::Exception& e)
	{
		const char* err_msg = e.what();
		m_oLog.OnLogText(__FUNCTION__,(char*)err_msg);
	}
	return oUserFrame;
}
void GMRCBaseCameraDev::OnPreImageProcThreshold(cv::Mat& oUserFrame)
{
    if(m_nImgThresholdMethod<0 || m_nImgThresholdMethod>8)
        return;
    IplImage *pEAOXImage = NULL;
    try
    {
        if(oUserFrame.channels()!=1)
			odvEAOSoftcvtColor(oUserFrame, oUserFrame, cv::COLOR_BGR2GRAY);
        switch(m_nImgThresholdMethod)
        {
            case 0:/* 手动设置阀值 */
            {
                cv::threshold(oUserFrame,oUserFrame,m_dblThresholdValueMin,m_dblThresholdValueMax,m_nImgThresholdType);
            }break;
            case 1:/* 自适应阀值，计算像域邻域的平均灰度，来决定二值化的值 */
            {
                cv::adaptiveThreshold(oUserFrame,oUserFrame,m_dblThresholdValueMax,m_nThresholdAdaptiveMethod,m_nImgThresholdType,m_nThresholdBlockSize,m_dblThresholdValueMin);
            }break;
            case 2:/* 最大熵阀值分割法 */
            {
                OnPreMat2Image(oUserFrame,&pEAOXImage);
                MaxEntropy(pEAOXImage,pEAOXImage);
            }break;
            case 3:/* 基本全局阀值法 */
            {
                OnPreMat2Image(oUserFrame,&pEAOXImage);
                int  pg[256], i, thre;
                for (i = 0; i < 256; i++) pg[i] = 0;
                for (i = 0; i < pEAOXImage->imageSize; i++)      /*   直方图统计 */
                    pg[(unsigned char)pEAOXImage->imageData[i]]++;
                thre = BasicGlobalThreshold(pg, 0, 256);    /*   确定阈值 */
                cvThreshold(pEAOXImage, pEAOXImage, thre, m_dblThresholdValueMax, m_nImgThresholdType);
            }break;
            case 4:/* OTSU */
            {
                OnPreMat2Image(oUserFrame,&pEAOXImage);
                int thre2;
                thre2 = otsu2(pEAOXImage);
                cvThreshold(pEAOXImage, pEAOXImage, thre2, m_dblThresholdValueMax, m_nImgThresholdType);  /*   二值化 */
            }break;
            case 5:/* 上下阀值法：利用正态分布求可信区间 */
            {
                OnPreMat2Image(oUserFrame,&pEAOXImage);
                CvScalar mean, std_dev;/* 平均值、 标准差 */
                double u_threshold, d_threshold;
                cvAvgSdv(pEAOXImage, &mean, &std_dev, NULL);
                u_threshold = mean.val[0] + 2.5* std_dev.val[0];/* 上阀值 */
                d_threshold = mean.val[0] - 2.5* std_dev.val[0];/* 下阀值 */
                cvThreshold(pEAOXImage, pEAOXImage, d_threshold, u_threshold, CV_THRESH_BINARY_INV);/* 上下阀值CV_THRESH_BINARY_INV */
            }break;
            case 6:/* 迭代法 */
            {
                OnPreMat2Image(oUserFrame,&pEAOXImage);
                int thre3, nDiffRec;
                thre3 = DetectThreshold(pEAOXImage, 100, nDiffRec);
                cvThreshold(pEAOXImage, pEAOXImage, thre3, 255, CV_THRESH_BINARY_INV);/* 上下阀值 */
            }break;
            case 7:cv::threshold(oUserFrame,oUserFrame,m_dblThresholdValueMin,m_dblThresholdValueMax,m_nImgThresholdType|CV_THRESH_OTSU);break;/* CV_THRESH_BINARY | CV_THRESH_OTSU
            case 8:EAOSoftThresholdIntegral(oUserFrame,oUserFrame);break;/* 积分二值化 */
        }
        if(pEAOXImage!=NULL)
        {
            oUserFrame = cv::cvarrToMat(pEAOXImage,true);
            cvReleaseImage(&pEAOXImage);
        }
		odvEAOSoftcvtColor(oUserFrame, oUserFrame, cv::COLOR_GRAY2BGR);
    }
    catch (cv::Exception& e)
    {

        const char* err_msg = e.what();
        m_oLog.OnLogText(__FUNCTION__,(char*)(char*)err_msg);
        if(pEAOXImage!=NULL)
            cvReleaseImage(&pEAOXImage);
    }
}
int GMRCBaseCameraDev::OnPreMat2Image(cv::Mat& image,IplImage** dst)
{
    IplImage* ipl_img = cvCreateImage(cvSize(image.cols, image.rows), IPL_DEPTH_8U, image.channels());
    memcpy(ipl_img->imageData, image.data, ipl_img->height * ipl_img->widthStep);
    *dst= ipl_img;
    return 1;
}
int  GMRCBaseCameraDev::ODImageCreate(char* sImgFileName, SImgProcTask* pTask)
{
	if (sImgFileName == NULL)
		return -1;
	if (sImgFileName[0] == 0)
		return -2;

	try
	{
		if (pTask == NULL)
		{
			OnCBFrameTaskCreate(&pTask);
			if (MakeCBFrameTask(pTask, sImgFileName) > 0)
			{
				OnCBFrameTaskSetUsed(pTask);
				return 1;
			}
			else
			{
				OnCBFrameTaskSetFree(pTask);
				return -9;
			}
		}
		return MakeCBFrameTask(pTask, sImgFileName);
	}
	catch (cv::Exception& e)
	{
		const char* err_msg = e.what();
		m_oLog.OnLogText(__FUNCTION__, (char*)err_msg);
		return -9999;
	}
	return 1;
}
void GMRCBaseCameraDev::OnFrameCreate(cv::Mat& oFrame,int nWidth,int nHeight,int nDepth,unsigned char* sData)
{

}
int GMRCBaseCameraDev::OnFrameFetch(cv::Mat& oImg)
{
   std::unique_lock<std::mutex> lock(m_oMutexFrameFetch);

	try
	{
	   if(m_oFrame.empty())
	       return -1;
       m_bVideoSuspend = true;
       m_oFrame.copyTo(oImg);
	 }
	 catch (cv::Exception& e)
	{
		m_oLog.OnLogText(__FUNCTION__,(char*)e.what());
	}
   return 1;
}
cv::Mat GMRCBaseCameraDev::OnFrameRead(int nPreProcess)
{
    std::unique_lock<std::mutex> lock(m_oMutexFrameFetch);
    if(m_oCapture.isOpened())
    {
        if(nPreProcess)
        {
            cv::Mat oFrame;
            m_oCapture >> oFrame;
            m_oFrame = OnPreImageProcess(oFrame);
        }
        else
           m_oCapture >> m_oFrame;
        m_dblLastTimeSnap = GMRCSystemLog::OnTickCount();
    }
    return m_oFrame;
}
SImgProcTask* GMRCBaseCameraDev::OnFrameReadCreateTask(int nPreProcess)
{
	std::unique_lock<std::mutex> lock(m_oMutexFrameFetch);
	SImgProcTask*				 pTask=NULL;
	cv::Mat						 oFrame;

	try
	{
		oFrame = OnFrameRead(nPreProcess);
		OnCBFrameTaskCreate(&pTask);
		if (pTask != NULL)
		{
			MakeCBFrameTask(pTask, m_oFrame);
			OnCBFrameTaskSetUsed(pTask);
		}
	}    
    catch(cv::Exception& ecv)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)"[%s]opencv error,%s",  GetDevGUID(),ecv.what());
		OnCBFrameTaskSetFree(pTask);
    }
    catch(std::exception& esd)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)"[%s]std error,%s", GetDevGUID(),esd.what());
		OnCBFrameTaskSetFree(pTask);
    }
    catch(...)
    {
        m_oLog.OnLogText(__FUNCTION__,(char*)"[%s]unknow error...", GetDevGUID());
		OnCBFrameTaskSetFree(pTask);
    }
	return pTask;
}
void GMRCBaseCameraDev::OnFrameContinue(bool bContinue)
{
    std::unique_lock<std::mutex> lock(m_oMutexFrameFetch);
    if(bContinue)
        m_bVideoSuspend = false;
    else
        m_bVideoSuspend = true;
}
bool GMRCBaseCameraDev::isSuspend()
{
    std::unique_lock<std::mutex> lock(m_oMutexFrameFetch);
    return m_bVideoSuspend;
}
double	GMRCBaseCameraDev::GetFrameLastSnapTimeSpan()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return GMRCSystemLog::OnTickCount()- m_dblLastTimeSnap;
}
double	GMRCBaseCameraDev::LastFrameSnapTime()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_dblLastTimeSnap= GMRCSystemLog::OnTickCount();
}
bool GMRCBaseCameraDev::IsDeviceSnapTimeout()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	if ((GMRCSystemLog::OnTickCount() - m_dblLastTimeSnap) >= m_dblDeviceSnapTimeout)
		return true;
	return false;
}
/* rtsp:/* admin:jet761128@192.168.10.98:554/h264/ch1/main/av_stream */
int GMRCBaseCameraDev::DevInit(std::string strVideoFileName,std::string strCameraIndex)
{
		bool	bRet;
		int		n;

		if(strVideoFileName.size()>0)
			m_strVideoImage = strVideoFileName;
		//if(m_nVideoSourceFromFile)
		{
			bool  bOpenImageSourceFile = false;
            if(m_strVideoImage.size()>0 )/* && m_strVideoImage.find("camera_opencv")!=m_strVideoImage.npos) */
			{
				bOpenImageSourceFile = m_oCapture.open(m_strVideoImage);
				if(bOpenImageSourceFile)
				{
					m_lTotalFrameCount = m_oCapture.get(cv::CAP_PROP_FRAME_COUNT); 
                    if(m_lTotalFrameCount<0)m_lTotalFrameCount=0x7fFFffFF;
                    m_oLog.OnLogText(__FUNCTION__,(char*)"open video [%d]%s success!",m_lTotalFrameCount,m_strVideoImage.c_str());
					return 1;
				} 
				else
					m_oLog.OnLogText(__FUNCTION__,(char*)"open video [%s] failed!",m_strVideoImage);
			}	
			if (atoi(strCameraIndex.data()) < 0)
				return -2;
			if (strCameraIndex.size() < 1)strCameraIndex = "0"; //;
			bOpenImageSourceFile = m_oCapture.open(atoi(strCameraIndex.data()));//,cv::CAP_DSHOW
			if(!bOpenImageSourceFile)
			{
				m_oLog.OnLogText(__FUNCTION__, (char*)"open cv camera [%d] failed!", atoi(strCameraIndex.c_str()));
				return -1;
			}
			#ifdef _DEBUGx
			m_oCapture.set(cv::CAP_PROP_FRAME_WIDTH, 320);
			m_oCapture.set(cv::CAP_PROP_FRAME_HEIGHT, 240);
			#endif

			if (m_oCapture.isOpened())
			{
				//CAP_PROP_FOURCC
				if (strlen(m_strFourCC) >= 4)
				{
					#if CV_VERSION_MAJOR >= 4
					bRet = 1;
					#else
					bRet = m_oCapture.set(cv::CAP_PROP_FOURCC, CV_FOURCC(m_strFourCC[0], m_strFourCC[1], m_strFourCC[2], m_strFourCC[3]));
					#endif
					m_oLog.OnLogText(__FUNCTION__, (char*)"camera[%d] set FourCC [%s],Ret:%d,get[%1.0f] .", atol(m_strCameraIndex.c_str()), m_strFourCC, bRet, m_oCapture.get(cv::CAP_PROP_FOURCC));
				}
				if (m_nUserFrameWidth > 0)
				{
					bRet = m_oCapture.set(cv::CAP_PROP_FRAME_WIDTH,m_nUserFrameWidth);
					m_oLog.OnLogText(__FUNCTION__, (char*)"camera[%d] set Frame Width [%d],Ret:%d,get[%1.0f] .", atol(m_strCameraIndex.c_str()), m_nUserFrameWidth, bRet, m_oCapture.get(cv::CAP_PROP_FRAME_WIDTH));
				}
				if (m_nUserFrameHeight > 0)
				{
					bRet = m_oCapture.set(cv::CAP_PROP_FRAME_HEIGHT, m_nUserFrameHeight);
					m_oLog.OnLogText(__FUNCTION__, (char*)"camera[%d] set Frame Height [%d],Ret:%d,get[%1.0f] .", atol(m_strCameraIndex.c_str()), m_nUserFrameHeight, bRet, m_oCapture.get(cv::CAP_PROP_FRAME_HEIGHT));
				}
				if (m_dblExposureTime > 0)
				{
					bRet = m_oCapture.set(cv::CAP_PROP_EXPOSURE, m_dblExposureTime);
					m_oLog.OnLogText(__FUNCTION__, (char*)"camera[%d] set ExposureTime [%f],Ret:%d,get[%f] .", atol(m_strCameraIndex.c_str()), m_dblExposureTime, bRet, m_oCapture.get(cv::CAP_PROP_EXPOSURE));
				}
				if (m_iUserAnalogGain > 0)
				{
					bRet = m_oCapture.set(cv::CAP_PROP_GAIN, m_iUserAnalogGain);
					m_oLog.OnLogText(__FUNCTION__, (char*)"camera[%d] set gain [%f],Ret:%d,get[%f] .",atol(m_strCameraIndex.c_str()), m_iUserAnalogGain, bRet, m_oCapture.get(cv::CAP_PROP_GAIN));
				}
			m_strCameraIndex = strCameraIndex;
			m_oLog.OnLogText(__FUNCTION__, (char*)"open cv camera [%d][%1.0f x %1.0f] success!", atoi(strCameraIndex.c_str()), m_oCapture.get(cv::CAP_PROP_FRAME_WIDTH), m_oCapture.get(cv::CAP_PROP_FRAME_HEIGHT));
			m_lTotalFrameCount = 0x7fFFffFF;

			}
		}
     return GMRCStocker::DevInit(strVideoFileName, strCameraIndex);
}
int	GMRCBaseCameraDev::DevStart()
{
    m_lFrameCount=0;
	if (m_lTimeoutODDefinition > 0 && m_lTimeoutODDefinitionUser > 0)
	{
		m_lTimeoutODDefinitionAnchorStart = GMRCSystemLog::OnTickCount()+ m_lTimeoutODDefinition;
		m_lTimeoutODDefinitionAnchorFinish = m_lTimeoutODDefinitionAnchorStart + m_lTimeoutODDefinitionUser;
		m_nUserFrameDefinitionCount = 0;
	}
	return GMRCStocker::DevStart();
}
void GMRCBaseCameraDev::DevStop()
{
    if(m_oCapture.isOpened())
        m_oCapture.release();
    GMRCStocker::DevStop();
}
//#include "gbase_match_shape.h"
//#include "gbase_img_enhancement.h"
bool GMRCBaseCameraDev::ODDefinitionExcepEvaluate(cv::Mat& oUserFrame)
{
	double dblTimeNOW;
	if (oUserFrame.empty() || m_lTimeoutODDefinition<=0 || m_lTimeoutODDefinitionUser <=0)
		return false;
	dblTimeNOW = GMRCSystemLog::OnTickCount();

	if (m_lTimeoutODDefinitionAnchorFinish >= dblTimeNOW)/* 评估结束 */
	{
		m_lTimeoutODDefinitionAnchorStart = dblTimeNOW+ m_lTimeoutODDefinition;
		m_lTimeoutODDefinitionAnchorFinish = m_lTimeoutODDefinitionAnchorStart+ m_lTimeoutODDefinitionUser;
		if (m_nUserFrameDefinitionCount >= m_nUserFrameDefinitionCountMin)
		{
			m_oLog.OnLogText(__FUNCTION__, (char*)"ODDefinition Time[%ld/%ld],Count[%d/%d]", m_lTimeoutODDefinition, m_lTimeoutODDefinitionUser, m_nUserFrameDefinitionCount,m_nUserFrameDefinitionCountMin);
			m_nUserFrameDefinitionCount = 0;
			return true;
		}
		return false;
	}
	//---------------------------------------------------------------------------------------------------------------------
	m_dblFrameODDefinition = GMRCImageEnhancement::GetDefinitionBrenner(oUserFrame);

	if (m_dblFrameODDefinition <= m_dblUserFrameDefinitionMin)
		m_nUserFrameDefinitionCount++;
	if (m_nUserFrameDefinitionCount >= m_nUserFrameDefinitionCountMin)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"ODDefinition Time[%ld/%ld],Count[%d/%d]", m_lTimeoutODDefinition, m_lTimeoutODDefinitionUser, m_nUserFrameDefinitionCount, m_nUserFrameDefinitionCountMin);
		m_nUserFrameDefinitionCount = 0;
		return true;
	}
	return false;
}
void GMRCBaseCameraDev::OnConfigLoad(std::string sConfigFileName,std::string strSectionName)
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);

    GBaseIni ocfg;
	
    ocfg.iniFileLoad(sConfigFileName.c_str());
	//GMRCSystemLog::EAOSoftCharCopy(strSectionName, m_strConfigUserAppName, sizeof(m_strConfigUserAppName));
	memset(m_strErrorText,0,sizeof(m_strErrorText));
	ocfg.iniGetString((char*)strSectionName.c_str(), "UserName", m_strErrorText, sizeof(m_strErrorText),"");
	m_strUserName = m_strErrorText;
	memset(m_strErrorText, 0, sizeof(m_strErrorText));
	ocfg.iniGetString((char*)strSectionName.c_str(), "Password", m_strErrorText, sizeof(m_strErrorText), "");
	m_strPassword = m_strErrorText;
	// ======================================================================================
	/* 系统信息，当用户没有初始化的时候 */
	if(m_strCaption[0]==0)
		ocfg.iniGetString((char*)strSectionName.c_str(), "DevCaption", m_strCaption, sizeof(m_strCaption),"");
	if(m_strDevGUID[0]==0)
		ocfg.iniGetString((char*)strSectionName.c_str(), "DevGUID", m_strDevGUID, sizeof(m_strDevGUID),"");
	memset(m_strParameterFileName, 0, sizeof(m_strParameterFileName));
	ocfg.iniGetString((char*)strSectionName.c_str(), "DevScoutTime", m_strParameterFileName, sizeof(m_strParameterFileName), "");
	if(atoi(m_strParameterFileName)>0)
		m_nScountTime=atoi(m_strParameterFileName);
	memset(m_strFourCC, 0, sizeof(m_strFourCC));
	ocfg.iniGetString((char*)strSectionName.c_str(), "DevFourCC", m_strFourCC, sizeof(m_strFourCC), "");
	m_nCameraSite = ocfg.iniGetInt((char*)strSectionName.c_str(), "DevSite", -1);
	m_nCameraBlock = ocfg.iniGetInt((char*)strSectionName.c_str(), "DevBlock", -1);
	m_nReserveLastFrame = ocfg.iniGetInt((char*)strSectionName.c_str(), "ReserveLastFrame", 0);
	// ======================================================================================
    /* ##视频来源：1-表示文件，0-表示相机，2-表示取帧与解码再2个线程里 */
    m_nVideoSourceFromFile=ocfg.iniGetInt((char*)strSectionName.c_str(),"VideoSourceFromFile",0);
	//==============================================================================================================
	/* 视频文件源 */
    memset(m_strParameterFileName,0,sizeof(m_strParameterFileName));
    ocfg.iniGetString((char*)strSectionName.c_str(),"VideoSourceFileName", m_strParameterFileName,sizeof(m_strParameterFileName),"");
    m_strVideoFileName=m_strParameterFileName;
	//==============================================================================================================
    /* 相机索引 */
    memset(m_strParameterFileName,0,sizeof(m_strParameterFileName));
    ocfg.iniGetString((char*)strSectionName.c_str(),"VideoSourceCamera",m_strParameterFileName,sizeof(m_strParameterFileName),"0");
    m_strCameraIndex=m_strParameterFileName;
    m_nOrinalShowImage = ocfg.iniGetInt((char*)strSectionName.c_str(),"OrinalShowImage",1);

	memset(m_strUserDefinedName, 0, sizeof(m_strUserDefinedName));
	memset(m_strUserIPAddress, 0, sizeof(m_strUserIPAddress));
	memset(m_strUserSerialNumber, 0, sizeof(m_strUserSerialNumber));
    ocfg.iniGetString((char*)strSectionName.c_str(),"UserDefinedName", m_strUserDefinedName,sizeof(m_strUserDefinedName),"");
    ocfg.iniGetString((char*)strSectionName.c_str(),"UserIPAddress", m_strUserIPAddress,sizeof(m_strUserIPAddress),"");
    ocfg.iniGetString((char*)strSectionName.c_str(),"UserSerialNumber", m_strUserSerialNumber,sizeof(m_strUserSerialNumber),"");
	m_nMinFrameInterval = ocfg.iniGetInt((char*)strSectionName.c_str(),"MinFrameInterval",9);
	m_nUserFrameWidth = ocfg.iniGetInt((char*)strSectionName.c_str(),"UserFrameWidth",-1);
	m_nUserFrameHeight= ocfg.iniGetInt((char*)strSectionName.c_str(),"UserFrameHeight",-1);
	m_fUserFrameRate =ocfg.iniGetDouble((char*)strSectionName.c_str(),"UserFrameRate",-1);
   // ==========================================================================================================
    /* 图像做预处理参数 */
    m_nImgFlipCode = ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgFilpCode",9999);/* -1,0,1 */
    m_nImgContrastValue=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgContrastValue",1); /* 对比度值 */
    m_nImgBrightValue=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgBrightValue",0);  /* 亮度值 */
    m_nImgMarginsLeft=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgMarginsLeft",-1);
    m_nImgMarginsWidth=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgMarginsWidth",-1);
    m_nImgMarginsTop=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgMarginsTop",-1);
    m_nImgMarginsHeight=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgMarginsHeight",-1);
    m_dblImgZoom=ocfg.iniGetDouble((char*)strSectionName.c_str(),"ImgZoom",1);
    m_nImgXRotate = ocfg.iniGetInt((char*)strSectionName.c_str(),"ImageXRotate",0);
    // ================================================================================
    m_nDilateElementSize = ocfg.iniGetInt((char*)strSectionName.c_str(),"DilateElementSize",1);
    m_nDilateIterations = ocfg.iniGetInt((char*)strSectionName.c_str(),"DilateIterations",0);
    m_nErodeElementSize = ocfg.iniGetInt((char*)strSectionName.c_str(),"ErodeElementSize",1);
    m_nErodeIterations = ocfg.iniGetInt((char*)strSectionName.c_str(),"ErodeIterations",0);
    // ================================================================================
    m_nImgThresholdMethod = ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgThresholdMethod",-1);
    m_nImgThresholdType = ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgThresholdType",CV_THRESH_BINARY);
    m_dblThresholdValueMin=ocfg.iniGetDouble((char*)strSectionName.c_str(),"ImgThresholdValueMin",70);
    m_dblThresholdValueMax=ocfg.iniGetDouble((char*)strSectionName.c_str(),"ImgThresholdValueMax",255);
    m_nThresholdBlockSize=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgThresholdBlockSize",3);
    m_nThresholdAdaptiveMethod=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImgThresholdAdaptiveMethod",CV_ADAPTIVE_THRESH_GAUSSIAN_C);
    // =========================================================================================================
	m_dblUserFrameDefinitionMin = ocfg.iniGetDouble((char*)strSectionName.c_str(),"UserFrameDefinitionMin",85.5);
	m_nUserFrameDefinitionCountMin = ocfg.iniGetInt((char*)strSectionName.c_str(),"UserFrameDefinitionCountMin",5);
	m_lTimeoutODDefinition = ocfg.iniGetInt((char*)strSectionName.c_str(),"TimeoutODDefinition",-300000);/* 每间隔时间监测 */
	m_lTimeoutODDefinitionUser = ocfg.iniGetInt((char*)strSectionName.c_str(),"TimeoutODDefinitionUser",3000);/* 监测时长 */
    // ==========================================================================================================
    m_dblExposureTime = ocfg.iniGetDouble((char*)strSectionName.c_str(),"ExposureTime",-1);
    m_iUserAnalogGain = ocfg.iniGetDouble((char*)strSectionName.c_str(),"AnalogGain",-1);
    m_iBalanceRatioRed = ocfg.iniGetInt((char*)strSectionName.c_str(),"BalanceRatioRed",0);
    m_iBalanceRatioGreen = ocfg.iniGetInt((char*)strSectionName.c_str(),"BalanceRatioGreen",0);
    m_iBalanceRatioBlue = ocfg.iniGetInt((char*)strSectionName.c_str(),"BalanceRatioBlue",0);
    m_dblGamma = ocfg.iniGetDouble((char*)strSectionName.c_str(),"Gamma",0.7);
    m_iAeState = ocfg.iniGetInt((char*)strSectionName.c_str(),"AeState",0);
    m_iUserImageResolution = ocfg.iniGetInt((char*)strSectionName.c_str(),"UserImageResolution",-1);

    memset(m_strParameterFileName,0,sizeof(m_strParameterFileName));
    ocfg.iniGetString((char*)strSectionName.c_str(),"ParameterFileName",m_strParameterFileName,sizeof(m_strParameterFileName),"");
    ocfg.iniGetString((char*)strSectionName.c_str(),"FrameShowName",m_strFrameShowName,sizeof(m_strFrameShowName),"eao_camera_00");

    m_nCameraTriggerMod=ocfg.iniGetInt((char*)strSectionName.c_str(),"UserTriggerMode",9999);
    m_nCameraLineOut=ocfg.iniGetInt((char*)strSectionName.c_str(),"CheckResultLineOut",1);
    
    m_nImagePretreatment=ocfg.iniGetInt((char*)strSectionName.c_str(),"ImagePretreatment",1);
	m_nWaitFrameScoutTime =ocfg.iniGetInt((char*)strSectionName.c_str(),"WaitFrameScoutTime",1);

	m_nReadFrameDataTimeout = ocfg.iniGetInt((char*)strSectionName.c_str(), "ReadFrameDataTimeout", 1500);/* 从相机取照片数据所需要等待时间 [毫秒] */
}
void GMRCBaseCameraDev::OnConfigSave(std::string sConfigFileName, std::string strSectionName)
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);

    GBaseIni ocfg;
    char     sInfo[200];

    ocfg.iniFileLoad(sConfigFileName.c_str());

    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgFilpCode",m_nImgFlipCode);/* -1,0,1 */
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgContrastValue",m_nImgContrastValue); /* 对比度值 */
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgBrightValue",m_nImgBrightValue);  /* 亮度值 */
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgMarginsLeft",m_nImgMarginsLeft);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgMarginsWidth",m_nImgMarginsWidth);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgMarginsTop",m_nImgMarginsTop);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgMarginsHeight",m_nImgMarginsHeight);
    snprintf(sInfo,sizeof(sInfo),"%f",m_dblImgZoom);
    ocfg.iniSetString((char*)strSectionName.c_str(),"ImgZoom",sInfo);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImageXRotate",m_nImgXRotate);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"OrinalShowImage",m_nOrinalShowImage);

    snprintf(sInfo,sizeof(sInfo),"%f",m_dblExposureTime);
    ocfg.iniSetString((char*)strSectionName.c_str(),"ExposureTime",sInfo);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"AnalogGain",m_iUserAnalogGain);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"AeState",m_iAeState);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"UserImageResolution",m_iUserImageResolution);

    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgThresholdMethod",m_nImgThresholdMethod);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgThresholdType",m_nImgThresholdType);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgThresholdValueMin",(int)m_dblThresholdValueMin);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgThresholdValueMax",(int)m_dblThresholdValueMax);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgThresholdBlockSize",m_nThresholdBlockSize);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ImgThresholdAdaptiveMethod",m_nThresholdAdaptiveMethod);


    ocfg.iniSetInt((char*)strSectionName.c_str(),"DilateElementSize",m_nDilateElementSize);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"DilateIterations",m_nDilateIterations);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ErodeElementSize",m_nErodeElementSize);
    ocfg.iniSetInt((char*)strSectionName.c_str(),"ErodeIterations",m_nErodeIterations);
}
int GMRCBaseCameraDev::OnMRDImageEqual(IplImage* src, IplImage** dst, int nCloneSrc)
{
	if (src == NULL)
		return -1;
	if ((*dst) == NULL)
	{
		if (nCloneSrc)
		{
			(*dst) = cvCloneImage(src);
			return 1;
		}
		return 0;
	}
	else
	{
		if ((*dst)->width != src->width || (*dst)->height != src->height || src->depth != (*dst)->depth || src->nChannels != (*dst)->nChannels)
		{
			if (nCloneSrc)
			{
				cvReleaseImage(dst);
				(*dst) = cvCloneImage(src);
				return 1;
			}
			return 0;
		}
		if (nCloneSrc)
			cvCopy(src, *dst);
		return 1;
	}
	return 1;
}
int	GMRCBaseCameraDev::OnMRDImageEqual(IplImage** dst, int nWidth, int nHeight, int nDepth, int nChannels, int nCreateImage)
{
	if ((*dst) == NULL)
	{
		if (nCreateImage)
		{
			*dst = cvCreateImage(cvSize(nWidth, nHeight), nDepth, nChannels);
			return 1;
		}
		return 0;
	}
	if ((*dst)->width != nWidth || (*dst)->height != nHeight || nDepth != (*dst)->depth || nChannels != (*dst)->nChannels)
	{
		cvReleaseImage(dst);
		if (nCreateImage)
		{
			*dst = cvCreateImage(cvSize(nWidth, nHeight), nDepth, nChannels);
			return 1;
		}
		return 0;
	}
	return 1;
}
void GMRCBaseCameraDev::odvEAOSoftcvtColor(cv::Mat&  src, cv::Mat&  dst, int code, int dstCn)
{
	///之前看到过说opencv做了完善的内存管理机制，因此在使用opencv时不用手动释放内存，但是今天使用的时候还是产生了内存泄漏，
	//代码的功能是循环读取图片，做颜色转换，然后做其他操作
	//cv::cvtColor(bgr, rgb, cv::COLOR_RGB2BGR);
	dst = src.clone();
	cv::cvtColor(src, dst, code, dstCn);
}
#ifdef _WINDOWS
int GMRCBaseCameraDev::EAOSofthWnd2Mat(HWND hWnd, cv::Mat& oImg)
{

	HDC hwindowDC, hwindowCompatibleDC;

	int height, width, srcheight, srcwidth;
	HBITMAP hbwindow;
	//cv::Mat src;
	BITMAPINFOHEADER  bi;

	hwindowDC = GetDC(hWnd);
	hwindowCompatibleDC = CreateCompatibleDC(hwindowDC);
	SetStretchBltMode(hwindowCompatibleDC, COLORONCOLOR);

	RECT windowsize;    // get the height and width of the screen
	GetClientRect(hWnd, &windowsize);

	srcheight = windowsize.bottom;
	srcwidth = windowsize.right;
	height = windowsize.bottom;  //change this to whatever size you want to resize to
	width = windowsize.right;

	if (oImg.empty())
		oImg.create(height, width, CV_8UC4);
	// create a bitmap
	hbwindow = CreateCompatibleBitmap(hwindowDC, width, height);
	bi.biSize = sizeof(BITMAPINFOHEADER);    //http://msdn.microsoft.com/en-us/library/windows/window/dd183402%28v=vs.85%29.aspx
	bi.biWidth = width;
	bi.biHeight = -height;  //this is the line that makes it draw upside down or not
	bi.biPlanes = 1;
	bi.biBitCount = 32;
	bi.biCompression = BI_RGB;
	bi.biSizeImage = 0;
	bi.biXPelsPerMeter = 0;
	bi.biYPelsPerMeter = 0;
	bi.biClrUsed = 0;
	bi.biClrImportant = 0;

	// use the previously created device context with the bitmap
	SelectObject(hwindowCompatibleDC, hbwindow);
	// copy from the window device context to the bitmap device context
	StretchBlt(hwindowCompatibleDC, 0, 0, width, height, hwindowDC, 0, 0, srcwidth, srcheight, SRCCOPY); //change SRCCOPY to NOTSRCCOPY for wacky colors !
	//GetDIBits(hwindowCompatibleDC, hbwindow, 0, height, src.data, (BITMAPINFO *)&bi, DIB_RGB_COLORS);  //copy from hwindowCompatibleDC to hbwindow
	//GetDIBits(hwindowCompatibleDC, hbwindow, 0, height, (*pImage)->imageData, (BITMAPINFO *)&bi, DIB_RGB_COLORS);
	GetDIBits(hwindowCompatibleDC, hbwindow, 0, height, oImg.data, (BITMAPINFO *)&bi, DIB_RGB_COLORS);
	// avoid memory leak
	DeleteObject(hbwindow);
	DeleteDC(hwindowCompatibleDC);
	ReleaseDC(hWnd, hwindowDC);

	return 1;
}
#include <iostream>
#include "strmif.h"
#include <initguid.h>
#include <vector>
#include <string>

#pragma comment(lib, "setupapi.lib")

#define VI_MAX_CAMERAS 20
DEFINE_GUID(CLSID_SystemDeviceEnum, 0x62be5d10, 0x60eb, 0x11d0, 0xbd, 0x3b, 0x00, 0xa0, 0xc9, 0x11, 0xce, 0x86);
DEFINE_GUID(CLSID_VideoInputDeviceCategory, 0x860bb310, 0x5d01, 0x11d0, 0xbd, 0x3b, 0x00, 0xa0, 0xc9, 0x11, 0xce, 0x86);
DEFINE_GUID(IID_ICreateDevEnum, 0x29840822, 0x5b84, 0x11d0, 0xbd, 0x3b, 0x00, 0xa0, 0xc9, 0x11, 0xce, 0x86);

std::vector<std::string> GMRCBaseCameraDev::EAOSoftListCameraDevices()
{
	std::vector<std::string> camera_list;

	ICreateDevEnum* pDevEnum = NULL;
	IEnumMoniker* pEnum = NULL;
	int deviceNum = 0;

	CoInitialize(NULL);

	HRESULT hr = CoCreateInstance(
		CLSID_SystemDeviceEnum,
		NULL,
		CLSCTX_INPROC_SERVER,
		IID_ICreateDevEnum,
		reinterpret_cast<void**>(&pDevEnum)
	);

	if (SUCCEEDED(hr))
	{
		hr = pDevEnum->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &pEnum, 0);
		if (hr == S_OK) {

			IMoniker* pMoniker = NULL;
			while (pEnum->Next(1, &pMoniker, NULL) == S_OK)
			{
				IPropertyBag* pPropBag;
				hr = pMoniker->BindToStorage(0, 0, IID_IPropertyBag,
					(void**)(&pPropBag));

				if (FAILED(hr)) {
					pMoniker->Release();
					continue; // Skip this one, maybe the next one will work.
				}

				VARIANT varName;
				VariantInit(&varName);
				hr = pPropBag->Read(L"Description", &varName, 0);
				if (FAILED(hr))
				{
					hr = pPropBag->Read(L"FriendlyName", &varName, 0);
				}

				if (SUCCEEDED(hr))
				{
					hr = pPropBag->Read(L"FriendlyName", &varName, 0);

					int count = 0;
					char tmp[255] = { 0 };
					while (varName.bstrVal[count] != 0x00 && count < 255)
					{
						tmp[count] = (char)varName.bstrVal[count];
						count++;
					}

					//CStringW s = varName.bstrVal;
					camera_list.push_back(tmp);
				}

				pPropBag->Release();
				pPropBag = NULL;
				pMoniker->Release();
				pMoniker = NULL;

				deviceNum++;
			}

			pDevEnum->Release();
			pDevEnum = NULL;
			pEnum->Release();
			pEnum = NULL;
		}
	}

	return camera_list;
}
#endif
