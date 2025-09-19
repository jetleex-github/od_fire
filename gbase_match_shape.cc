#include "stdafx.h"
#include <stdio.h>
#include "gbase_match_shape.h"
#ifdef _WINDOWS
#include <SystemLog.h>
extern CSystemLog								m_oGELog;
#if _MSC_VER
#define snprintf _snprintf
#endif
#else
//#include "gbase_log.h"
//extern GMRCSystemLog							m_oLog;
#endif
//https://www.w3cschool.cn/opencv/opencv-ot3a28u5.html
/*
image：	待匹配的源图像
templ：	模板图像
result：保存结果的矩阵，我们可以通过minMaxLoc() 确定结果矩阵的最大值和最小值的位置.
　　		minMaxLoc()函数：查找全局最小和最大稀疏数组元素并返回其值及其位置
　　void minMaxLoc(const SparseMat& a, double* minVal,double* maxVal, int* minIdx=0, int* maxIdx=0);
a: 匹配结果矩阵
&minVal 和 &maxVal: 在矩阵 result 中存储的最小值和最大值
&minLoc 和 &maxLoc: 在结果矩阵中最小值和最大值的坐标.

method ：模板匹配的算法
　　有以下六种：
　　enum { TM_SQDIFF=0, TM_SQDIFF_NORMED=1, TM_CCORR=2, TM_CCORR_NORMED=3, TM_CCOEFF=4, TM_CCOEFF_NORMED=5 };
TM_SQDIFF，TM_SQDIFF_NORMED匹配数值越低表示匹配效果越好，其它四种反之。
TM_SQDIFF_NORMED，TM_CCORR_NORMED，TM_CCOEFF_NORMED是标准化的匹配，得到的最大值，最小值范围在0~1之间，其它则需要自己对结果矩阵归一化。
不同的方法会得到差异很大的结果，可以通过测试选择最合适的方法。
*/
GMRCMatchShape::GMRCMatchShape()
{
	m_dblMinMatch = 0.01;
	memset(m_strErrorText,0,sizeof(m_strErrorText));
}
GMRCMatchShape::~GMRCMatchShape()
{
}
#ifdef _WINDOWS
//HBitmap 转Mat
BOOL GMRCMatchShape::HBitmapToMat(HBITMAP& _hBmp, cv::Mat& _mat)

{
	BITMAP bmp;
	GetObject(_hBmp, sizeof(BITMAP), &bmp);
	int nChannels = bmp.bmBitsPixel == 1 ? 1 : bmp.bmBitsPixel / 8;
	int depth = bmp.bmBitsPixel == 1 ? IPL_DEPTH_1U : IPL_DEPTH_8U;
	cv::Mat v_mat;
	v_mat.create(cvSize(bmp.bmWidth, bmp.bmHeight), CV_MAKETYPE(CV_8U, nChannels));
	GetBitmapBits(_hBmp, bmp.bmHeight*bmp.bmWidth*nChannels, v_mat.data);
	_mat = v_mat;
	return TRUE;
}

//Mat 转HBitmap
BOOL GMRCMatchShape::MatToHBitmap(HBITMAP& _hBmp, cv::Mat& _mat)
{
	//MAT类的TYPE=（nChannels-1+ CV_8U）<<3
	int nChannels = (_mat.type() >> 3) - CV_8U + 1;
	int iSize = _mat.cols*_mat.rows*nChannels;
	_hBmp = CreateBitmap(_mat.cols, _mat.rows, 1, nChannels * 8, _mat.data);
	return TRUE;
}
#endif
void GMRCMatchShape::OnEAOSoftNormalFrameRect(cv::Rect& xRC, int nWidth, int nHeight)
{
	if (xRC.x < 0 || xRC.x >= nWidth)xRC.x = 0;
	if (xRC.y < 0 || xRC.y >= nHeight)xRC.y = 0;

	if ((xRC.x + xRC.width) >= nWidth)xRC.width = nWidth - xRC.x;
	if ((xRC.y + xRC.height) >= nHeight)xRC.height = nHeight - xRC.y;
}
cv::Mat GMRCMatchShape::EAOImageRotate(cv::Mat& src, double angle,bool bNOTCropping/* 不裁剪 */)
{
	cv::Mat dst;//目标图像
	if (bNOTCropping)
	{
		cv::Size src_sz = src.size();
		cv::Size src_ext_sz = src.size();
		src_ext_sz.height = src_ext_sz.width;
		cv::Mat src_ext = cv::Mat::zeros(src_ext_sz, CV_8UC3);;//扩充后的原图像

		cv::Mat tempRoi(src_ext, cv::Rect(0, (src_sz.width - src_sz.height) / 2, src.cols, src.rows));
		src.copyTo(tempRoi);

		cv::Size dst_sz(src_ext_sz.width, src_ext_sz.height);

		cv::Point center = cv::Point(src_ext.cols / 2, src_ext.rows / 2);//旋转中心
		cv::Mat rot_mat = cv::getRotationMatrix2D(center, angle, 1.0);//获得仿射变换矩阵

		cv::warpAffine(src_ext, dst, rot_mat, dst_sz);
	}
	else
	{
		cv::Size src_sz = src.size();
		cv::Size dst_sz(src_sz.width, src_sz.height);

		cv::Point center = cv::Point(src.cols / 2, src.rows / 2);//旋转中心
		cv::Mat rot_mat = cv::getRotationMatrix2D(center, angle, 1.0);//获得仿射变换矩阵

		cv::warpAffine(src, dst, rot_mat, dst_sz);
	}
	return dst;
}

void GMRCMatchShape::EAONormalizeRotatedRect(cv::RotatedRect& oRC)
{
	if (oRC.size.width > oRC.size.height)
	{
		oRC.angle = oRC.angle + 90.0f;
		int tm = oRC.size.width;
		oRC.size.width = oRC.size.height;
		oRC.size.height = tm;
	}
	/*
	//经验值
	if (0 < abs(oRC.angle) && abs(oRC.angle) <= 45)  //逆时针
		oRC.angle = oRC.angle;
	else if (45 < abs(oRC.angle) && abs(oRC.angle) < 90) //顺时针
		oRC.angle = 90 - abs(oRC.angle);
	*/
}
cv::Mat GMRCMatchShape::EAOImageCutoutRotatedRect(cv::Mat& oFrame, cv::RotatedRect mr)
{
	cv::Size	si = mr.size;
	float		angle = 0.0;
	/*
	//经验值
	if (0< abs(angle) && abs(angle)<=45)  //逆时针
	  angle = angle;
	else if (45< abs(angle) && abs(angle)<90) //顺时针
	  angle = 90 -  abs(angle);


	  //旋转校正
		float angle_rotation;
		if ((box.size.width / box.size.height) < 1)
			angle_rotation = 90 + box.angle;//正数，逆时针旋转
		else
			angle_rotation = box.angle; //负数，顺时针旋转
		https://blog.csdn.net/weixin_40647819/article/details/80884594
	*/
	
	if (mr.size.width <= mr.size.height)
	{
		angle = mr.angle + 90;
		int tm = si.width;
		si.width = si.height;
		si.height = tm;
	}
	else
	{
		angle = mr.angle;
	}
	
	cv::Mat rotmat = getRotationMatrix2D(mr.center, angle, 1);
	cv::Mat deal_img;

	warpAffine(oFrame, deal_img, rotmat, oFrame.size(), CV_INTER_CUBIC);


	cv::Mat rRect;
	getRectSubPix(deal_img, si, mr.center, rRect);
	//imshow("截取的矩形区域", rRect);
	return rRect;
}
cv::Mat GMRCMatchShape::EAOImageWarpQuadrangle(const cv::Mat & img, cv::RotatedRect mr)
{
	//std::vector<cv::Point2f>	quadrangle;
	cv::Size					wrap_size= mr.size;

	cv::Point2f point_dst[4], point_src[4];
	//for (int j = 0; j < 4; j++) point_src[j] = quadrangle[j];
	mr.points(point_src);

	point_dst[0] = (cv::Point2f(0, 0));
	point_dst[1] = cv::Point2f(0.f, static_cast<float>(wrap_size.height - 1));
	point_dst[2] = cv::Point2f(static_cast<float>(wrap_size.width - 1), static_cast<float>(wrap_size.height - 1));
	point_dst[3] = cv::Point2f(static_cast<float>(wrap_size.width - 1), 0.f);


	cv::Mat M = getPerspectiveTransform(point_src, point_dst);
	cv::Mat out;
	cv::warpPerspective(img, out, M, wrap_size, cv::INTER_LINEAR);
	return out;
}
//两条直线间的夹角
double GMRCMatchShape::getLinesAngle(cv::Point pt1, cv::Point pt0, cv::Point pt2)
{
	double dx1 = (pt1.x - pt0.x);
	double dy1 = (pt1.y - pt0.y);
	double dx2 = (pt2.x - pt0.x);
	double dy2 = (pt2.y - pt0.y);
	double angle_line = (dx1*dx2 + dy1 * dy2) / sqrt((dx1*dx1 + dy1 * dy1)*(dx2*dx2 + dy2 * dy2) + 1e-10);
	double a = 0;
	if (pt2.y > pt1.y)
		a = acos(angle_line) * 180.0 / 3.141592653;
	else//if (pt2.y <= pt1.y)
		a = acos(angle_line) * 180.0 / 3.141592653 * (-1);

	cv::Point linefirst = cv::Point(pt1.x - pt0.x, pt1.y - pt0.y);
	cv::Point linesecond = cv::Point(pt2.x - pt0.x, pt2.y - pt0.y);
	bool isClockwise = (linefirst.x * linesecond.y - linesecond.x * linefirst.y) < 0;
	if (isClockwise)
		a = 360 - a;
	return a;
}
//两点间距离公式
double GMRCMatchShape::getDistance(cv::Point pointO, cv::Point pointA)
{
	double distance;
	distance = powf((pointO.x - pointA.x), 2) + powf((pointO.y - pointA.y), 2);
	distance = sqrtf(distance);
	return distance;
}

