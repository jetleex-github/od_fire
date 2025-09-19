#ifndef __EAOSOFT_JETLEEX_BASE_IMAGE_ENHANCEMENT_20221214_084878_HXX__
#define __EAOSOFT_JETLEEX_BASE_IMAGE_ENHANCEMENT_20221214_084878_HXX__

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui_c.h>

class GMRCImageEnhancement
{
public:
	GMRCImageEnhancement() {};
	~GMRCImageEnhancement() {};
public:
	static void colorEnhancement(cv::Mat &src, cv::Mat &dst, int filter=1);
public:
	static void SaturationEnhancement(cv::Mat &src, cv::Mat &dst);/* 饱和度增强 */
public://与主观感知一致的算法有：Brenner、Tenengrad、Laplacian、SMD2、Energy、JPEG、JPEG2
	static double GetDefinitionTenengrad(cv::Mat &src);/* Tenengrad梯度方法利用Sobel算子分别计算水平和垂直方向的梯度，同一场景下梯度值越高，图像越清晰 */
	static double GetDefinitionLaplacian(cv::Mat &src);/* Laplacian梯度,数据越大，图像越清晰 */
	static double GetDefinitionVariance(cv::Mat &src);/* 图像灰度数据的方差来衡量图像的清晰度，方差越大，表示清晰度越好。 */
	static double GetDefinitionBrenner(cv::Mat &src);
	static double GetDefinitionSMD(cv::Mat &src);
	static double GetDefinitionSMD2(cv::Mat &src);
	static double GetDefinitionEnergyGradient(cv::Mat &image);
	static double GetDefinitionEAV(cv::Mat &image);

	static void ComputBlurIQA(cv::Mat &src, float &blur_mean, float &blur_ratio);/* 模糊检测  */
	static void ComputeNoiseIQA(cv::Mat &gray_img, float &noise_mean, float &noise_ratio);/* 噪点检测 */
	static double IQABlurNoise(cv::Mat &image);/* 对模糊和噪声进行无参考图像质量评估   */

public:
	static double XVideoDefRto(cv::Mat frame);/* 失焦检测 */
	static void   XVideoColorException(cv::Mat InputImg, float& cast, float& da, float& db);/* 色偏检测 */
	static void   XVideoBrightnessException(cv::Mat InputImg, float& cast, float& da);/*  亮度检测 */

public:/* 图像花屏检测 */
	static double calculateSharpnessScore(cv::Mat& image);/* 计算了图像的清晰度评分 */
	static double calculateNoiseLevel(cv::Mat image);/* 计算了图像的噪声水平 */

	static bool isImageFaulty(const cv::Mat& image, const double stddevThreshold=10.0);/* 图像对比度判断是否花屏 */
	static double calculatePSNR(const cv::Mat& original, const cv::Mat& compressed);/* 比较原始图像和失真图像之间的差异 */
	static double calculateDynamicRangeThreshold(const cv::Mat& image);/* 动态范围判断是否花屏 */
	static double calculateSSIM(const cv::Mat& image, cv::Mat& referenceImage);/* 结构相似性指数判断是否花屏 */
public:
	static double SVRBlockDetect(const cv::Mat &srcImg);/* 遮挡检测 */
	static double SVRSignalDetect(const cv::Mat &srcImg);/* 信号丢失检测 */
	static double SVRBrightnessDetect(const cv::Mat &srcImg);/* 亮度异常检测 */
	static double SVRSnowNoiseDetect(const cv::Mat &srcImg);/* 雪花噪声检测 */
	static double SVRSharpnessDetect(const cv::Mat &srcImg);/* 模糊检测(清晰度检测) */
	static int    SVRJitterDetect(const cv::Mat &srcImg, const cv::Mat &srcImgRef, double &x, double &y);/* 画面抖动检测 */
	static double SVRCameraMoveDetect(const cv::Mat &srcImg, const cv::Mat &srcImgRef, double &x, double &y);/* 摄像机移动检测 */


public:
	// 计算窗宽窗位
	static void computeWindowLevelWidth(const cv::Mat& img, double& windowLevel, double& windowWidth, double lowPercentile = 5, double highPercentile = 95);
	// 应用窗宽窗位到图像
	static cv::Mat applyWindowLevelWidth(const cv::Mat& img, double windowLevel, double windowWidth);

public://Create by jetleex 2024-10-22图像增强
	
	//多尺度对比度x射线图像增强算法
	static int	 DoMSCE(cv::Mat& src,cv::Mat& dst, int numLevels = 5/*金字塔的层数*/);
	static cv::Mat DoMSCE_enhanceContrast(const cv::Mat& img);// 对图像进行局部对比度增强（如直方图均衡化）
	
	//低照度图像的多尺度对比度x射线图像增强算法
	static int	 DoMSCE_CLAHE(cv::Mat& src, cv::Mat& dst, int numLevels = 5/*金字塔的层数*/,int nGridSize=8);
	static cv::Mat DoMSCE_applyCLAHE(const cv::Mat& img,int nGridSize=8);
	
	//多尺度MSR(Multi-Scale Retinex)多尺度Retinex算法
	static int DoMSR(cv::Mat& src, cv::Mat& dst);
	static cv::Mat DoMSR_singleScaleRetinex(const cv::Mat& img, int sigma);// 单尺度Retinex (SSR) 实现
	static cv::Mat DoMSR_multiScaleRetinex(const cv::Mat& img, const std::vector<int>& sigmas, const std::vector<float>& weights);// 多尺度Retinex (MSR) 实现

	//MSRCR(Multi-Scale Retinex with Color Restoration)具有色彩恢复的多尺度Retinex算法
	static int DoMSRCR(cv::Mat& src, cv::Mat& dst);
	static cv::Mat DoMSRCR_singleScaleRetinex(const cv::Mat& img, int sigma);
	static cv::Mat DoMSRCR_multiScaleRetinex(const cv::Mat& img, const std::vector<int>& sigmas, const std::vector<float>& weights);
	static cv::Mat DoMSRCR_colorRestoration(const cv::Mat& img);// 色彩恢复项计算

public://现频域滤波增强的示例代码。将图像从空间域转换到频域，应用高通滤波器，然后再转换回空间域以增强图像清晰度。
	static void shiftDFT(cv::Mat& dft);
	static void highPassFilter(cv::Mat& inputImage, cv::Mat& outputImage, int radius);

public://基于多尺度对比度的X射线图像增强算法
	static std::vector<cv::Mat> DoXX_imageDecomposition(const cv::Mat& inputImage);
	static cv::Mat				DoXX_curveAdjustment(const cv::Mat& inputImage);
	static cv::Mat				DoXX_reconstructImage(const cv::Mat& logImage, const cv::Mat& detailImage);
	static cv::Mat				DoXX_enhanceDetails(const std::vector<cv::Mat>& decomposedImages);
	static cv::Mat				DoXX_logTransform(const cv::Mat& inputImage);
	static int					DoXX_Main(cv::Mat& inputImage, cv::Mat& outputImage);
};
#endif // !__EAOSOFT_JETLEEX_BASE_IMAGE_ENHANCEMENT_20221214_084878_HXX__
