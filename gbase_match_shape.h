#ifndef __EAOSOFT_JETLEEX_IMAGE_MATCH_SHAPE_20220304_114178_HXX__
#define __EAOSOFT_JETLEEX_IMAGE_MATCH_SHAPE_20220304_114178_HXX__

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui_c.h>

#ifndef _WINDOWS
#define OUT
#endif
//============================================================================
/* HSV简易颜色表 Create by jetleex 2023-01-06 */
#define EAO_HSV_TC_BLACK	0/* 黑 */
#define EAO_HSV_TC_GRAY		1/* 灰 */
#define EAO_HSV_TC_WHITE	2/* 白 */
#define EAO_HSV_TC_READ 	3/* 红 */
#define EAO_HSV_TC_ORANGE	4/* 橙 */
#define EAO_HSV_TC_YELLOW	5/* 黄 */
#define EAO_HSV_TC_GREEN	6/* 绿 */
#define EAO_HSV_TC_YOUNG	7/* 青 */
#define EAO_HSV_TC_BLUE 	8/* 蓝 */
#define EAO_HSV_TC_PURPLE	9/* 紫 */
//============================================================================
class GMRCMatchShape
{
public:
	GMRCMatchShape();
	~GMRCMatchShape();
public:
	virtual int				OnInitialize(std::string sImageFileName, int  mode= cv::RETR_EXTERNAL, int  method= cv::CHAIN_APPROX_SIMPLE);
	virtual void			OnUninitialize();
	char*					GetLastErrorText() { return m_strErrorText; };
public:
	static cv::Mat			EAOImageRotate(cv::Mat& src, double angle, bool bNOTCropping=true/* 不裁剪 */);//* 旋转图像 */
#ifdef _WINDOWS
	static BOOL				MatToHBitmap(HBITMAP& _hBmp, cv::Mat& _mat);
	static BOOL				HBitmapToMat(HBITMAP& _hBmp, cv::Mat& _mat);
	static void				RectOpenCV2Window(cv::Rect& xRC, CRect& oRC);
	static void				RectWindow2OpenCV(cv::Rect& xRC, CRect& oRC);
	static void				RectWindow2OpenCV(CRect& oRC,int& x, int& y, int& width, int& height);
	static void				RectWindowNormalize(CRect& wRect);
#endif
	static void				RectOpenCV2Window(cv::Rect& xRC, int& nLeft, int& nTop, int& nRight, int& nBottom);
	static void				RectWindow2OpenCV(cv::Rect& xRC, int nLeft, int nTop, int nRight, int nBottom);
public:
	static cv::Mat			EAOImageCutoutRotatedRect(cv::Mat& oFrame, cv::RotatedRect mr);/* 取得旋转矩形的图像 */
	static cv::Mat			EAOImageWarpQuadrangle(const cv::Mat & img, cv::RotatedRect mr);
	static void				EAONormalizeRotatedRect(cv::RotatedRect& oRC);
	static void				OnEAOSoftNormalFrameRect(cv::Rect& xRC, int nWidth, int nHeight);
public:
	std::vector<std::vector<cv::Point>>&		GetSRCContours() { return m_oContours; };
	std::vector<cv::Vec4i>&						GetSRCHierarchy() { return m_oHierarchy; };
	cv::Mat&									GetSRCFrame() { return m_oSRCFrame; };
public:
	int				OnMatch(cv::Mat& oFrame);
	/*
	在输入图像中寻找初始化图像 
	*/
	int				OnFind(cv::Mat& oUserFrame, int method = cv::TM_CCOEFF_NORMED,cv::Point* minLoc=NULL,cv::Point* maxLoc=NULL);
public:
	/*
	均　　值：反映了图像的亮度，均值越大说明图像亮度越大，反之越小；
	标 准 差：反映了图像像素值与均值的离散程度，标准差越大说明图像的质量越好（说明图像边缘清晰）
	变异系数：可以消除图像中不同区域灰度变化范围不一致的影响（比如黑色区域和白色区域相间的图片），
				更能反映出离散程度，变异系数越大说明边界越清晰

	
	
	图像的均值和均值图像是不同的，图像均值是指整幅图的平均值，是一个具体的数值，均值图像是指对图像做均值滤波之后的图像
	同样，图像的标准差和标准差图像也是不同的，图像标准差是整幅图像的标准差，是一个具体的数值，标准差图像是指对图像每一个像素值进行标准差计算，得到的图像叫做标准差图像。
	https://blog.csdn.net/fengshengwei3/article/details/120725161
	*/
public:
	/* 图像的亮度，0～1之间，1是全亮，0-全黑 Create by jetleex 2022-12-11 */
	/* 均值反映了图像的亮度，均值越大说明图像亮度越大，反之越小； */
	static double	GetImageBrightness(cv::Mat& oUserFrame);
	static int		MakeImage2MiniBrightness(cv::Mat& oUserFrame, double dblMinimumBrightness=0);
public:
	static int		OnMatch(cv::Mat& oImg0, cv::Mat& oImg1);
	static void		EAONormalizeRect(cv::Mat& oImg, cv::Rect& oRC);
	static bool		pointInPolygon(std::vector<cv::Point>& oContours, cv::Point& oPoint);/* 点在Polygon内 */
	static bool		ocvRectIntersect(cv::Rect& oRCA, cv::Rect& oRCB);/* 2个矩形是否有交集 */
	static cv::Rect ocvRectIntersection(cv::Rect& oRCA, cv::Rect& oRCB);/* 2个矩形的交集 */
	static cv::Rect ocvRectUnion(cv::Rect& oRCA, cv::Rect& oRCB);/* 2个矩形的并集 */
public:
	static void		OnDrawOutline(cv::Mat& oFrame, cv::Point2f vertices[4], cv::Scalar oRGB = cv::Scalar(255, 0, 0), int nDrawLineWidth = 5);
	static void		OnDrawOutline(cv::Mat& oFrame, cv::RotatedRect	mxRect, cv::Scalar oRGB = cv::Scalar(255, 0, 0), int nDrawLineWidth = 5);
	static void		OnDrawOutline(cv::Mat& oFrame, cv::Rect	mxRect, cv::Scalar oRGB = cv::Scalar(255, 0, 0), int nDrawLineWidth = 5);
	static double	OnImageMatch(std::string sImageFileNameA, cv::Rect& oRC0, std::string sImageFileName, cv::Rect& oRC1, int method = cv::TM_CCOEFF_NORMED);
	static double	OnImageMatch(cv::Mat& oImg0, cv::Rect& oRC0,cv::Mat& oImg1,cv::Rect& oRC1, int method= cv::TM_CCOEFF_NORMED);
	static void		OnMakeSortPoints(cv::Point2f verticess[4]);/* 四点排序 */
	//===========================================================================================================================================
public:// Create BY jetleex 2023-01-06 取得某种颜色的结果图像
	static cv::Mat	GetImageColor(std::string sImageFileName, int nColorIndex = EAO_HSV_TC_READ);
	static cv::Mat	GetImageColor(cv::Mat& oFrame,int nColorIndex= EAO_HSV_TC_READ);
	static cv::Mat	GetImageMultipleColor(std::string sImageFileName, int nColorcomplex);/* 取得多种颜色混合的图像 */
	static cv::Mat	GetImageMultipleColor(cv::Mat& oFrame, int nColorcomplex);
	static cv::Mat	GetImageExceptColor(std::string sImageFileName, int nColorIndex = EAO_HSV_TC_READ);/* 把某个颜色排除之外的图像 */
	static cv::Mat	GetImageExceptColor(cv::Mat& oFrame,int nColorIndex= EAO_HSV_TC_READ);
	//===========================================================================================================================================
public://Create BY jetleex 2023-01-26 基础计算
	static double  getLinesAngle(cv::Point pa, cv::Point pb, cv::Point pc);
	static double  getDistance(cv::Point pointO, cv::Point pointA);
private:
	std::vector<std::vector<cv::Point>> m_oContours;
	std::vector<cv::Vec4i>				m_oHierarchy;
	cv::Mat								m_oSRCFrame;
	char								m_strErrorText[4096];
public:
	static int							OnReadContour(cv::Mat& oFrame, std::vector<std::vector<cv::Point>>& oContours, std::vector<cv::Vec4i>& oHierarchy);
	static double						OnReadContourArea(cv::Mat& oFrame,double& dblGirth/* 周长 */,int nBiggest=0);
	static double						OnReadContourMaxArea(cv::Mat& oFrame,double& dblGirth/* 周长 */, std::vector<cv::Point>& xcontour,cv::RotatedRect* minRect=NULL, cv::Rect* xRect=NULL);
public:/* 按照面积大小排序，面积大的在前 */
	static bool							OnEAOSoftCompareContourAreas(std::vector<cv::Point> contour1, std::vector<cv::Point> contour2);
	double								m_dblMinMatch;
	/*在用户图像中搜索模板图像,返回位置和匹配度*/
	static int							OnFind(cv::Mat& oTemplateFrame, cv::Mat& oUserFrame,OUT cv::Rect& oImgSite,double dblMinMatch=.45,int method = cv::TM_CCOEFF_NORMED,double* dblMatchValue=NULL);
public:/* PHash算法图像检索 Create by jetleex 2022-07-05 */
	/* 计算两幅图哈希值之间的汉明距离，汉明距离越大，两图片越不相似。
	如果不相同的数据位数不超过5，就说明两张图像很相似；如果大于10，就说明这是两张不同的图像。*/
	static int							OnPHashHammingDistance(cv::Mat& oFrameA, cv::Mat& oFrameB);
	static int							OnPHashFingerPrint(cv::Mat& oFrame, cv::Mat* hash);
	static int							OnPHashFingerPrint(cv::Mat& oFrame, int* nHashCode=NULL/* 8x8数组 */,char* sHashCode=NULL);
	static int							OnPHashFingerPrint(char* strImageFileName, int* nHashCode=NULL/* 8x8数组 */,char* sHashCode=NULL);
	static int							OnPHashFinger2File(char* strImageFileName, char* strDataFileName=NULL);
	static int							OnPHashFinger2File(cv::Mat& oFrame, char* strDataFileName);
public:/* SSIM取值范围[0,1]，值越大，表示图像失真越小. Create by jetleex 2022-07-05  */
	static cv::Scalar					getMSSIM(const cv::Mat& i1, const cv::Mat& i2);
	/* PSNR 返回一个浮点数在30和50之间，(数值越高，相符程度越高). */
	static double						getPSNR(const cv::Mat& I1, const cv::Mat& I2);/* PSNR值越大，就代表失真越少。 */

public:/* 划线 */
	static void							draw_dotted_line1(cv::Mat img, cv::Point2f p1, cv::Point2f p2, cv::Scalar color, int thickness);/* 画出由点组成的虚线 */
	static void							draw_dotted_line2(cv::Mat img, cv::Point2f p1, cv::Point2f p2, cv::Scalar color, int thickness);/* 画出由线组成的虚线 */
};




