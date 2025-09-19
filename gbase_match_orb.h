#ifndef __EAOSOFT_JETLEEX_BASE_MATCH_ORB_20221203_104078_HXX__
#define __EAOSOFT_JETLEEX_BASE_MATCH_ORB_20221203_104078_HXX__
#pragma once
#include <iostream>
#include <opencv2/core/core.hpp>
#include <opencv2/features2d/features2d.hpp>
#include <opencv2/highgui/highgui.hpp>

//#define _USED_JETMD5_
#ifdef _USED_JETMD5_
#include "JetMD5.h"
#endif // _USED_JETMD5_
//**********************************************************************************************
#define ORB_FEATURES_MAX				1024
//**********************************************************************************************

/*
ChatGPT say;
ORB和SSIM是用于图像相似度计算的两种不同的方法，它们各自具有不同的优势和适用场景。

ORB是一种特征点匹配的方法，它可以通过检测图像中的关键点并计算这些关键点的描述符来进行图像匹配。
	ORB方法适用于相对小的图像匹配任务，比如拍摄相机校准或基于特征点的物体识别。

SSIM是结构相似性指数，它比ORB更适合于全图像相似度比较，尤其是在涉及到压缩和失真等情况时。
	SSIM基于亮度、对比度和结构三个因素来计算两个图像之间的相似度，因此可以提供更准确的结果。

因此，具体使用哪个方法取决于你所面临的具体问题。如果你需要比较两幅图像的全局相似度，
	SSIM可能更适合；如果你需要进行特征点匹配，ORB则可能更为适合。
*/
class GMRCMatchORB
{
public:
	GMRCMatchORB();
	~GMRCMatchORB();
public:
	virtual int						OnInitialize(std::string sImageFileName);
	virtual void					OnUninitialize();
	cv::Mat							GetUserDescriptors() { return m_oUserDescriptors; };
public:
	/* 关键点数组，用于存放图像的关键点，数组元素是KeyPoint类型 */
	static std::vector<std::vector<cv::DMatch>>	m_oKnnMatches;
	static std::vector<cv::KeyPoint>			m_oUserKeypointsA;
	static std::vector<cv::KeyPoint>			m_oUserKeypointsB;
	static std::vector<cv::DMatch>				m_oMatches;
protected:
	/* 创建图像的描述子，类型是Mat类型 */
	cv::Ptr<cv::ORB>				m_orb;
	cv::Mat							m_oUserDescriptors;
	cv::Mat							m_oUserFrame;
public:
	int								computeDescriptor(cv::Mat& oFrame, cv::Mat& oDescriptors);
	int								computeDescriptor(std::string sImageFileName, cv::Mat& oDescriptors);
	int								computeDescriptor(cv::Mat& oFrame, std::vector<cv::KeyPoint>& oKeypoints, cv::Mat& oDescriptors);
	int								computeDescriptor(std::string sImageFileName, std::vector<cv::KeyPoint>& oKeypoints, cv::Mat& oDescriptors);

	int								computeDescriptor2File(std::string sImageFileName, std::string sDescriptorFileName="");
	int								computeDescriptor2File(cv::Mat& oFrame, std::string sDescriptorFileName);
public:
	double							GetImageSimilarity(std::string sImageA, std::string sImageB);
	double							GetImageSimilarity(cv::Mat oFrameA, cv::Mat oFrameB);
public:
	static double					GetDescriptorSimilarity(cv::Mat& oDescriptorsA, cv::Mat& oDescriptorsB);
	static double					GetDescriptorSimilarity(std::string sDescriptorFileA, std::string sDescriptorFileB);
public:
	static int						MatSaveBinaryFile(std::string sDescriptorFileName, cv::Mat& oDescriptors, std::string sImageFileName="");
	static int						MatSaveBinaryFile(std::string sDescriptorFileName, cv::Mat& oDescriptors, cv::Mat& oFrame);
	static int						MatLoadBinaryFile(std::string sFileName, cv::Mat& oDescriptors);
	static cv::Mat					MatLoadBinaryFile(std::string sFileName);

};

#endif // !__EAOSOFT_JETLEEX_BASE_MATCH_ORB_20221203_104078_HXX__