int GMRCMatchShape::OnInitialize(std::string sImageFileName, int  mode/*cv::RETR_EXTERNAL */,int  method)
{
	cv::Mat oGray;
	
	m_oSRCFrame = cv::imread(sImageFileName,cv::IMREAD_COLOR);
	if (m_oSRCFrame.empty())
		return 0;
	//GMRCMatchShape::odvEAOSoftcvtColor(m_oSRCFrame, oGray, cv::COLOR_BGR2GRAY);
	cv::cvtColor(m_oSRCFrame, oGray, cv::COLOR_BGR2GRAY);
	cv::threshold(oGray, oGray, 0, 255, cv::THRESH_BINARY_INV | CV_THRESH_OTSU);
	//cv::namedWindow("oGray", 0); cv::imshow("oGray", oGray);
	/*
	CV_RETR_EXTERNAL只检测最外围轮廓，包含在外围轮廓内的内围轮廓被忽略
	CV_RETR_LIST	检测所有的轮廓，包括内围、外围轮廓，但是检测到的轮廓不建立等级关系，彼此之间独立，没有等级关系，这就意味着这个检索模式下不存在父轮廓或内嵌轮廓，所以hierarchy向量内所有元素的第3、第4个分量都会被置为-1
	CV_RETR_CCOMP	检测所有的轮廓，但所有轮廓只建立两个等级关系，外围为顶层，若外围内的内围轮廓还包含了其他的轮廓信息，则内围内的所有轮廓均归属于顶层
	CV_RETR_TREE，	检测所有轮廓，所有轮廓建立一个等级树结构。外层轮廓包含内层轮廓，内层轮廓还可以继续包含内嵌轮廓。
	*/
	/*
	CHAIN_APPROX_NONE：	获取每个轮廓的每个像素，相邻的两个点的像素位置差不超过1 
	CHAIN_APPROX_SIMPLE：压缩水平方向，垂直方向，对角线方向的元素，值保留该方向的重点坐标，如果一个矩形轮廓只需4个点来保存轮廓信息 
	*/
	cv::findContours(oGray, m_oContours, m_oHierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE, cv::Point(0, 0));

	// sort contours 
	/* 把外轮廓按照面积排序，把面积大的排前面 */
	std::sort(m_oContours.begin(), m_oContours.end(), OnEAOSoftCompareContourAreas);

	return m_oHierarchy.size();
}
void GMRCMatchShape::OnUninitialize()
{
}
void GMRCMatchShape::EAONormalizeRect(cv::Mat& oImg, cv::Rect& oRC)
{
	if (oImg.empty())
		return;
	if (oRC.empty())
	{
		oRC = cv::Rect(0, 0, oImg.cols, oImg.rows);
		return;
	}
	if (oRC.x < 0)oRC.x = 0;
	if (oRC.y < 0)oRC.y = 0;
	if ((oRC.x + oRC.width) >= oImg.cols)
	{
		if (oRC.width >= oImg.cols)
		{
			oRC.width=oImg.cols;
			oRC.x = 0;
		}
		else
			oRC.x = oImg.cols - oRC.width;
	}
	if ((oRC.y + oRC.height) >= oImg.rows)
	{
		if (oRC.height >= oImg.rows)
		{
			oRC.height = oImg.rows;
			oRC.y = 0;
		}
		else
			oRC.y = oImg.rows - oRC.height;
	}

}
double GMRCMatchShape::OnImageMatch(std::string sImageFileNameA, cv::Rect& oRC0, std::string sImageFileNameB, cv::Rect& oRC1, int method)
{
	cv::Mat oImgA = cv::imread(sImageFileNameA, cv::IMREAD_GRAYSCALE);
	cv::Mat oImgB = cv::imread(sImageFileNameB, cv::IMREAD_GRAYSCALE);
	if(oImgA.empty() || oImgB.empty())
		return -1;
	return OnImageMatch(oImgA, oRC0, oImgB, oRC1, method);
}
double GMRCMatchShape::OnImageMatch(cv::Mat& oImg0, cv::Rect& oRC0, cv::Mat& oImg1, cv::Rect& oRC1, int method)
{

	cv::Point	minLoc, maxLoc;
	double		minVal, maxVal;

	cv::Mat image_matched;
	cv::Mat imgA = oImg0;
	cv::Mat imgB = oImg1;
	try
	{
		if (oImg0.empty() || oImg1.empty())
			return -1;
		if (oImg0.channels() != 1)	cvtColor(oImg0, imgA, cv::COLOR_RGB2GRAY);
		if (oImg1.channels() != 1)	cvtColor(oImg1, imgB, cv::COLOR_RGB2GRAY);

		if (!oRC0.empty() && !oRC1.empty())
		{
			EAONormalizeRect(oImg0, oRC0);
			EAONormalizeRect(oImg1, oRC1);
			imgA = oImg0(oRC0).clone();
			imgB = oImg1(oRC1).clone();
		}
		//模板匹配
		/*
		1、cv::TM_SQDIFF：该方法使用平方差进行匹配，因此最佳的匹配结果在结果为0处，值越大匹配结果越差。
		2、cv::TM_SQDIFF_NORMED：该方法使用归一化的平方差进行匹配，最佳匹配也在结果为0处。
		3、cv::TM_CCORR：相关性匹配方法，该方法使用源图像与模板图像的卷积结果进行匹配，因此，最佳匹配位置在值最大处，值越小匹配结果越差。
		4、cv::TM_CCORR_NORMED：归一化的相关性匹配方法，与相关性匹配方法类似，最佳匹配位置也是在值最大处。
		5、cv::TM_CCOEFF：相关性系数匹配方法，该方法使用源图像与其均值的差、模板与其均值的差二者之间的相关性进行匹配，最佳匹配结果在值等于1处，
						  最差匹配结果在值等于-1处，值等于0直接表示二者不相关。
		6、cv::TM_CCOEFF_NORMED：归一化的相关性系数匹配方法，正值表示匹配的结果较好，负值则表示匹配的效果较差，也是值越大，匹配效果也好。
		*/
		cv::matchTemplate(imgA, imgB, image_matched, method);
		//寻找最佳匹配位置
		cv::minMaxLoc(image_matched, &minVal, &maxVal, &minLoc, &maxLoc);
		if (method == cv::TM_SQDIFF || method == cv::TM_SQDIFF_NORMED)
			return minVal;
		else
			return maxVal;
	}
	catch (std::exception& stdexp)
	{
		/*
		#ifdef _WINDOWS
				m_oGELog.OnLogText(__FUNCTION__, (char*)"failed,%s", stdexp.what());
		#else
				m_oLog.OnLogText(__FUNCTION__, (char*)"failed,%s", stdexp.what());
		#endif
		*/
		//snprintf(m_strErrorText,sizeof(m_strErrorText), stdexp.what());
		return -999998;
	}
	catch (cv::Exception& ocvexp)
	{
		/*
		#ifdef _WINDOWS
				m_oGELog.OnLogText(__FUNCTION__, (char*)"failed,%s",  ocvexp.what());
		#else
				m_oLog.OnLogText(__FUNCTION__, (char*)"failed,%s",  ocvexp.what());
		#endif
		*/
		return -999999;
	}
	return 1;
}
int	GMRCMatchShape::OnFind(cv::Mat& oUserFrame, int method, cv::Point* xminLoc, cv::Point* xmaxLoc)
{
	cv::Point	minLoc, maxLoc;
	cv::Mat		image_matched;
	double		minVal, maxVal;

	if (m_oSRCFrame.empty() || oUserFrame.empty())
		return 0;
	cv::matchTemplate(oUserFrame, m_oSRCFrame, image_matched, method);
	//寻找最佳匹配位置
	cv::minMaxLoc(image_matched, &minVal, &maxVal, &minLoc, &maxLoc);
	if (xminLoc != NULL)
	{
		xminLoc->x = minLoc.x;
		xminLoc->y = minLoc.y;
	}
	if (xmaxLoc != NULL)
	{
		xmaxLoc->x = maxLoc.x;
		xmaxLoc->y = maxLoc.y;
	}
	if (method == cv::TM_SQDIFF || method == cv::TM_SQDIFF_NORMED)
	{
		if (minVal <= m_dblMinMatch)
			return 1;
	}
	else
	{
		if (maxVal >= m_dblMinMatch)
			return 1;
	}
	return 0;
}
int	GMRCMatchShape::OnFind(cv::Mat& oTemplateFrame, cv::Mat& oUserFrame, OUT cv::Rect& oImgSite, double dblMinMatch, int nMethod, double* dblMatchValue)
{
	cv::Point	minLoc, maxLoc;
	cv::Mat		image_matched;
	double		minVal, maxVal;

	if (oTemplateFrame.empty() || oUserFrame.empty())
		return -1;
	if ((nMethod & 0xFF00))
	{
		// 计算图像和模板的Sobel梯度
		cv::Mat grad_img, grad_templ;
		cv::Sobel(oTemplateFrame, grad_img, CV_32F, 1, 0); // x方向梯度
		cv::Sobel(oUserFrame, grad_templ, CV_32F, 1, 0);

		// 归一化
		cv::normalize(grad_img, grad_img, 0, 1, cv::NORM_MINMAX, CV_32F);
		cv::normalize(grad_templ, grad_templ, 0, 1, cv::NORM_MINMAX, CV_32F);

		matchTemplate(grad_img, grad_templ, image_matched, nMethod & 0x00FF);
	}
	else
		cv::matchTemplate(oUserFrame, oTemplateFrame, image_matched, nMethod & 0x00FF);
	//寻找最佳匹配位置
	cv::minMaxLoc(image_matched, &minVal, &maxVal, &minLoc, &maxLoc);
#ifdef _DEBUGx
	cv::imshow("oTemplateFrame", oTemplateFrame);
	cv::circle(oUserFrame, minLoc, 20, cv::Scalar(255, 0, 0),-1);
	cv::circle(oUserFrame, maxLoc, 10, cv::Scalar(0, 255, 0),-1);
	cv::rectangle(oUserFrame, maxLoc,cv::Point(maxLoc.x+oTemplateFrame.cols, maxLoc.y+oTemplateFrame.rows), cv::Scalar(255, 255, 0),5);
	cv::imshow("oUserFrame", oUserFrame);
	cv::waitKey(0);
#endif
	if ((nMethod & 0x00FF) == cv::TM_SQDIFF || (nMethod & 0x00FF) == cv::TM_SQDIFF_NORMED)
	{
		if (dblMatchValue != NULL)*dblMatchValue = minVal;
		if (minVal <= dblMinMatch)
		{
			oImgSite.x = minLoc.x;
			oImgSite.y = minLoc.y;
			oImgSite.width = oTemplateFrame.cols;
			oImgSite.height = oTemplateFrame.rows;
			return 1;
		}
	}
	else
	{
		if (dblMatchValue != NULL)*dblMatchValue = maxVal;
		if (maxVal >= dblMinMatch)
		{
			oImgSite.x = maxLoc.x;
			oImgSite.y = maxLoc.y;
			oImgSite.width = oTemplateFrame.cols;
			oImgSite.height = oTemplateFrame.rows;
			return 1;
		}
	}
	return 0;
}
int	GMRCMatchShape::OnMatch(cv::Mat& oImg0, cv::Mat& oImg1)
{
	double	dblTotal, dblMatch;
	int		n,nCount;

	std::vector<std::vector<cv::Point>> contoursA;
	std::vector<std::vector<cv::Point>> contoursB;
	std::vector<cv::Vec4i>				hierarchyA;
	std::vector<cv::Vec4i>				hierarchyB;

	if (oImg0.empty() || oImg1.empty())
		return 999999;
	dblMatch = dblTotal = 0.0;
	nCount = 0;
	OnReadContour(oImg0, contoursA, hierarchyA);
	OnReadContour(oImg1, contoursB, hierarchyB);
	nCount = contoursA.size();
	if (nCount > contoursB.size())
		nCount = contoursB.size();
	if (nCount <= 0)
		return 999998;
	for (n = 0; n < nCount; n++)
	{
		dblMatch = cv::matchShapes(contoursA[n], contoursB[n], cv::CONTOURS_MATCH_I2, 0);
		if (dblMatch >= 0)
			dblTotal += dblMatch;
	}
	return ((int)(dblTotal / nCount));
}
double GMRCMatchShape::OnReadContourMaxArea(cv::Mat& oFrame, double& dblGirth/* 周长 */, std::vector<cv::Point>& xcontour, cv::RotatedRect* minRect, cv::Rect* xRect)
{
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i>				hierarchy;
	double								dblArea = 0.0;
	int									n;

	dblGirth = 0.0;
	OnReadContour(oFrame, contours, hierarchy);
	if (contours.size() < 1)
		return 0.0f;
	std::sort(contours.begin(), contours.end(), OnEAOSoftCompareContourAreas);
	dblGirth = cv::arcLength(contours[0], true);
	xcontour.insert(xcontour.end(), contours[0].begin(), contours[0].end());
	if (minRect != NULL)*minRect = cv::minAreaRect(contours[0]);
	
	/*
	 cv::boundingRect(contours[0])
		x：矩形左上角的 x 坐标。
		y：矩形左上角的 y 坐标。
		width：矩形的宽度。
		height：矩形的高度。
	*/
	if (xRect != NULL)*xRect = cv::boundingRect(contours[0]);
	return cv::contourArea(contours[0]);
	
}
double GMRCMatchShape::OnReadContourArea(cv::Mat& oFrame, double& dblGirth/* 周长 */, int nBiggest)
{
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i>				hierarchy;
	double								dblArea = 0.0;
	int									n;

	dblGirth = 0.0;
	OnReadContour(oFrame, contours, hierarchy);
	if (nBiggest>0 && contours.size()>0)
	{
		std::sort(contours.begin(), contours.end(), OnEAOSoftCompareContourAreas);
		dblGirth= cv::arcLength(contours[0], true);
		return cv::contourArea(contours[0]);
	}
	for (n = 0; n < contours.size(); n++)
	{
		dblArea+=cv::contourArea(contours[n]);
		dblGirth += cv::arcLength(contours[n],true);
	}
	return dblArea;
}
int	GMRCMatchShape::OnReadContour(cv::Mat& oFrame, std::vector<std::vector<cv::Point>>& oContours, std::vector<cv::Vec4i>& oHierarchy)
{
	cv::Mat		oGray;

	if (oFrame.channels() == 4) cv::cvtColor(oFrame, oGray, cv::COLOR_BGRA2GRAY);
	else if (oFrame.channels() == 3) cv::cvtColor(oFrame, oGray, cv::COLOR_BGR2GRAY);
	else oFrame.copyTo(oGray);
	cv::threshold(oGray, oGray, 0, 255, cv::THRESH_BINARY | CV_THRESH_OTSU);
	oContours.clear();
	oHierarchy.clear();

	cv::findContours(oGray, oContours, oHierarchy, cv::RETR_LIST, cv::CHAIN_APPROX_SIMPLE, cv::Point(0, 0));
	return oContours.size();
}
int GMRCMatchShape::OnMatch(cv::Mat& oFrame)
{
	cv::Mat		oGray;
	double		dblMatch[2];

	if (m_oHierarchy.size() < 2)
		return 1;
	if (oFrame.channels() == 3)
		cv::cvtColor(oFrame, oGray, cv::COLOR_BGR2GRAY);
	else
		oFrame.copyTo(oGray);
	cv::threshold(oGray, oGray, 0, 255, cv::THRESH_BINARY | CV_THRESH_OTSU);

	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i>				hierarchy;
	//cv::imshow("oFrame", oFrame);
	/*
	CV_RETR_EXTERNAL - 只提取最外层的轮廓
	CV_RETR_LIST - 提取所有轮廓，并且放置在 list 中
	CV_RETR_CCOMP - 提取所有轮廓，并且将其组织为两层的 hierarchy: 顶层为连通域的外围边界，次层为洞的内层边界。
	CV_RETR_TREE - 提取所有轮廓，并且重构嵌套轮廓的全部 hierarchy
	*/
	/* 
	CHAIN_APPROX_NONE--常用--提取连续的轮廓线
	CHAIN_APPROX_SIMPLE--只显示线段端点
    */
	cv::findContours(oGray, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE, cv::Point(0, 0));
	if (hierarchy.size() < 2)
	{
		/*
#ifdef _WINDOWS
		m_oGELog.OnLogText(__FUNCTION__, (char*)"shape not match,user[%5.4],shape size[%d]", m_dblMinMatch, hierarchy.size());
#else
		m_oLog.OnLogText(__FUNCTION__, (char*)"shape not match,user[%5.4],shape size[%d]", m_dblMinMatch, hierarchy.size());
#endif		
		*/
		snprintf(m_strErrorText,sizeof(m_strErrorText), (char*)"shape not match,user[%5.4f],shape size[%d]", m_dblMinMatch, hierarchy.size());
		return 0;
	}
	std::sort(contours.begin(), contours.end(), GMRCMatchShape::OnEAOSoftCompareContourAreas);
	dblMatch[0] = cv::matchShapes(contours[0], m_oContours[0],cv::CONTOURS_MATCH_I2, 0);
	dblMatch[1] = cv::matchShapes(contours[1], m_oContours[1],cv::CONTOURS_MATCH_I2, 0);

	/* 返回值为double类型，0表示完全匹配，越大表示匹配程度越低。这个函数主要是使用轮廓的矩进行匹配，轮廓的旋转和平移对结果几乎没有影响。 */
	if((dblMatch[0]>=m_dblMinMatch)&&(dblMatch[1]>= m_dblMinMatch))
		return 1;
	dblMatch[0] = cv::matchShapes(contours[1], m_oContours[0],cv::CONTOURS_MATCH_I2, 0);
	dblMatch[1] = cv::matchShapes(contours[0], m_oContours[1],cv::CONTOURS_MATCH_I2, 0);

	if((dblMatch[0]>=m_dblMinMatch)&&(dblMatch[1]>= m_dblMinMatch))
		return 1;
	/*
#ifdef _WINDOWS
	m_oGELog.OnLogText(__FUNCTION__, (char*)"shape not match,user[%5.4],M1:%5.1f,M2:%5.4%f", m_dblMinMatch, dblMatch[0], dblMatch[1]);
	#else
	m_oLog.OnLogText(__FUNCTION__, (char*)"shape not match,user[%5.4],M1:%5.1f,M2:%5.4%f", m_dblMinMatch, dblMatch[0], dblMatch[1]);
#endif
	*/
	snprintf(m_strErrorText, sizeof(m_strErrorText), (char*)"shape not match,user[%5.4f],M1:%5.1f,M2:%5.4%f", m_dblMinMatch, dblMatch[0], dblMatch[1]);
	return 0;
}
void GMRCMatchShape::OnDrawOutline(cv::Mat& oFrame, cv::RotatedRect	mxRect, cv::Scalar oRGB, int nDrawLineWidth)
{
	cv::Point2f		vertices[4];

	mxRect.points(vertices);
	OnDrawOutline(oFrame, vertices, oRGB, nDrawLineWidth);
}
void GMRCMatchShape::OnDrawOutline(cv::Mat& oFrame, cv::Point2f vertices[4], cv::Scalar oRGB, int nDrawLineWidth)
{
	for (int n = 0; n < 4; n++)
		cv::line(oFrame, vertices[n], vertices[(n + 1) % 4], oRGB, nDrawLineWidth);
}
void GMRCMatchShape::OnDrawOutline(cv::Mat& oFrame, cv::Rect mxRect, cv::Scalar oRGB, int nDrawLineWidth)
{
	if (oFrame.empty())return;
	if (mxRect.width > oFrame.cols)
	{
		mxRect.x = 0;
		mxRect.width = oFrame.cols;
	}
	if (mxRect.height > oFrame.rows)
	{
		mxRect.y = 0;
		mxRect.height= oFrame.rows ;
	}
	cv::rectangle(oFrame, mxRect, oRGB, nDrawLineWidth);
}
bool GMRCMatchShape::OnEAOSoftCompareContourAreas(std::vector<cv::Point> contour1, std::vector<cv::Point> contour2)
{
	double i = fabs(contourArea(cv::Mat(contour1)));
	double j = fabs(contourArea(cv::Mat(contour2)));
	return (i > j);
}