/*

	void fillPoly(Mat& img, const Point** pts, const int* npts, int ncontours, const Scalar& color, int lineType=8, int shift=0,Point offset=Point() );
	img：		在img表示的图像上绘制
	pts：		是指向多边形数组的指针，必须是const修饰的
	npts：		是多边形顶点个数的数组名
	ncontours：	是绘制多边形的个数
	color：		是填充的颜色

	//创建一个二维数组，每一行存储一个多边形的点,总共存储了两个多边形的点
	Point p[2][5] = {{Point(100, 100), Point(150, 50), Point(180, 90), Point(10, 190), Point(200, 267)},
					 {Point(360, 410), Point(700, 650), Point(334,456), Point(531, 463), Point(384, 634)}};
	const Point *pp[] ={p[0], p[1]};//这个指针数组存储每一个多边形的定点所在的一维数组的地址
	int n[] = {5, 5};//这个数组存储每一个多边形的定点个数
	cv::fillPoly(src, pp, n, 2, Scalar(255, 255, 0));//绘制两个个填充多边形








	void polylines(Mat& img, const Point** pts, const int* npts, int ncontours, bool isClosed, const Scalar& color, int thickness=1, int lineType=8, int shift=0 );

	img：		在img表示的图像上绘制
	pts：		是指向多边形数组的指针，必须是const修饰的
	npts：		是多边形顶点个数的数组名
	ncontours：	绘制多边形的个数
	isClosed：	表示多边形是否闭合，1表示闭合，0表示不闭合
	color：		是填充的颜色

	//创建一个二维数组，每一行存储一个多边形的点,总共存储了两个多边形的点
	Point p[2][5] = {{Point(100, 100), Point(150, 50), Point(180, 90), Point(10, 190), Point(200, 267)},
					 {Point(360, 410), Point(700, 650), Point(334,456), Point(531, 463), Point(384, 634)}};
	const Point *pp[] ={p[0], p[1]};//这个指针数组存储每一个多边形的定点所在的一维数组的地址
	int n[] = {5, 5};//这个数组存储每一个多边形的定点个数
	cv::polylines(src, pp, n, 2, 1, Scalar(255, 255, 0), 1);//绘制两个不填充的多边形

*/

#endif//__EAOSOFT_JETLEEX_IMAGE_MATCH_SHAPE_20220304_114178_HXX__

