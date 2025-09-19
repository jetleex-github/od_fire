#include "stdafx.h"
#include "gbase_match_orb.h"
#include "gbase_log.h"
extern GMRCSystemLog							m_oLog;
#ifdef _WINDOWS
#if _MSC_VER
#define snprintf _snprintf
#endif
#else
#endif
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
/*
滤波算法关键点:
高频 = 目标像素跟周边像素相差比较大的信息；
低频 = 目标像素跟周边像素相差不大的信息；
低通滤波 = 模糊；
高通滤波 = 锐化；


高斯滤波

	核心词汇：柔和
	核心效果：降噪柔和，平滑图像柔和，保留边缘。
	核心参数：sigma
	sigma的取值决定了高斯函数的宽度，即数据的离散程度。
	当sigma较小时，高斯函数的中心系数较大，而周围的系数较小，这使得高斯滤波器对图像的平滑效果不明显，可能会导致图像细节的丢失；
	当sigma较大时，高斯函数的各个系数相差不大，类似于均值模板，对图像的平滑效果比较明显，同时可更好地保留细节信息。


均值滤波**

核心词汇：降噪
核心效果：高效降噪，会使边缘变得模糊。

中值滤波

核心词汇：边缘
核心效果：滤除脉冲噪声与椒盐噪声，保留边缘。不适合大面积连续的噪声去除，图像会变得模糊。


Sobel滤波

核心词汇：梯度
核心效果：计算像素点强度的梯度，从而找到像素点灰度值变化最快的方向以及变化率。主要用于边缘检测。
*/
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@//**********************************************************************************************
//#define ORB_FEATURES_MAX				1024
//std::vector<cv::KeyPoint>				m_oEAOSoftMatchORBKeypoints_20221206132678(ORB_FEATURES_MAX);//
//std::vector<cv::KeyPoint>				m_oEAOSoftMatchORBKeypoints_20221206132679(ORB_FEATURES_MAX);//
//std::vector<std::vector<cv::DMatch>>	m_oEAOSoftMatchORB2022126191878(ORB_FEATURES_MAX, std::vector<cv::DMatch>(2));
std::vector<std::vector<cv::DMatch>>	GMRCMatchORB::m_oKnnMatches(ORB_FEATURES_MAX, std::vector<cv::DMatch>(2));
std::vector<cv::KeyPoint>				GMRCMatchORB::m_oUserKeypointsA(ORB_FEATURES_MAX);
std::vector<cv::KeyPoint>				GMRCMatchORB::m_oUserKeypointsB(ORB_FEATURES_MAX);
std::vector<cv::DMatch>					GMRCMatchORB::m_oMatches(ORB_FEATURES_MAX);
//**********************************************************************************************
GMRCMatchORB::GMRCMatchORB()
{
	m_orb = cv::ORB::create(ORB_FEATURES_MAX);
}
GMRCMatchORB::~GMRCMatchORB()
{
}
int GMRCMatchORB::OnInitialize(std::string sImageFileName)
{
	if (sImageFileName.size() < 1)
		return 0;
	m_oUserFrame = cv::imread(sImageFileName);
	
	return computeDescriptor(m_oUserFrame, m_oUserKeypointsA, m_oUserDescriptors);
}
void GMRCMatchORB::OnUninitialize()
{
}
double GMRCMatchORB::GetImageSimilarity(cv::Mat oFrameA, cv::Mat oFrameB)
{
	
	std::vector<cv::DMatch>					oGoodMatches;
	cv::BFMatcher							oMatcher(cv::NORM_HAMMING);
	cv::Mat									oDescriptorsA, oDescriptorsB;
	double									dist,min_dist = 10000000, max_dist = 0;/* 定义距离 */
	int										n;

	try
	{
		if (oFrameA.empty() || oFrameB.empty())
			return -1;
		m_oUserKeypointsA.clear();
		m_oUserKeypointsB.clear();
		if (computeDescriptor(oFrameA, m_oUserKeypointsA, oDescriptorsA) < 1)
			return -2;
		if (computeDescriptor(oFrameB, m_oUserKeypointsB, oDescriptorsB) < 1)
			return -3;
		m_oKnnMatches.clear();
		m_oMatches.clear();
		oMatcher.match(oDescriptorsA, oDescriptorsB, m_oMatches);
		oMatcher.knnMatch(oDescriptorsA, oDescriptorsB, m_oKnnMatches, 2);
		for (n = 0; n < m_oMatches.size(); n++)
		{
			dist = m_oMatches[n].distance;
			if (dist < min_dist) min_dist = dist;
			if (dist > max_dist) max_dist = dist;
		}
		for (n = 0; n < m_oMatches.size(); ++n)
		{
			//当描述子之间的距离大于两倍的最小距离时,即认为匹配有误.但有时候最小距离会非常小,设置一个经验值30作为下限.
			if (m_oMatches[n].distance <= (std::max)(2 * min_dist, 30.0))
				oGoodMatches.push_back(m_oMatches[n]);
		}
		dist = 0;
		for (n = 0; n < m_oKnnMatches.size(); n++)
		{
			if (m_oKnnMatches[n][0].distance < 0.75 * m_oKnnMatches[n][1].distance)
				dist++;
		}
	}
	catch (cv::Exception& ocvexp)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"failed,%s",  ocvexp.what());
		return -999999;
	}
	catch (std::exception& stdexp)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)" failed,%s", stdexp.what());
		return -999998;
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"failed,unknow...");
		return -999997;
	}
	return (oGoodMatches.size()*1.0) / (m_oMatches.size());
}
double GMRCMatchORB::GetImageSimilarity(std::string sImageA, std::string sImageB)
{
	return GetImageSimilarity(cv::imread(sImageA), cv::imread(sImageB));
}
int GMRCMatchORB::computeDescriptor(cv::Mat& oFrame, std::vector<cv::KeyPoint>& oKeypoints, cv::Mat& oDescriptors)
{
	if (oFrame.empty())
		return -1;
	try
	{
		m_orb->detect(oFrame, oKeypoints);
		if (oKeypoints.size() < 1)
			return 0;
		m_orb->compute(oFrame, oKeypoints, oDescriptors);
		return oKeypoints.size();
	}
	catch (cv::Exception& ocvexp)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"failed,%s", ocvexp.what());
		return -999999;
	}
	catch (std::exception& stdexp)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)" failed,%s", stdexp.what());
		return -999998;
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"failed,unknow...");
		return -999997;
	}
	return -2;
}
int	GMRCMatchORB::computeDescriptor(std::string sImageFileName, cv::Mat& oDescriptors)
{
	if (sImageFileName.empty())
		return -1;
	cv::Mat oFrame = cv::imread(sImageFileName.data());
	return computeDescriptor(oFrame, oDescriptors);
}
int GMRCMatchORB::computeDescriptor(cv::Mat& oFrame, cv::Mat& oDescriptors)
{
	if (oFrame.empty())
		return -1;
	try
	{
		m_oUserKeypointsB.clear();
		m_orb->detect(oFrame, m_oUserKeypointsB);
		if (m_oUserKeypointsB.size() < 1)
			return 0;
		m_orb->compute(oFrame, m_oUserKeypointsB, oDescriptors);
		return m_oUserKeypointsB.size();
	}
	catch (cv::Exception& ocvexp)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"failed,%s", ocvexp.what());
		return -999999;
	}
	catch (std::exception& stdexp)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)" failed,%s", stdexp.what());
		return -999998;
	}
	catch (...)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"failed,unknow...");
		return -999997;
	}
	return -2;
}
int  GMRCMatchORB::computeDescriptor(std::string sImageFileName, std::vector<cv::KeyPoint>& oKeypoints, cv::Mat& oDescriptors)
{
	cv::Mat oFrame = cv::imread(sImageFileName);
	return computeDescriptor(oFrame, oKeypoints, oDescriptors);
}