/* 
将图像转为灰度图，然后将图片大小调整为32*32像素并通过DCT变换，取左上角的8*8像素区域。
然后计算这64个像素的灰度值的均值。
将每个像素的灰度值与均值对比，大于均值记为1，小于均值记为0，得到64位哈希值。 
*/
int GMRCMatchShape::OnPHashFingerPrint(cv::Mat& oFrame, cv::Mat* hash)
{
	cv::Mat src;
	if (oFrame.empty() || hash == NULL)
		return -1;
	if (oFrame.channels() == 3)
	{
		cv::cvtColor(oFrame, src, cv::COLOR_BGR2GRAY);       // 灰度化
		cv::resize(src, src, cv::Size(32, 32));
	}
	else
		cv::resize(oFrame, src, cv::Size(32, 32));

	src.convertTo(src, CV_32F);
	cv::Mat srcDCT;
	cv::dct(src, srcDCT);
	srcDCT = cv::abs(srcDCT);
	double sum = 0;
	for (int i = 0; i < 8; i++)
	{
		for (int j = 0; j < 8; j++)
			sum += srcDCT.at<float>(i, j);
	}
	double average = sum / 64;
	cv::Mat phashcode = cv::Mat::zeros(cv::Size(8, 8), CV_8U);
	for (int i = 0; i < 8; i++)
	{
		for (int j = 0; j < 8; j++)
		{
			phashcode.at<char>(i, j) = srcDCT.at<float>(i, j) > average ? 1 : 0;
		}
	}
	*hash = phashcode.reshape(0, 1).clone();
	return 1;
}
int	GMRCMatchShape::OnPHashFinger2File(cv::Mat& oFrame, char* strDataFileName)
{
	char strHash[80];
	if (strDataFileName == NULL || oFrame.empty())
		return -1;

	memset(strHash, 0, sizeof(strHash));
	if (OnPHashFingerPrint(oFrame, NULL, strHash) < 0)
		return -2;
	FILE* fp = fopen(strDataFileName, "wb");
	if (fp == NULL)
		return -2;
	fwrite(strHash, 1, strlen(strHash), fp);
	fclose(fp);
	return 1;
}
int	GMRCMatchShape::OnPHashFinger2File(char* strImageFileName, char* strDataFileName)
{
	char strHash[80];

	memset(strHash,0,sizeof(strHash));
	if (OnPHashFingerPrint(strImageFileName, NULL, strHash) < 0)
		return -1;
	if (strDataFileName == NULL)
	{
		char sDataFileName[400];
		snprintf(sDataFileName,sizeof(sDataFileName),"%s.phash", strImageFileName);
		FILE* fp = fopen(sDataFileName, "wb");
		if (fp == NULL)
			return -2;
		fwrite(strHash, 1, strlen(strHash), fp);
		fclose(fp);
	}
	else
	{
		FILE* fp = fopen(strDataFileName,"wb");
		if (fp == NULL)
			return -2;
		fwrite(strHash,1,strlen(strHash),fp);
		fclose(fp);
	}
	return 1;
}
int	GMRCMatchShape::OnPHashFingerPrint(cv::Mat& oFrame, int* nHashCode/* 8x8数组 */, char* sHashCode)
{
	cv::Mat src;
	if (oFrame.empty())
		return -1;
	if (oFrame.channels() == 3)
	{
		cv::cvtColor(oFrame, src, cv::COLOR_BGR2GRAY);       // 灰度化
		cv::resize(src, src, cv::Size(32, 32));
	}
	else
		cv::resize(oFrame, src, cv::Size(32, 32));

	src.convertTo(src, CV_32F);
	cv::Mat srcDCT;
	cv::dct(src, srcDCT);
	srcDCT = cv::abs(srcDCT);
	double sum = 0;
	for (int i = 0; i < 8; i++)
	{
		for (int j = 0; j < 8; j++)
			sum += srcDCT.at<float>(i, j);
	}
	double average = sum / 64;
	for (int i = 0; i < 8; i++)
	{
		for (int j = 0; j < 8; j++)
		{
			if(nHashCode)nHashCode[i * 8 + j] = srcDCT.at<float>(i, j) > average ? 1 : 0;
			if(sHashCode)sHashCode[i * 8 + j] = srcDCT.at<float>(i, j) > average ? '1' : '0';
		}
	}
	return 1;
}
int GMRCMatchShape::OnPHashFingerPrint(char* strImageFileName, int* nHashCode/* 8x8数组 */, char* sHashCode)
{
	try
	{
		if (strImageFileName == NULL)
			return -1;
		if (strImageFileName[0] == 0)
			return -2;
		cv::Mat img = cv::imread(strImageFileName, cv::IMREAD_GRAYSCALE);
		return OnPHashFingerPrint(img, nHashCode, sHashCode);
	}
	catch (cv::Exception& ocvexp)
	{
		/*
		#ifdef _WINDOWS
				m_oGELog.OnLogText(__FUNCTION__, (char*)"PHash Image[%s] failed,%s", strImageFileName, ocvexp.what());
		#else
				m_oLog.OnLogText(__FUNCTION__, (char*)"PHash Image[%s] failed,%s", strImageFileName, ocvexp.what());
		#endif
				*/
		return -999999;
	}
	catch (std::exception& stdexp)
	{
		/*
		#ifdef _WINDOWS
				m_oGELog.OnLogText(__FUNCTION__, (char*)"PHash Image[%s] failed,%s", strImageFileName, stdexp.what());
		#else
				m_oLog.OnLogText(__FUNCTION__, (char*)"PHash Image[%s] failed,%s", strImageFileName, stdexp.what());
		#endif
		*/
		return -999998;
	}
	return 1;
}
/*
PHash算法即感知哈希算法/Perceptual Hash algorithm，计算基于低频的均值哈希．对每张图像生成一个指纹字符串，
	通过对该字符串比较可以判断图像间的相似度．

PHash算法原理

将图像转为灰度图，然后将图片大小调整为32*32像素并通过DCT变换，取左上角的8*8像素区域。
	然后计算这64个像素的灰度值的均值。将每个像素的灰度值与均值对比，大于均值记为1，小于均值记为0，得到64位哈希值。
*/
int	GMRCMatchShape::OnPHashHammingDistance(cv::Mat& oFrameA, cv::Mat& oFrameB)
{
	cv::Mat srchash, dsthash;
	int		nHammingDistance;

	if(OnPHashFingerPrint(oFrameA, &srchash)<0 || OnPHashFingerPrint(oFrameB, &dsthash) < 0)
		return -1;
	nHammingDistance = 0;
	for (int n = 0; n < srchash.size[1]; n++)
		if (srchash.at<uchar>(0, n) != dsthash.at<uchar>(0, n)) nHammingDistance++;
	return nHammingDistance;
}