#include <fstream>

/**
	 * 保存mat头的关键信息
	 */
typedef struct _tgaSEAOMatHeader
{
	char	sMark[64];
	char	sType[40];
	char	sFileMD5[40];
	char	sDataMD5[40];
	double	dblCreateTime;
	int		rows;//行数
	int		cols;//列数
	int		type;//类型
	int		flags;
	int		dims;
	int		size;//body size
	char	sReserve[40];
} SEAOMatHeader;

int  GMRCMatchORB::MatSaveBinaryFile(std::string sFileName, cv::Mat& oDescriptors, std::string sImageFileName)
{
	SEAOMatHeader	oHead;


	if (oDescriptors.empty() || sFileName.empty())
		return -1;
	memset(&oHead,0,sizeof(oHead));
	#ifdef _USED_JETMD5_
	if (sImageFileName.size() > 0)
	{
		CJetMD5			oMD5;

		oMD5.UpdateFile(sFileName.data());
		oMD5.Finalize();oMD5.GetDigestInHex(oHead.sFileMD5);
	}
	#endif
	std::ofstream out(sFileName, std::ios::binary);
	if (!out.is_open())
		return -2;
	strcpy(oHead.sMark,"EAOSoft JetLeeX");
	strcpy(oHead.sType, "ORB OpenCV::Mat Descriptor");
	oHead.cols = oDescriptors.cols;
	oHead.rows = oDescriptors.rows;
	oHead.type = oDescriptors.type();
	oHead.dims = oDescriptors.dims;
	oHead.flags= oDescriptors.flags;
	oHead.size = oDescriptors.rows * oDescriptors.cols * oDescriptors.elemSize();
	oHead.dblCreateTime = GMRCSystemLog::OnTickCount();
#ifdef _USED_JETMD5_
	int nSize = oHead.size;
	if (nSize > 1024)nSize = 1024;
	if (nSize > 0)
	{
		CJetMD5			oMD5;
		if (oMD5.Update(oDescriptors.data, nSize) > 0)
		{
			oMD5.Finalize();
			oMD5.GetDigestInHex(oHead.sDataMD5);
		}
	}
#endif
	//写入Mat头
	out.write((char *)&oHead, sizeof(oHead));

	//写入数据
	out.write((char *)oDescriptors.data, oDescriptors.rows * oDescriptors.cols * oDescriptors.elemSize());

	out.flush();
	out.close();
	return 1;
}
int  GMRCMatchORB::MatSaveBinaryFile(std::string sFileName, cv::Mat& oDescriptors, cv::Mat& oFrame)
{
	SEAOMatHeader	oHead;


	if (oDescriptors.empty() || sFileName.empty())
		return -1;
	memset(&oHead, 0, sizeof(oHead));
#ifdef _USED_JETMD5_
	if (!oFrame.empty())
	{
		CJetMD5			oMD5;
		unsigned int	nSize;

		nSize = oFrame.rows*oFrame.cols*oFrame.elemSize();
		if (nSize > 1024)nSize = 1024;
		oMD5.Update(oFrame.data, nSize);
		oMD5.Finalize(); oMD5.GetDigestInHex(oHead.sFileMD5);
	}
#endif
	std::ofstream out(sFileName, std::ios::binary);
	if (!out.is_open())
		return -2;
	strcpy(oHead.sMark, "EAOSoft JetLeeX");
	strcpy(oHead.sType, "ORB OpenCV::Mat Descriptor");
	oHead.cols = oDescriptors.cols;
	oHead.rows = oDescriptors.rows;
	oHead.type = oDescriptors.type();
	oHead.dims = oDescriptors.dims;
	oHead.flags = oDescriptors.flags;
	oHead.size = oDescriptors.rows * oDescriptors.cols * oDescriptors.elemSize();
	oHead.dblCreateTime = GMRCSystemLog::OnTickCount();
#ifdef _USED_JETMD5_
	int nSize = oHead.size;
	if (nSize > 1024)nSize = 1024;
	if (nSize > 0)
	{
		CJetMD5			oMD5;
		if (oMD5.Update(oDescriptors.data, nSize) > 0)
		{
			oMD5.Finalize();
			oMD5.GetDigestInHex(oHead.sDataMD5);
		}
	}
#endif
	//写入Mat头
	out.write((char *)&oHead, sizeof(oHead));

	//写入数据
	out.write((char *)oDescriptors.data, oDescriptors.rows * oDescriptors.cols * oDescriptors.elemSize());

	out.flush();
	out.close();
	return 1;
}
int GMRCMatchORB::MatLoadBinaryFile(std::string sFileName, cv::Mat& oDescriptors)
{
	SEAOMatHeader	oHead;
	
	if (sFileName.empty())
		return -1;
	memset(&oHead, 0, sizeof(oHead));
	std::ifstream in(sFileName, std::ios::binary);
	if (!in.is_open())
		return -2;
	in.read((char *)&oHead, sizeof(oHead));
	//初始化一个Mat
	oDescriptors= cv::Mat(oHead.rows, oHead.cols, oHead.type);

	//写入数据
	in.read((char *)oDescriptors.data, oDescriptors.rows * oDescriptors.cols * oDescriptors.elemSize());

	in.close();
	return 1;
}
cv::Mat	GMRCMatchORB::MatLoadBinaryFile(std::string sFileName)
{
	SEAOMatHeader	oHead;
	if (sFileName.empty())
		return cv::Mat();
	memset(&oHead, 0, sizeof(oHead));
	std::ifstream in(sFileName, std::ios::binary);
	if (!in.is_open())
		return cv::Mat();
	in.read((char *)&oHead, sizeof(oHead));
	//初始化一个Mat
	cv::Mat mat = cv::Mat(oHead.rows, oHead.cols, oHead.type);

	//写入数据
	in.read((char *)mat.data, mat.rows * mat.cols * mat.elemSize());

	in.close();
	return mat;
}
double GMRCMatchORB::GetDescriptorSimilarity(cv::Mat& oDescriptorsA, cv::Mat& oDescriptorsB)
{
	if (oDescriptorsA.empty() || oDescriptorsB.empty())
		return -1;
	cv::BFMatcher							oMatcher(cv::NORM_HAMMING);
	double									dblDist = 0.0;
	int										n;

	m_oKnnMatches.clear();
	oMatcher.knnMatch(oDescriptorsA, oDescriptorsB, m_oKnnMatches, 2);
	if (m_oKnnMatches.size() < 1)
		return -2;
	for (n = 0; n < m_oKnnMatches.size(); n++)
	{
		if (m_oKnnMatches[n][0].distance < 0.75 * m_oKnnMatches[n][1].distance)
			dblDist++;
	}
	return dblDist / (m_oKnnMatches.size()* 1.0);
}
double GMRCMatchORB::GetDescriptorSimilarity(std::string sDescriptorFileA, std::string sDescriptorFileB)
{
	cv::Mat oDescriptorsA = GMRCMatchORB::MatLoadBinaryFile(sDescriptorFileA);
	cv::Mat oDescriptorsB = GMRCMatchORB::MatLoadBinaryFile(sDescriptorFileB);
	if (oDescriptorsB.empty() || oDescriptorsA.empty())
		return -1;
	return GMRCMatchORB::GetDescriptorSimilarity(oDescriptorsA,oDescriptorsB);
}
int GMRCMatchORB::computeDescriptor2File(std::string sImageFileName, std::string sDescriptorFileName)
{
	cv::Mat oMat = cv::imread(sImageFileName);
	if (sDescriptorFileName.size() < 1)
		sDescriptorFileName = sImageFileName+ ".mdesc";
	return computeDescriptor2File(oMat, sDescriptorFileName);
}
int GMRCMatchORB::computeDescriptor2File(cv::Mat& oFrame, std::string sDescriptorFileName)
{
	if (oFrame.empty()|| sDescriptorFileName.empty())
		return -1;
	cv::Mat						oDescriptors;

	m_oUserKeypointsB.clear();
	if (computeDescriptor(oFrame, m_oUserKeypointsB, oDescriptors) < 0)
		return -2;
	return MatSaveBinaryFile(sDescriptorFileName, oDescriptors, oFrame);
}