/* 
 原理：

PSNR: 当我们想检查压缩视频带来的细微差异的时候，就需要构建一个能够逐帧比较差视频差异的系统（也就是两幅图像帧之间的对比）。
	  最常用的比较算法是PSNR( Peak signal-to-noise ratio)。这是个使用 局部均值误差 来判断差异的最简单的方法，
	  假设有这两幅图像：I1和I2，它们的行列数分别是i，j，有c个通道（两幅图片同样的size）:



均值误差就是两个矩阵相减，然后将所有的元素相加除以元素的个数即可。PSNR公式如下:



每个像素的每个通道的值占用一个字节，值域[0,255]。这里每个像素会有  个有效的最大值
注意当两幅图像的相同的话，MSE的值会变成0。这样会导致PSNR的公式会除以0而变得没有意义。
所以我们需要单独的处理这样的特殊情况。此外由于像素的动态范围很广，在处理时会使用对数变换来缩小范围。

在考察压缩后的视频时，这个值大约在30到50之间，数字越大则表明压缩质量越好。如果图像差异很明显，就可能会得到15甚至更低的值。
PSNR算法简单，检查的速度也很快。但是其呈现的差异值有时候和人的主观感受不成比例。
所以有另外一种称作 结构相似性 的算法做出了这方面的改进。
 */
double GMRCMatchShape::getPSNR(const cv::Mat& I1, const cv::Mat& I2)
{
	cv::Mat s1;
	cv::absdiff(I1, I2, s1);       // |I1 - I2|
	s1.convertTo(s1, CV_32F);  // cannot make a square on 8 bits
	s1 = s1.mul(s1);           // |I1 - I2|^2

	cv::Scalar s = sum(s1);         // sum elements per channel

	double sse = s.val[0] + s.val[1] + s.val[2]; // sum channels

	if (sse <= 1e-10) // for small values return zero
		return 0;
	else
	{
		double  mse = sse / (double)(I1.channels() * I1.total());
		double psnr = 10.0*log10((255 * 255) / mse);
		return psnr;
	}
}


cv::Scalar GMRCMatchShape::getMSSIM(const cv::Mat& i1, const cv::Mat& i2)
{
	const double C1 = 6.5025, C2 = 58.5225;
	/***************************** INITS **********************************/
	int d = CV_32F;

	cv::Mat I1, I2;
	i1.convertTo(I1, d);           // cannot calculate on one byte large values
	i2.convertTo(I2, d);

	cv::Mat I2_2 = I2.mul(I2);        // I2^2
	cv::Mat I1_2 = I1.mul(I1);        // I1^2
	cv::Mat I1_I2 = I1.mul(I2);        // I1 * I2

	/*************************** END INITS **********************************/

	cv::Mat mu1, mu2;   // PRELIMINARY COMPUTING
	cv::GaussianBlur(I1, mu1, cv::Size(11, 11), 1.5);
	cv::GaussianBlur(I2, mu2, cv::Size(11, 11), 1.5);

	cv::Mat mu1_2 = mu1.mul(mu1);
	cv::Mat mu2_2 = mu2.mul(mu2);
	cv::Mat mu1_mu2 = mu1.mul(mu2);

	cv::Mat sigma1_2, sigma2_2, sigma12;

	cv::GaussianBlur(I1_2, sigma1_2, cv::Size(11, 11), 1.5);
	sigma1_2 -= mu1_2;

	cv::GaussianBlur(I2_2, sigma2_2, cv::Size(11, 11), 1.5);
	sigma2_2 -= mu2_2;

	cv::GaussianBlur(I1_I2, sigma12, cv::Size(11, 11), 1.5);
	sigma12 -= mu1_mu2;

	// FORMULA
		cv::Mat t1, t2, t3;

	t1 = 2 * mu1_mu2 + C1;
	t2 = 2 * sigma12 + C2;
	t3 = t1.mul(t2);              // t3 = ((2*mu1_mu2 + C1).*(2*sigma12 + C2))

	t1 = mu1_2 + mu2_2 + C1;
	t2 = sigma1_2 + sigma2_2 + C2;
	t1 = t1.mul(t2);               // t1 =((mu1_2 + mu2_2 + C1).*(sigma1_2 + sigma2_2 + C2))

	cv::Mat ssim_map;
	cv::divide(t3, t1, ssim_map);      // ssim_map =  t3./t1;

	cv::Scalar mssim = cv::mean(ssim_map); // mssim = average of ssim map
	return mssim;
}

bool GMRCMatchShape::pointInPolygon(std::vector<cv::Point>& oContours, cv::Point& oPoint)
{
	int   i, j = oContours.size() - 1;
	bool  oddNodes = false;

	for (i = 0; i < oContours.size(); i++)
	{
		if ((oContours[i].y < oPoint.y && oContours[j].y >= oPoint.y || oContours[j].y < oPoint.y && oContours[i].y >= oPoint.y) && (oContours[i].x <= oPoint.x || oContours[j].x <= oPoint.x))
			oddNodes ^= (oContours[i].x + (oPoint.y - oContours[i].y) / (oContours[j].y - oContours[i].y)*(oContours[j].x - oContours[i].x) < oPoint.x);
		j = i;
	}
	return oddNodes;
}
/* 图像的亮度，0～1之间，1是全亮，0-全黑 Create by jetleex 2022-12-11 */
double	GMRCMatchShape::GetImageBrightness(cv::Mat& oUserFrame)
{
	/*
	depth 深度，即每一个像素的位数，也就是每个通道的位数。
	在opencv的Mat.depth()中得到的是一个0 –6的数字，分别代表不同的位：
	enum
	{CV_8U=0,CV_8S=1,CV_16U=2,CV_16S=3,CV_32S=4,CV_32F=5, CV_64F=6}，

	可见 0和1都代表8位， 2和3都代表16位，4和5代表32位，6代表64位。

	*/
	double dblRate = 0;
	if (oUserFrame.empty())
		return dblRate;
	cv::Scalar ss = cv::sum(oUserFrame);
	switch (oUserFrame.depth())
	{
	case  CV_8U:case  CV_8S:dblRate = ss[0] / (225.0*oUserFrame.rows*oUserFrame.cols); break;
	case CV_16U:case CV_16S:dblRate = ss[0] / (225.0*255.0*oUserFrame.rows*oUserFrame.cols); break;
	case CV_32F:case CV_32S:dblRate = ss[0] / (255.0*255.0*225.0*255.0*oUserFrame.rows*oUserFrame.cols); break;
	case CV_64F:dblRate = ss[0] / (255.0*255.0*225.0*255.0*255.0*255.0*225.0*255.0*oUserFrame.rows*oUserFrame.cols); break;
	}
	return dblRate;
}
int GMRCMatchShape::MakeImage2MiniBrightness(cv::Mat& oUserFrame, double dblMinimumBrightness)
{
	if (dblMinimumBrightness <= 0)
		return 0;
	double dblBrightness = GMRCMatchShape::GetImageBrightness(oUserFrame);
	if (dblBrightness <= 0)
		return 0;
	double ratio = dblBrightness / dblMinimumBrightness;
	if (ratio >= 1)
		return 0;
	cv::convertScaleAbs(oUserFrame, oUserFrame, 1.0 / ratio, 0);
	return 1;
}
cv::Mat	GMRCMatchShape::GetImageExceptColor(std::string sImageFileName, int nColorIndex)/* 把某个颜色排除之外的图像 */
{
	cv::Mat oFrame = cv::imread(sImageFileName);
	return GetImageExceptColor(oFrame, nColorIndex);
}
cv::Mat	GMRCMatchShape::GetImageExceptColor(cv::Mat& oFrame, int nColorIndex)
{
	if (oFrame.empty())
		return cv::Mat();
	if (oFrame.channels() == 1)
		return cv::Mat();
	cv::Mat oColorFrame = GetImageColor(oFrame, nColorIndex);
	return oColorFrame;
}
/*
--------------------------------------------------------------------------------------------------------------
	｜　０　｜　　１　｜　２  ｜　　　３　　｜　４　　　｜　５　　｜６　　　｜７　　　｜８　　　｜９　　　　｜
--------------------------------------------------------------------------------------------------------------
	｜　黑　｜　　灰　｜　白  ｜　　　红　　｜　橙　　　｜　黄　　｜绿　　　｜青　　　｜蓝　　　｜紫　　　　｜
----｜------｜--------｜------｜------------｜----------｜--------｜--------｜--------｜--------｜----------｜
Hmin｜　０	｜　０	　｜０　  ｜０｜１５６　｜１１　　　｜２６　　｜３５　　｜７８　　｜１００　｜１２５　　｜
----｜------｜--------｜------｜--｜--------｜----------｜--------｜--------｜--------｜--------｜----------｜
Hmax｜１８０｜　１８０｜１８０｜10｜１８０　｜２５　　　｜３４　　｜７７　　｜９９　　｜１２４　｜１５５　　｜
----｜------｜--------｜------｜------------｜----------｜--------｜--------｜--------｜--------｜----------｜
Smin｜　０　｜　　０　｜　０　｜　　４３　　｜　４３　　｜　４３　｜　４３　｜　４３　｜　４３　｜　４３　　｜
----｜------｜--------｜------｜------------｜----------｜--------｜--------｜--------｜--------｜----------｜
Smax｜２５５｜　４３　｜　３０｜　　２５５　｜　２５５　｜　２５５｜　２５５｜　２５５｜　２５５｜　２５５　｜
----｜------｜--------｜------｜------------｜----------｜--------｜--------｜--------｜--------｜----------｜
Vmin｜　０　｜　４６　｜２２１｜　　４６　　｜　４６　　｜　４６　｜　４６　｜　４６　｜　４６　｜　４６　　｜
----｜------｜--------｜------｜------------｜----------｜--------｜--------｜--------｜--------｜----------｜
Vmax｜４６　｜　２２０｜２５５｜　　２５５　｜　２５５　｜　２５５｜　２５５｜　２５５｜　２５５｜　２５５　｜
----｜------｜--------｜------｜------------｜----------｜--------｜--------｜--------｜--------｜----------｜
*/
cv::Mat	GMRCMatchShape::GetImageColor(std::string sImageFileName, int nColorIndex)
{
	cv::Mat oFrame = cv::imread(sImageFileName,cv::IMREAD_COLOR);
	return GMRCMatchShape::GetImageColor(oFrame, nColorIndex);
}
cv::Mat	GMRCMatchShape::GetImageColor(cv::Mat& oFrame, int nColorIndex)
{
	if (oFrame.empty())
		return cv::Mat();
	if (oFrame.channels() == 1)
		return cv::Mat();
	//===================================================
		//--------------寻找出特定颜色区域-------------------------------------------
	cv::Mat imgHSV;
	std::vector<cv::Mat> hsvSplit;
	cvtColor(oFrame, imgHSV, cv::COLOR_BGR2HSV);  //Convert the captured frame from BGR to HSV 
												   //因为我们读取的是彩色图，直方图均衡化需要在HSV空间做
	cv::split(imgHSV, hsvSplit);                       //返回一个下标从零开始的一维数组  
	cv::equalizeHist(hsvSplit[2], hsvSplit[2]);         //直方图均衡化，，用于提高图像的质量 
	cv::merge(hsvSplit, imgHSV);                        //merge 与split 函数相反。可以将多个单通道图像合成一幅多通道图像。 

	cv::Mat imgThresholded;
	switch (nColorIndex)
	{
	case EAO_HSV_TC_READ:// 	3/* 红 */
	{
		cv::Mat imgThresholdedRed1;
		cv::Mat imgThresholdedRed2;
		cv::inRange(imgHSV, cv::Scalar(156, 43, 46), cv::Scalar(180, 255, 255), imgThresholdedRed2);  //红色2
		cv::inRange(imgHSV, cv::Scalar(  0, 43, 46), cv::Scalar( 10, 255, 255), imgThresholdedRed1);  //红色1
		cv::bitwise_or(imgThresholdedRed1, imgThresholdedRed2, imgThresholded);
	}break;
	case EAO_HSV_TC_BLACK :cv::inRange(imgHSV, cv::Scalar(  0,  0,  0), cv::Scalar(180, 255,  46), imgThresholded); break;//	0/* 黑 */
	case EAO_HSV_TC_GRAY:  cv::inRange(imgHSV, cv::Scalar(  0,  0, 46), cv::Scalar(180,  43, 220), imgThresholded); break;//	1/* 灰 */
	case EAO_HSV_TC_WHITE: cv::inRange(imgHSV, cv::Scalar(  0,  0,221), cv::Scalar(180,  30, 255), imgThresholded); break;//	2/* 白 */
	case EAO_HSV_TC_ORANGE:cv::inRange(imgHSV, cv::Scalar( 11, 43, 46), cv::Scalar( 25, 255, 255), imgThresholded); break;//	4/* 橙 */
	case EAO_HSV_TC_YELLOW:cv::inRange(imgHSV, cv::Scalar( 26, 43, 46), cv::Scalar( 34, 255, 255), imgThresholded); break;//	5/* 黄 */
	case EAO_HSV_TC_GREEN: cv::inRange(imgHSV, cv::Scalar( 35, 43, 46), cv::Scalar( 77, 255, 255), imgThresholded); break;//	6/* 绿 */
	case EAO_HSV_TC_YOUNG: cv::inRange(imgHSV, cv::Scalar( 78, 43, 46), cv::Scalar( 99, 255, 255), imgThresholded); break;//	7/* 青 */
	case EAO_HSV_TC_BLUE:  cv::inRange(imgHSV, cv::Scalar(100, 43, 46), cv::Scalar(124, 255, 255), imgThresholded); break;// 	8/* 蓝 */
	case EAO_HSV_TC_PURPLE:cv::inRange(imgHSV, cv::Scalar(125, 43, 46), cv::Scalar(155, 255, 255), imgThresholded); break;//	9/* 紫 */
	default:imgThresholded = hsvSplit[0]; break;
	}
	cv::Mat element = getStructuringElement(cv::MORPH_RECT, cv::Size(1, 1));
	morphologyEx(imgThresholded, imgThresholded, cv::MORPH_OPEN, element);            //开操作 (去除一些噪点)      
	morphologyEx(imgThresholded, imgThresholded, cv::MORPH_CLOSE, element);          //闭操作 (连接一些连通域)    

	return imgThresholded;
}
cv::Mat	GMRCMatchShape::GetImageMultipleColor(std::string sImageFileName, int nColorcomplex)/* 取得多种颜色混合的图像 */
{
	cv::Mat oFrame = cv::imread(sImageFileName, cv::IMREAD_COLOR);
	return GMRCMatchShape::GetImageMultipleColor(oFrame, nColorcomplex);
}
cv::Mat	GMRCMatchShape::GetImageMultipleColor(cv::Mat& oFrame, int nColorcomplex)
{
	if (oFrame.empty())
		return cv::Mat();
	if (oFrame.channels() == 1)
		return cv::Mat();
	int nColorIndex;
	cv::Mat imgHSV;
	std::vector<cv::Mat> hsvSplit;
	cvtColor(oFrame, imgHSV, cv::COLOR_BGR2HSV);  //Convert the captured frame from BGR to HSV 
												   //因为我们读取的是彩色图，直方图均衡化需要在HSV空间做
	cv::split(imgHSV, hsvSplit);                       //返回一个下标从零开始的一维数组  
	cv::equalizeHist(hsvSplit[2], hsvSplit[2]);         //直方图均衡化，，用于提高图像的质量 
	cv::merge(hsvSplit, imgHSV);                        //merge 与split 函数相反。可以将多个单通道图像合成一幅多通道图像。 

	cv::Mat imgFrame =cv::Mat::zeros(imgHSV.rows, imgHSV.cols, CV_8UC1);
	for (nColorIndex = EAO_HSV_TC_BLACK; nColorIndex <= EAO_HSV_TC_PURPLE; nColorIndex++)
	{
		if ((nColorcomplex & (0x01<< nColorIndex)) == 0)
			continue;
		cv::Mat imgThresholded = cv::Mat::zeros(imgHSV.rows, imgHSV.cols, CV_8UC1);
		switch (nColorIndex)
		{
			case EAO_HSV_TC_READ:// 	3/* 红 */
			{
				cv::Mat imgThresholdedRed1;
				cv::Mat imgThresholdedRed2;
				cv::inRange(imgHSV, cv::Scalar(156, 43, 46), cv::Scalar(180, 255, 255), imgThresholdedRed2);  //红色2
				cv::inRange(imgHSV, cv::Scalar(0, 43, 46), cv::Scalar(10, 255, 255), imgThresholdedRed1);  //红色1
				cv::bitwise_or(imgThresholdedRed1, imgThresholdedRed2, imgThresholded);
			}break;
			case EAO_HSV_TC_BLACK:cv::inRange(imgHSV, cv::Scalar(   0,  0,   0), cv::Scalar(180, 255,  46), imgThresholded); break;//	0/* 黑 */
			case EAO_HSV_TC_GRAY:  cv::inRange(imgHSV, cv::Scalar(  0,  0,  46), cv::Scalar(180,  43, 220), imgThresholded); break;//	1/* 灰 */
			case EAO_HSV_TC_WHITE: cv::inRange(imgHSV, cv::Scalar(  0,  0, 221), cv::Scalar(180,  30, 255), imgThresholded); break;//	2/* 白 */
			case EAO_HSV_TC_ORANGE:cv::inRange(imgHSV, cv::Scalar( 11, 43,  46), cv::Scalar( 25, 255, 255), imgThresholded); break;//	4/* 橙 */
			case EAO_HSV_TC_YELLOW:cv::inRange(imgHSV, cv::Scalar( 26, 43,  46), cv::Scalar( 34, 255, 255), imgThresholded); break;//	5/* 黄 */
			case EAO_HSV_TC_GREEN: cv::inRange(imgHSV, cv::Scalar( 35, 43,  46), cv::Scalar( 77, 255, 255), imgThresholded); break;//	6/* 绿 */
			case EAO_HSV_TC_YOUNG: cv::inRange(imgHSV, cv::Scalar( 78, 43,  46), cv::Scalar( 99, 255, 255), imgThresholded); break;//	7/* 青 */
			case EAO_HSV_TC_BLUE:  cv::inRange(imgHSV, cv::Scalar(100, 43,  46), cv::Scalar(124, 255, 255), imgThresholded); break;// 	8/* 蓝 */
			case EAO_HSV_TC_PURPLE:cv::inRange(imgHSV, cv::Scalar(125, 43,  46), cv::Scalar(155, 255, 255), imgThresholded); break;//	9/* 紫 */
		}
		cv::Mat element = getStructuringElement(cv::MORPH_RECT, cv::Size(1, 1));
		morphologyEx(imgThresholded, imgThresholded, cv::MORPH_OPEN, element);            //开操作 (去除一些噪点)      
		morphologyEx(imgThresholded, imgThresholded, cv::MORPH_CLOSE, element);          //闭操作 (连接一些连通域) 

		cv::bitwise_or(imgThresholded, imgFrame, imgFrame);
	}
	return imgFrame;
}
/* 2个矩形是否有交集 */
bool GMRCMatchShape::ocvRectIntersect(cv::Rect& oRCA, cv::Rect& oRCB)
{return !ocvRectIntersection(oRCA, oRCB).empty();}
cv::Rect GMRCMatchShape::ocvRectIntersection(cv::Rect& oRCA, cv::Rect& oRCB)/* 2个矩形的交集 */
{return oRCA & oRCB;}
cv::Rect GMRCMatchShape::ocvRectUnion(cv::Rect& oRCA, cv::Rect& oRCB)/* 2个矩形的并集 */
{return oRCA | oRCB;}
#ifdef _WINDOWS
void GMRCMatchShape::RectWindowNormalize(CRect& wRect)
{
	int x;
	if (wRect.bottom < wRect.top)
	{
		x = wRect.top;
		wRect.top = wRect.bottom;
		wRect.bottom = x;
	}
	if (wRect.right < wRect.left)
	{
		x = wRect.left;
		wRect.left = wRect.right;
		wRect.right = x;
	}
}
void GMRCMatchShape::RectOpenCV2Window(cv::Rect& xRC, CRect& oRC)
{
	oRC.left = xRC.x ;
	oRC.right = oRC.left + xRC.width;
	oRC.top= xRC.y ;
	oRC.bottom = oRC.top + xRC.height;
}
void GMRCMatchShape::RectWindow2OpenCV(cv::Rect& xRC, CRect& oRC)
{
	xRC.x = oRC.left;
	xRC.y = oRC.top;
	xRC.width = oRC.Width();
	xRC.height= oRC.Height();
}
void GMRCMatchShape::RectWindow2OpenCV(CRect& oRC, int& x, int& y, int& width, int& height)
{
	x = oRC.left ;
	y = oRC.top ;
	width = oRC.Width();
	height = oRC.Height();

}
#endif
void	GMRCMatchShape::RectWindow2OpenCV(cv::Rect& xRC, int nLeft, int nTop, int nRight, int nBottom)
{
	xRC.x = nLeft ;
	xRC.y = nBottom;
	xRC.width = nRight - nLeft;
	xRC.height = nBottom - nTop;
}
void GMRCMatchShape::RectOpenCV2Window(cv::Rect& xRC, int& nLeft, int& nTop, int& nRight, int& nBottom)
{
	nLeft = xRC.x ;
	nRight = nLeft + xRC.width;
	nTop = xRC.y ;
	nBottom = nTop + xRC.height;
}


void GMRCMatchShape::OnMakeSortPoints(cv::Point2f verticess[4])
{
	cv::Point2f tempPoint;
	int			i, j;

	i = j = 0;
	/* 按x轴坐标从小到大排序 */
	for (i = 0; i < 3; i++)
	{
		for (j = i + 1; j < 4; j++)
		{
			if (verticess[i].x > verticess[j].x)
			{
				tempPoint = verticess[i];
				verticess[i] = verticess[j];
				verticess[j] = tempPoint;
			}
		}
	}
	// 按纵坐标排序，依次排为()： 0左上角   1左下角   2右上角   3右下角
	if (verticess[0].y > verticess[1].y)
	{
		tempPoint = verticess[0];
		verticess[0] = verticess[1];
		verticess[1] = tempPoint;
	}
	if (verticess[2].y > verticess[3].y)
	{
		tempPoint = verticess[2];
		verticess[2] = verticess[3];
		verticess[3] = tempPoint;
	}
}
// 画由点组成的虚线 * * * * 画出由点组成的虚线
void GMRCMatchShape::draw_dotted_line1(cv::Mat img, cv::Point2f p1, cv::Point2f p2, cv::Scalar color, int thickness)
{
	float n = 15; //虚点间隔
	float w = p2.x - p1.x, h = p2.y - p1.y;
	float l = sqrtf(w * w + h * h);
	int m = l / n;
	n = l / m; // 矫正虚点间隔，使虚点数为整数

	circle(img, p1, 1, color, thickness); // 画起点
	circle(img, p2, 1, color, thickness); // 画终点
	// 画中间点
	if (p1.y == p2.y) // 水平线：y = m
	{
		float x1 = (std::min)(p1.x, p2.x);
		float x2 = (std::max)(p1.x, p2.x);
		for (float x = x1 + n; x < x2; x = x + n)
			cv::circle(img, cv::Point2f(x, p1.y), 1, color, thickness);
	}
	else if (p1.x == p2.x) // 垂直线, x = m
	{
		float y1 = (std::min)(p1.y, p2.y);
		float y2 = (std::max)(p1.y, p2.y);
		for (float y = y1 + n; y < y2; y = y + n)
			cv::circle(img, cv::Point2f(p1.x, y), 1, color, thickness);
	}
	else // 倾斜线，与x轴、y轴都不垂直或平行
	{
		// 直线方程的两点式：(y-y1)/(y2-y1)=(x-x1)/(x2-x1) -> y = (y2-y1)*(x-x1)/(x2-x1)+y1
		float m = n * abs(w) / l;
		float k = h / w;
		float x1 = (std::min)(p1.x, p2.x);
		float x2 = (std::max)(p1.x, p2.x);
		for (float x = x1 + m; x < x2; x = x + m)
			cv::circle(img, cv::Point2f(x, k * (x - p1.x) + p1.y), 1, color, thickness);
	}
}

// 画由线组成的虚线 - - - - 画出由线组成的虚线
void GMRCMatchShape::draw_dotted_line2(cv::Mat img, cv::Point2f p1, cv::Point2f p2, cv::Scalar color, int thickness)
{
	float n = 15; //线长度
	float w = p2.x - p1.x, h = p2.y - p1.y;
	float l = sqrtf(w * w + h * h);
	// 矫正线长度，使线个数为奇数
	int m = l / n;
	m = m % 2 ? m : m + 1;
	n = l / m;

	cv::circle(img, p1, 1, color, thickness); // 画起点
	cv::circle(img, p2, 1, color, thickness); // 画终点
	// 画中间点
	if (p1.y == p2.y) //水平线：y = m
	{
		float x1 = (std::min)(p1.x, p2.x);
		float x2 = (std::max)(p1.x, p2.x);
		for (float x = x1, n1 = 2 * n; x < x2; x = x + n1)
			cv::line(img, cv::Point2f(x, p1.y), cv::Point2f(x + n, p1.y), color, thickness);
	}
	else if (p1.x == p2.x) //垂直线, x = m
	{
		float y1 = (std::min)(p1.y, p2.y);
		float y2 = (std::max)(p1.y, p2.y);
		for (float y = y1, n1 = 2 * n; y < y2; y = y + n1)
			cv::line(img, cv::Point2f(p1.x, y), cv::Point2f(p1.x, y + n), color, thickness);
	}
	else // 倾斜线，与x轴、y轴都不垂直或平行
	{
		// 直线方程的两点式：(y-y1)/(y2-y1)=(x-x1)/(x2-x1) -> y = (y2-y1)*(x-x1)/(x2-x1)+y1
		float n1 = n * abs(w) / l;
		float k = h / w;
		float x1 = (std::min)(p1.x, p2.x);
		float x2 = (std::max)(p1.x, p2.x);
		for (float x = x1, n2 = 2 * n1; x < x2; x = x + n2)
		{
			cv::Point p3 = cv::Point2f(x, k * (x - p1.x) + p1.y);
			cv::Point p4 = cv::Point2f(x + n1, k * (x + n1 - p1.x) + p1.y);
			cv::line(img, p3, p4, color, thickness);
		}
	}
}
