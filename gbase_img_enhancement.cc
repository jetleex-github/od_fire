#include"stdafx.h"
#include "gbase_img_enhancement.h"
#include "gbase_dev_camera.h"

//https://blog.csdn.net/matt45m/article/details/104673585/?utm_medium=distribute.pc_relevant.none-task-blog-2~default~baidujs_baidulandingword~default-5--blog-47831385.pc_relevant_3mothn_strategy_and_data_recovery&spm=1001.2101.3001.4242.4&utm_relevant_index=8
void GMRCImageEnhancement::colorEnhancement(cv::Mat &src, cv::Mat &dst, int filter)
{

	cv::Mat orig_img = src.clone();
	cv::Mat simg;

	if (orig_img.channels() != 1)
		cvtColor(orig_img, simg, CV_BGR2GRAY);
	else
		return;

	long int N = simg.rows*simg.cols;

	int histo_b[256];
	int histo_g[256];
	int histo_r[256];

	for (int i = 0; i < 256; i++)
	{
		histo_b[i] = 0;
		histo_g[i] = 0;
		histo_r[i] = 0;
	}
	cv::Vec3b intensity;

	for (int i = 0; i < simg.rows; i++)
	{
		for (int j = 0; j < simg.cols; j++)
		{
			intensity = orig_img.at<cv::Vec3b>(i, j);

			histo_b[intensity.val[0]] = histo_b[intensity.val[0]] + 1;
			histo_g[intensity.val[1]] = histo_g[intensity.val[1]] + 1;
			histo_r[intensity.val[2]] = histo_r[intensity.val[2]] + 1;
		}
	}

	for (int i = 1; i < 256; i++)
	{
		histo_b[i] = histo_b[i] + filter * histo_b[i - 1];
		histo_g[i] = histo_g[i] + filter * histo_g[i - 1];
		histo_r[i] = histo_r[i] + filter * histo_r[i - 1];
	}

	int vmin_b = 0;
	int vmin_g = 0;
	int vmin_r = 0;
	int s1 = 3;
	int s2 = 3;

	while (histo_b[vmin_b + 1] <= N * s1 / 100)
	{
		vmin_b = vmin_b + 1;
	}
	while (histo_g[vmin_g + 1] <= N * s1 / 100)
	{
		vmin_g = vmin_g + 1;
	}
	while (histo_r[vmin_r + 1] <= N * s1 / 100)
	{
		vmin_r = vmin_r + 1;
	}

	int vmax_b = 255 - 1;
	int vmax_g = 255 - 1;
	int vmax_r = 255 - 1;

	while (histo_b[vmax_b - 1] > (N - ((N / 100)*s2)))
	{
		vmax_b = vmax_b - 1;
	}
	if (vmax_b < 255 - 1)
	{
		vmax_b = vmax_b + 1;
	}
	while (histo_g[vmax_g - 1] > (N - ((N / 100)*s2)))
	{
		vmax_g = vmax_g - 1;
	}
	if (vmax_g < 255 - 1)
	{
		vmax_g = vmax_g + 1;
	}
	while (histo_r[vmax_r - 1] > (N - ((N / 100)*s2)))
	{
		vmax_r = vmax_r - 1;
	}
	if (vmax_r < 255 - 1)
	{
		vmax_r = vmax_r + 1;
	}

	for (int i = 0; i < simg.rows; i++)
	{
		for (int j = 0; j < simg.cols; j++)
		{

			intensity = orig_img.at<cv::Vec3b>(i, j);

			if (intensity.val[0] < vmin_b)
			{
				intensity.val[0] = vmin_b;
			}
			if (intensity.val[0] > vmax_b)
			{
				intensity.val[0] = vmax_b;
			}


			if (intensity.val[1] < vmin_g)
			{
				intensity.val[1] = vmin_g;
			}
			if (intensity.val[1] > vmax_g)
			{
				intensity.val[1] = vmax_g;
			}

			if (intensity.val[2] < vmin_r)
			{
				intensity.val[2] = vmin_r;
			}
			if (intensity.val[2] > vmax_r)
			{
				intensity.val[2] = vmax_r;
			}

			orig_img.at<cv::Vec3b>(i, j) = intensity;
		}
	}

	for (int i = 0; i < simg.rows; i++)
	{
		for (int j = 0; j < simg.cols; j++)
		{

			intensity = orig_img.at<cv::Vec3b>(i, j);
			intensity.val[0] = (intensity.val[0] - vmin_b) * 255 / (vmax_b - vmin_b);
			intensity.val[1] = (intensity.val[1] - vmin_g) * 255 / (vmax_g - vmin_g);
			intensity.val[2] = (intensity.val[2] - vmin_r) * 255 / (vmax_r - vmin_r);
			orig_img.at<cv::Vec3b>(i, j) = intensity;
		}
	}


	cv::Mat blurred;
	double sigma = 1;
	double threshold = 50;
	double amount = 1;
	GaussianBlur(orig_img, blurred, cv::Size(), sigma, sigma);
	cv::Mat lowContrastMask = abs(orig_img - blurred) < threshold;
	cv::Mat sharpened = orig_img * (1 + amount) + blurred * (-amount);
	orig_img.copyTo(sharpened, lowContrastMask);
	dst = sharpened.clone();
}
/*
	色彩增强不同于彩色图像增强，图像增强的一般处理方式为直方图均衡化等，目的是为了增强图像局部以及整体对比度。
	而色彩增强的目的是为了使的原有的不饱和的色彩信息变得饱和、丰富起来。
	对应于Photoshop里面的“色相/饱和度”调节选项里面对饱和度的操作。色彩增强的过程，并不改变原有彩色图像的颜色以及亮度信息。

	在我的色彩增强算法模块里面，始终只针对色彩饱和度(Saturation)信息做研究，调整。
	这样的话，那就不得不介绍HSV颜色空间了，H代表Hue（色彩），S代表Saturation（饱和度），V代表Value，也可用B表示（Brightness，明度），HSV空间也可称作HSB空间。

	在HSV空间中，Hue通道的取值从0-360°变化时，颜色从红->黄->绿->青->蓝逐步变化。Saturation从0->1变化时，色彩逐渐加深变成纯色（pure）。
		Value值从0->1变化时，图像整体亮度增加，V值为0时，图像为全黑，V值为1时，图像为全白。

	https://blog.csdn.net/u013626386/article/details/47831385?spm=1001.2101.3001.6650.3&utm_medium=distribute.pc_relevant.none-task-blog-2%7Edefault%7EBlogCommendFromBaidu%7ERate-3-47831385-blog-112292456.pc_relevant_3mothn_strategy_and_data_recovery&depth_1-utm_source=distribute.pc_relevant.none-task-blog-2%7Edefault%7EBlogCommendFromBaidu%7ERate-3-47831385-blog-112292456.pc_relevant_3mothn_strategy_and_data_recovery&utm_relevant_index=6
*/
void GMRCImageEnhancement::SaturationEnhancement(cv::Mat &src, cv::Mat &dst)
{
	cv::Mat srcHSV, sat, satAdj, dstMerge;     //sat - saturation饱和度分量
	std::vector<cv::Mat> channels, channels1;
	double p1, p2, p3;

	cvtColor(src, srcHSV, CV_BGR2HSV);
	split(srcHSV, channels);
	split(srcHSV, channels1);
	sat = channels.at(1);
	cv::Scalar m = mean(sat);

	if (m(0) <= 51.5)
	{
		p1 = -0.002714, p2 = 0.9498, p3 = -0.5073; // AfxMessageBox("High Color Enhancement!");
	}//高
	else if (m(0) > 38.5 && m(0) <= 89.5)
	{
		p1 = -0.001578, p2 = 0.6238, p3 = -0.1514;// AfxMessageBox("Middle Color Enhancement!");
	}//中
	else if (m(0) > 89.5 && m(0) <= 127.5)
	{
		p1 = -0.0006512, p2 = 0.2639, p3 = -0.9246;// AfxMessageBox("Low Color Enhancement!");
	}//低
	else
	{
		p1 = 0, p2 = 0, p3 = 0;// AfxMessageBox("No Color Enhancement!");
	}

	satAdj = sat;
	for (int i = 0; i < sat.rows; i++)
	{
		for (int j = 0; j < sat.cols; j++)
		{
			uchar val = sat.at<uchar>(i, j);
			satAdj.at<uchar>(i, j) = (val + p1 * val * val + p2 * val + p3);
		}
	}

	channels1.at(1) = satAdj;
	merge(channels1, dstMerge);
	cvtColor(dstMerge, dst, CV_HSV2BGR);
}


/* 
	Tenengrad梯度方法利用Sobel算子分别计算水平和垂直方向的梯度，同一场景下梯度值越高，图像越清晰。
	以下是具体实现，这里衡量的指标是经过Sobel算子处理后的图像的平均灰度值，值越大，代表图像越清晰。
*/
double GMRCImageEnhancement::GetDefinitionTenengrad(cv::Mat &src)
{
	cv::Mat imageGrey;
	if (src.channels() == 3)
		cvtColor(src, imageGrey, CV_RGB2GRAY);
	cv::Mat imageSobel;
	cv::Sobel(imageGrey, imageSobel, CV_16U, 1, 1);
	//图像的平均灰度
	double meanValue = 0.0;
	meanValue = mean(imageSobel)[0];
	return meanValue;
}
/* 
	Laplacian梯度,数据越大，图像越清晰 
*/
double GMRCImageEnhancement::GetDefinitionLaplacian(cv::Mat &src)
{
	cv::Mat imageGrey;
	if (src.channels() == 3)
		cvtColor(src, imageGrey, CV_RGB2GRAY);
	cv::Mat imageSobel;
	cv::Laplacian(imageGrey, imageSobel, CV_16U, 1, 1);
	//图像的平均灰度
	double meanValue = 0.0;
	meanValue = mean(imageSobel)[0];
	return meanValue;
}
/*
方差是概率论中用来考察一组离散数据和其期望（即数据的均值）之间的离散（偏离）成都的度量方法。
	方差较大，表示这一组数据之间的偏差就较大，组内的数据有的较大，有的较小，分布不均衡；
	方差较小，表示这一组数据之间的偏差较小，组内的数据之间分布平均，大小相近。

对焦清晰的图像相比对焦模糊的图像，它的数据之间的灰度差异应该更大，即它的方差应该较大，
	可以通过图像灰度数据的方差来衡量图像的清晰度，方差越大，表示清晰度越好。

*/
double GMRCImageEnhancement::GetDefinitionVariance(cv::Mat &src)/* 图像灰度数据的方差来衡量图像的清晰度，方差越大，表示清晰度越好。 */
{
	cv::Mat imageGrey;
	if (src.channels() == 3)
		cv::cvtColor(src, imageGrey, CV_RGB2GRAY);
	cv::Mat meanValueImage;
	cv::Mat meanStdValueImage;
	
	//求灰度图像的标准差
	cv::meanStdDev(imageGrey, meanValueImage, meanStdValueImage);
	double meanValue = 0.0;
	meanValue = meanStdValueImage.at<double>(0, 0);
	return meanValue;
}
/*
	Brenner 梯度函数是最简单的梯度评价函数，它只是简单的计算相邻两个像素灰度差的平方
	https://blog.51cto.com/u_15457455/4806668
*/
double GMRCImageEnhancement::GetDefinitionBrenner(cv::Mat &src)
{
	cv::Mat gray_img;
	if (src.channels() == 3)
		cv::cvtColor(src, gray_img, CV_BGR2GRAY);
	else
		gray_img = src;
	//if (gray_img.depth() == CV_16U || gray_img.depth() == CV_16S)
		
	double result = .0f;
	for (int i = 0; i < gray_img.rows; ++i)
	{
		uchar *data = gray_img.ptr<uchar>(i);
		for (int j = 0; j < gray_img.cols - 2; ++j)
			result += pow(data[j + 2] - data[j], 2);
	}
	return result / gray_img.total();
	
}
/*
	SMD（灰度方差）函数 
	当完全聚焦时，图像最清晰，图像中的高频分量也最多，故可将灰度变化作为聚焦评价的依据
	https://blog.51cto.com/u_15457455/4806668
*/
double GMRCImageEnhancement::GetDefinitionSMD(cv::Mat &src)
{
	cv::Mat gray_img, smd_image_x, smd_image_y, G;
	if (src.channels() == 3)
		cv::cvtColor(src, gray_img, CV_BGR2GRAY);
	

	cv::Mat kernel_x(3, 3, CV_32F, cv::Scalar(0));
	kernel_x.at<float>(1, 2) = -1.0;
	kernel_x.at<float>(1, 1) = 1.0;
	cv::Mat kernel_y(3, 3, CV_32F, cv::Scalar(0));
	kernel_y.at<float>(0, 1) = -1.0;
	kernel_y.at<float>(1, 1) = 1.0;
	cv::filter2D(gray_img, smd_image_x, gray_img.depth(), kernel_x);
	cv::filter2D(gray_img, smd_image_y, gray_img.depth(), kernel_y);

	smd_image_x = cv::abs(smd_image_x);
	smd_image_y = cv::abs(smd_image_y);
	G = smd_image_x + smd_image_y;

	return cv::mean(G)[0];
}
/*
	SMD2 （灰度方差乘积）函数
	灰度差分评价函数具有较好的计算性能，但其缺点也很明显，即在焦点附近灵敏度不高，即该函数在极值点附近过于平坦，从而导致聚焦精度难以提高。
	在文章《一种快速高灵敏度聚焦评价函数》中提出了一种新的评价函数，称之为灰度方差乘积法，即对每一个像素领域两个灰度差相乘后再逐个像素累加
	https://blog.51cto.com/u_15457455/4806668
*/
double GMRCImageEnhancement::GetDefinitionSMD2(cv::Mat &src)
{
	try
	{
		cv::Mat gray_img, smd_image_x, smd_image_y, G;
		if (src.channels() == 3)
			cv::cvtColor(src, gray_img, CV_BGR2GRAY);
		else
			gray_img = src;

		cv::Mat kernel_x(3, 3, CV_32F, cv::Scalar(0));
		kernel_x.at<float>(1, 2) = -1.0;
		kernel_x.at<float>(1, 1) = 1.0;
		cv::Mat kernel_y(3, 3, CV_32F, cv::Scalar(0));
		kernel_y.at<float>(1, 1) = 1.0;
		kernel_y.at<float>(2, 1) = -1.0;
		cv::filter2D(gray_img, smd_image_x, gray_img.depth(), kernel_x);
		cv::filter2D(gray_img, smd_image_y, gray_img.depth(), kernel_y);

		smd_image_x = cv::abs(smd_image_x);
		smd_image_y = cv::abs(smd_image_y);
		cv::multiply(smd_image_x, smd_image_y, G);

		return cv::mean(G)[0];
	}
	catch (cv::Exception& ecv)
	{
		return 0.0;
	}
	catch (...)
	{
		return 0.0;
	}
}
/*
	能量梯度函数
	能量梯度函数更适合实时评价图像清晰度
*/
double GMRCImageEnhancement::GetDefinitionEnergyGradient(cv::Mat &image)
{
	try
	{
		cv::Mat gray_img, smd_image_x, smd_image_y, G;
		if (image.channels() == 3)
			cv::cvtColor(image, gray_img, CV_BGR2GRAY);
		else
			gray_img = gray_img;

		cv::Mat kernel_x(3, 3, CV_32F, cv::Scalar(0));
		kernel_x.at<float>(1, 2) = -1.0;
		kernel_x.at<float>(1, 1) = 1.0;
		cv::Mat kernel_y(3, 3, CV_32F, cv::Scalar(0));
		kernel_y.at<float>(1, 1) = 1.0;
		kernel_y.at<float>(2, 1) = -1.0;
		cv::filter2D(gray_img, smd_image_x, gray_img.depth(), kernel_x);
		cv::filter2D(gray_img, smd_image_y, gray_img.depth(), kernel_y);

		cv::multiply(smd_image_x, smd_image_x, smd_image_x);
		cv::multiply(smd_image_y, smd_image_y, smd_image_y);
		G = smd_image_x + smd_image_y;

		return cv::mean(G)[0];
	}
	catch (cv::Exception& ecv)
	{
		return 0.0;
	}
	catch (...)
	{
		return 0.0;
	}
}
/*
	EAV点锐度算法函数
	该算法只对图像的特定边缘区域做统计，能否代表整幅图像的清晰度仍有疑问，此外计算前需人工选定边缘区域，不便实现程序运算的自动化，因为王鸿南等在论文 图像清晰度评价方法研究 中对上述算法进行了改进，改进如下：

	将针对边缘的梯度计算改为逐个像素领域梯度的计算，以便算法能对图像的整体进行评价，并使算法实现自动化。
	对方格像素 8 领域的灰度变化进行距离加权，水平和垂直方向的权重为1，而45度和135度方向的权重为 。
	对计算结果按图像的大小进行规格化，以便于图像的对比。

	https://blog.51cto.com/u_15457455/4806668
*/
double GMRCImageEnhancement::GetDefinitionEAV(cv::Mat &image)
{
	cv::Mat gray_img, smd_image_x, smd_image_y, G;
	if (image.channels() == 3)
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	else
		gray_img = image;

	double result = .0f;
	for (int i = 1; i < gray_img.rows - 1; ++i) 
	{
		uchar *prev = gray_img.ptr<uchar>(i - 1);
		uchar *cur = gray_img.ptr<uchar>(i);
		uchar *next = gray_img.ptr<uchar>(i + 1);
		for (int j = 0; j < gray_img.cols; ++j) 
		{
			result += (abs(prev[j - 1] - cur[i])*0.7 + abs(prev[j] - cur[j]) + abs(prev[j + 1] - cur[j])*0.7 +
				abs(next[j - 1] - cur[j])*0.7 + abs(next[j] - cur[j]) + abs(next[j + 1] - cur[j])*0.7 +
				abs(cur[j - 1] - cur[j]) + abs(cur[j + 1] - cur[j]));
		}
	}

	return result / gray_img.total();
}
void GMRCImageEnhancement::ComputBlurIQA(cv::Mat &src, float &blur_mean, float &blur_ratio)/* 模糊检测  */
{
	cv::Mat gray_img = src.clone();
	//计算水平/竖直差值获取梯度图
	cv::Mat grad_h, grad_v;
	cv::Mat kernel_h = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_h.at<float>(0, 1) = -1;
	kernel_h.at<float>(2, 1) = 1;
	cv::filter2D(gray_img, grad_h, CV_32FC1, kernel_h);
	cv::Mat kernel_v = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_v.at<float>(1, 0) = -1;
	kernel_v.at<float>(1, 2) = 1;
	cv::filter2D(gray_img, grad_v, CV_32FC1, kernel_v);

	//获取候选边缘点
	//筛选条件：D_h > D_mean
	float mean = static_cast<float>(cv::mean(grad_v)[0]);
	cv::Mat mask = grad_h > mean;
	mask = mask / 255;
	mask.convertTo(mask, CV_32FC1);
	cv::Mat C_h;
	cv::multiply(grad_h, mask, C_h);


	//进一步筛选边缘点
	//筛选条件：C_h(x,y) > C_h(x,y-1) and C_h(x,y) > C_h(x,y+1)
	cv::Mat edge = cv::Mat::zeros(C_h.rows, C_h.cols, CV_8UC1);
	for (int i = 1; i < C_h.rows - 1; ++i) {
		float *prev = C_h.ptr<float>(i - 1);
		float *cur = C_h.ptr<float>(i);
		float *next = C_h.ptr<float>(i + 1);
		uchar *data = edge.ptr<uchar>(i);
		for (int j = 0; j < C_h.cols; ++j) {
			if (prev[j] < cur[j] && next[j] < cur[j]) {
				data[j] = 1;
			}
		}
	}

	//检测边缘点是否模糊
	//获取inverse blur
	cv::Mat A_h = grad_h / 2;
	cv::Mat BR_h = cv::Mat(gray_img.size(), CV_32FC1);
	gray_img.convertTo(gray_img, CV_32FC1);
	cv::absdiff(gray_img, A_h, BR_h);
	cv::divide(BR_h, A_h, BR_h);
	cv::Mat A_v = grad_v / 2;
	cv::Mat BR_v;
	cv::absdiff(gray_img, A_v, BR_v);
	cv::divide(BR_v, A_v, BR_v);

	cv::Mat inv_blur = cv::Mat::zeros(BR_v.rows, BR_v.cols, CV_32FC1);
	for (int i = 0; i < inv_blur.rows; ++i) {
		float *data_v = BR_v.ptr<float>(i);
		float *data = inv_blur.ptr<float>(i);
		float *data_h = BR_h.ptr<float>(i);
		for (int j = 0; j < inv_blur.cols; ++j) {
			data[j] = data_v[j] > data_h[j] ? data_v[j] : data_h[j];
		}
	}
	//获取最终模糊点
	cv::Mat blur = inv_blur < 0.1 / 255;
	blur.convertTo(blur, CV_32FC1);

	//计算边缘模糊的均值和比例
	int sum_inv_blur = cv::countNonZero(inv_blur);
	int sum_blur = cv::countNonZero(blur);
	int sum_edge = cv::countNonZero(edge);
	blur_mean = static_cast<float>(sum_inv_blur) / sum_blur;
	blur_ratio = static_cast<float>(sum_blur) / sum_edge;
}
void GMRCImageEnhancement::ComputeNoiseIQA(cv::Mat &gray_img, float &noise_mean, float &noise_ratio)/* 噪点检测 */
{
	//均值滤波去除噪声对边缘检测的影响
	cv::Mat blur_img;
	cv::blur(gray_img, blur_img, cv::Size(3, 3));

	//进行竖直方向边缘检测
	cv::Mat grad_h, grad_v;
	cv::Mat kernel_h = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_h.at<float>(0, 1) = -1;
	kernel_h.at<float>(2, 1) = 1;
	cv::filter2D(gray_img, grad_h, CV_32FC1, kernel_h);
	cv::Mat kernel_v = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_v.at<float>(1, 0) = -1;
	kernel_v.at<float>(1, 2) = 1;
	cv::filter2D(gray_img, grad_v, CV_32FC1, kernel_v);

	//筛选候选点
	//水平/竖直梯度的均值
	float D_h_mean = .0f, D_v_mean = .0f;
	D_h_mean = static_cast<float>(cv::mean(grad_h)[0]);
	D_v_mean = static_cast<float>(cv::mean(grad_v)[0]);

	//获取候选噪声点
	cv::Mat N_cand = cv::Mat::zeros(gray_img.rows, gray_img.cols, CV_32FC1);
	for (int i = 0; i < gray_img.rows; ++i) {
		float *data_h = grad_h.ptr<float>(i);
		float *data_v = grad_v.ptr<float>(i);
		float *data = N_cand.ptr<float>(i);
		for (int j = 0; j < gray_img.cols; ++j) {
			if (data_v[j] < D_v_mean && data_h[j] < D_h_mean) {
				data[j] = data_v[j] > data_h[j] ? data_v[j] : data_h[j];
			}
		}
	}

	//最终的噪声点
	float N_cand_mean = static_cast<float>(cv::mean(N_cand)[0]);
	cv::Mat mask = (N_cand > N_cand_mean) / 255;
	mask.convertTo(mask, CV_32FC1);
	cv::Mat N;
	cv::multiply(N_cand, mask, N);

	//计算噪声的均值和比率
	float sum_noise = static_cast<float>(cv::sum(N)[0]);
	int sum_noise_cnt = cv::countNonZero(N);
	noise_mean = sum_noise / (sum_noise_cnt + 0.0001);
	noise_ratio = static_cast<float>(sum_noise_cnt) / N.total();
}
double GMRCImageEnhancement::IQABlurNoise(cv::Mat &image)/* 对模糊和噪声进行无参考图像质量评估   */
{
	cv::Mat gray_img = cv::Mat(image.size(), CV_8UC1);
	if (image.channels() == 3) 
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	

	//1、模糊检测
	float blur_mean = 0.f, blur_ratio = 0.f;
	ComputBlurIQA(gray_img, blur_mean, blur_ratio);

	//2、噪声点检测
	float noise_mean = 0.f, noise_ratio = 0.f;
	ComputeNoiseIQA(gray_img, noise_mean, noise_ratio);

	//3、噪声和模糊的组合
	double result = 1 - (blur_mean + 0.95*blur_ratio + 0.3*noise_mean + 0.75*noise_ratio);
	return result;
}
/*
失焦检测。

        失焦的主要表现就是画面模糊，衡量画面模糊的主要方法就是梯度的统计特征，通常梯度值越高，画面的边缘信息越丰富，图像越清晰。
		需要注意的是梯度信息与每一个视频本身的特点有关系，如果画面中本身的纹理就很少，即使不失焦，梯度统计信息也会很少，
		对监控设备失焦检测需要人工参与的标定过程，由人告诉计算机某个设备正常情况下的纹理信息是怎样的。
/******************************************************************************** 
*函数描述：  DefRto 计算并返回一幅图像的清晰度    
*函数参数： frame  彩色帧图 
*函数返回值：double   清晰度表示值，针对该视频，当清晰度小于10为模糊，大于14为清楚                   
*********************************************************************************/
double GMRCImageEnhancement::XVideoDefRto(cv::Mat frame)/* 失焦检测 */
{
	cv::Mat gray;
	IplImage *img = NULL;
	if (frame.channels() == 3)
	{
		cvtColor(frame, gray, CV_BGR2GRAY);
		GMRCBaseCameraDev::cvMat2Image(gray,&img);
	}
	else
		GMRCBaseCameraDev::cvMat2Image(frame,&img);
	double temp = 0;
	double DR = 0;
	int i, j;//循环变量  
	int height = img->height;
	int width = img->width;
	int step = img->widthStep / sizeof(uchar);
	uchar *data = (uchar*)img->imageData;
	double num = width * height;

	for (i = 0; i < height; i++)
	{
		for (j = 0; j < width; j++)
		{
			temp += sqrt((pow((double)(data[(i + 1)*step + j] - data[i*step + j]), 2) + pow((double)(data[i*step + j + 1] - data[i*step + j]), 2)));
			temp += abs(data[(i + 1)*step + j] - data[i*step + j]) + abs(data[i*step + j + 1] - data[i*step + j]);
		}
	}
	DR = temp / num;
	if (img != NULL)
		cvReleaseImage(&img);
	return DR;
}
/*
色偏检测。

        网上常用的一种方法是将RGB图像转变到CIE L*a*b*空间，其中L*表示图像亮度，a*表示图像红/绿分量，b*表示图像黄/蓝分量。
		通常存在色偏的图像，在a*和b*分量上的均值会偏离原点很远，方差也会偏小；通过计算图像在a*和b*分量上的均值和方差，
		就可评估图像是否存在色偏。计算CIE L*a*b*空间是一个比较繁琐的过程，好在OpenCV提供了现成的函数，因此整个过程也不复杂。
/******************************************************************************************** 
*函数描述：  calcCast    计算并返回一幅图像的色偏度以及，色偏方向    
*函数参数：  InputImg    需要计算的图片，BGR存放格式，彩色（3通道），灰度图无效 
*           cast        计算出的偏差值，小于1表示比较正常，大于1表示存在色偏 
*           da          红/绿色偏估计值，da大于0，表示偏红；da小于0表示偏绿 
*           db          黄/蓝色偏估计值，db大于0，表示偏黄；db小于0表示偏蓝 
*函数返回值： 返回值通过cast、da、db三个应用返回，无显式返回值 
https ://blog.51cto.com/u_15064627/4103043
*********************************************************************************************/
void GMRCImageEnhancement::XVideoColorException(cv::Mat InputImg, float& cast, float& da, float& db)/* 色偏检测 */
{
	cv::Mat LABimg;
	if (InputImg.channels() == 3)
		cvtColor(InputImg, LABimg, CV_BGR2Lab);//参考http://blog.csdn.net/laviewpbt/article/details/9335767  
									   //由于OpenCV定义的格式是uint8，这里输出的LABimg从标准的0～100，-127～127，-127～127，被映射到了0～255，0～255，0～255空间  
	float a = 0, b = 0;
	int HistA[256], HistB[256];
	for (int i = 0; i < 256; i++)
	{
		HistA[i] = 0;
		HistB[i] = 0;
	}
	for (int i = 0; i < LABimg.rows; i++)
	{
		for (int j = 0; j < LABimg.cols; j++)
		{
			a += float(LABimg.at<cv::Vec3b>(i, j)[1] - 128);//在计算过程中，要考虑将CIE L*a*b*空间还原 后同  
			b += float(LABimg.at<cv::Vec3b>(i, j)[2] - 128);
			int x = LABimg.at<cv::Vec3b>(i, j)[1];
			int y = LABimg.at<cv::Vec3b>(i, j)[2];
			HistA[x]++;
			HistB[y]++;
		}
	}
	da = a / float(LABimg.rows*LABimg.cols);
	db = b / float(LABimg.rows*LABimg.cols);
	float D = sqrt(da*da + db * db);
	float Ma = 0, Mb = 0;
	for (int i = 0; i < 256; i++)
	{
		Ma += abs(i - 128 - da)*HistA[i];//计算范围-128～127  
		Mb += abs(i - 128 - db)*HistB[i];
	}
	Ma /= float((LABimg.rows*LABimg.cols));
	Mb /= float((LABimg.rows*LABimg.cols));
	float M = sqrt(Ma*Ma + Mb * Mb);
	float K = D / M;
	cast = K;
	return;
}
/* 
亮度检测。

	亮度检测与色偏检测相似，计算图片在灰度图上的均值和方差，当存在亮度异常时，均值会偏离均值点（可以假设为128），方差也会偏小；
	通过计算灰度图的均值和方差，就可评估图像是否存在过曝光或曝光不足。函数如下：
******************************************************************************************************************************************************** 
*函数描述：  brightnessException     计算并返回一幅图像的色偏度以及，色偏方向    
*函数参数：  InputImg    需要计算的图片，BGR存放格式，彩色（3通道），灰度图无效 
*           cast        计算出的偏差值，小于1表示比较正常，大于1表示存在亮度异常；当cast异常时，da大于0表示过亮，da小于0表示过暗 
*函数返回值： 返回值通过cast、da两个引用返回，无显式返回值 
https ://blog.51cto.com/u_15064627/4103043
*********************************************************************************************************************************************************
*/
void GMRCImageEnhancement::XVideoBrightnessException(cv::Mat InputImg, float& cast, float& da)
{
	cv::Mat GRAYimg;
	if (InputImg.channels() == 3)
		cvtColor(InputImg, GRAYimg, CV_BGR2GRAY);
	float a = 0;
	int Hist[256];
	for (int i = 0; i < 256; i++)
		Hist[i] = 0;
	for (int i = 0; i < GRAYimg.rows; i++)
	{
		for (int j = 0; j < GRAYimg.cols; j++)
		{
			a += float(GRAYimg.at<uchar>(i, j) - 128);//在计算过程中，考虑128为亮度均值点  
			int x = GRAYimg.at<uchar>(i, j);
			Hist[x]++;
		}
	}
	da = a / float(GRAYimg.rows*InputImg.cols);
	float D = abs(da);
	float Ma = 0;
	for (int i = 0; i < 256; i++)
		Ma += abs(i - 128 - da)*Hist[i];

	Ma /= float((GRAYimg.rows*GRAYimg.cols));
	float M = abs(Ma);
	float K = D / M;
	cast = K;
	return;
}



/*
它首先将输入图像转换为灰度图像，然后使用 Sobel 算子计算图像的水平和垂直方向上的梯度，然后计算梯度幅度，
最后取幅度的平均值作为清晰度评分。

您可以通过调整阈值来对评分进行解释，以判断图像是否清晰。
通常情况下，评分越高表示图像越清晰。
您还可以根据具体需求对评分进行归一化或者使用其他清晰度评估方法来进一步改进该算法。
*/
double GMRCImageEnhancement::calculateSharpnessScore(cv::Mat& image)
{
	cv::Mat gray;
	cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

	// 计算图像的梯度
	cv::Mat gradX, gradY;
	cv::Sobel(gray, gradX, CV_32F, 1, 0);
	cv::Sobel(gray, gradY, CV_32F, 0, 1);

	// 计算梯度的幅度
	cv::Mat magnitude;
	cv::magnitude(gradX, gradY, magnitude);

	// 计算清晰度评分（梯度幅度的平均值）
	double score = cv::mean(magnitude)[0];
	return score;
}
/*
calculateNoiseLevel 函数计算了图像的噪声水平。它首先将输入图像转换为灰度图像，
然后使用 meanStdDev 函数计算灰度图像的均值和标准差。噪声水平被定义为图像的标准差。
标准差越高，图像中的噪声水平越高。

您可以通过调整阈值来解释噪声水平，以判断图像中是否存在噪声。
通常情况下，较低的标准差表示图像中较少的噪声。此外，您还可以考虑使用其他方法来检测不同类型的噪声，
例如高斯噪声、椒盐噪声等，以便更准确地评估图像的噪声水平。
*/
double GMRCImageEnhancement::calculateNoiseLevel(cv::Mat image)
{
	cv::Mat gray;
	cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

	// 计算图像的标准差
	cv::Scalar mean, stddev;
	cv::meanStdDev(gray, mean, stddev);

	// 计算噪声水平（使用标准差）
	double noiseLevel = stddev.val[0];
	return noiseLevel;
}









/*
遮挡检测
一、遮挡检测一般是摄像头被异物遮挡，呈现出整个场景或某一部分场景看不到的情况。被遮挡住的部分一般都呈偏黑色。

二、原理

把彩色图像二值化，偏黑的部分为前景，其他部分为背景。
对前景进行连通区域检测，求得最大连通区域面积。
该面积整幅图像面积的比较即为遮挡率。
*/
double GMRCImageEnhancement::SVRBlockDetect(const cv::Mat &srcImg)
{
	cv::Mat img, cont;
	cv::cvtColor(srcImg, img, CV_RGB2GRAY);
	cv::GaussianBlur(img, img, cv::Size(3, 3), 0, 0);
	cv::Canny(img, cont, 0, 0);

	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	// contour
	cv::findContours(cont, contours, hierarchy, CV_RETR_CCOMP, CV_CHAIN_APPROX_SIMPLE, cv::Point(0, 0));
	int sum1 = hierarchy.size();
	cv::Canny(img, cont, 0, 15);
	cv::findContours(cont, contours, hierarchy, CV_RETR_CCOMP, CV_CHAIN_APPROX_SIMPLE, cv::Point(0, 0));
	int sum2 = hierarchy.size();
	return (double)1 - (double)sum2 / (sum1 == 0 ? 1 : sum1);
}
/*
信号丢失检测
一、信号丢失检测也称无信号检测，一般当DVR/NVR某些通道没接上摄像头时，会显示黑屏无信号。
	而IPC无信号里无法返回任何图像信息，也就无法通过图像算法检测到。

二、原理

把彩色图像二值化，偏黑的部分为前景，其他部分为背景。
对前景进行连通区域检测，求得最大连通区域面积。
该面积整幅图像面积的比较即为信号丢失率。
*/
double GMRCImageEnhancement::SVRSignalDetect(const cv::Mat &srcImg)
{
	cv::Mat img;
	int width = srcImg.cols;
	int height = srcImg.rows;

	while (width > 352 && height > 288)
	{
		width >>= 1;
		height >>= 1;
	}

	cv::resize(srcImg, img, cv::Size(width, height));
	cv::cvtColor(img, img, cv::COLOR_RGB2GRAY);
	if (img.empty())
		return 0;
	//平滑处理
	int sizeW = 0.2 * img.cols;
	if (sizeW % 2 == 0)
		sizeW += 1;

	int sizeH = 0.3 * img.rows;
	if (sizeH % 2 == 0)
		sizeH += 1;

	cv::GaussianBlur(img, img, cv::Size(21, 21), 0, 0);
	//找出画面轮廓
	cv::Canny(img, img, 0, 0);

	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	//查找contour
	cv::findContours(img, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE, cv::Point(0, 0));
	int area = 10;
	double sum = 0;
	for (int i = 0; i < contours.size(); i++)
	{
		area = fabs(contourArea(contours[i]));
		sum++;
	}

	//扩大差距
	double imgArea = img.cols * img.rows;
	sum *= sum;

	double res = sum / imgArea;
	res *= res;
	return (double)1 - (res / 100 > 1 ? 1 : res / 100);
}
/*
亮度异常检测
一、亮度异常检测一般包括偏暗检测和偏亮检测，也有称过暗过亮检测。
	这算法简单，只需要一帧图像的亮度值作为判断就行。

二、原理

把彩色图像转化为灰度图像
求图像的平均灰度值G（整幅或ROI区域），该值就是图像的亮度值
定义阈值A，B。当G∈[0,A]认为图像偏暗，当G∈[B,255]认为图像偏亮

*/
double GMRCImageEnhancement::SVRBrightnessDetect(const cv::Mat &srcImg)
{
	cv::Mat img;
	cv::cvtColor(srcImg, img, CV_BGR2Lab);

	int br;
	double bright = 0.0;

	auto width = srcImg.cols;
	auto height = srcImg.rows;
	for (int r = 0; r < height; r++)
	{
		for (int c = 0; c < width; c++)
		{
			br = img.at<cv::Vec3b>(r, c)[0];
			bright += br / 2.55 / width / height;
		}
	}
	return bright / 100;
	
}
/*
雪花噪声检测
一、雪花噪声即椒盐噪声，以前黑白电视常见的噪声现象。

二、原理

准备0°，45°，90°，135°4个方向的卷积模板。
用图像先和四个模板做卷积，用四个卷积绝对值最小值Min来检测噪声点。
求灰度图gray与其中值滤波图median。
判断噪声点：fabs(median-gray)>10 && min>0.1。
噪声点占整幅图像的比较即为雪花噪声率。

*@brief 该函数为检测雪花噪点数函数。
*@return 返回一个double类型的数，数值为0-1之间。返回的数值越接近1，说明该图雪花噪点数越多。反之越少。
*/
double GMRCImageEnhancement::SVRSnowNoiseDetect(const cv::Mat &srcImg)
{
	cv::Mat img;
	if (srcImg.empty())
		return -1;
	if (srcImg.channels() == 1) //转换为单通道图
		img = srcImg;
	else
		cv::cvtColor(srcImg, img, cv::COLOR_BGR2GRAY);

	cv::Mat img_m;

	int width = img.cols;
	int height = img.rows;

	//对图像进行均值滤波去噪
	// cvSmo oth(img,img_m,CV_MEDIAN,3,img->nChannels);
	cv::Mat kernel_gauss = (cv::Mat_<double>(3, 3) << 1, 2, 1,
		2, 4, 2,
		1, 2, 1);
	kernel_gauss /= 16;

	filter2D(img, img_m, img.depth(), kernel_gauss, cv::Point(-1, -1));

	double psignal, pnoise; //信号功率   噪音功率
	int gray_a, gray_b;
	double snr; //信噪比

	psignal = 0;
	pnoise = 0;

	for (int r = 0; r < height; r++)
	{
		for (int c = 0; c < width; c++)
		{
			gray_a = img_m.at<uchar>(r, c);
			gray_b = img.at<uchar>(r, c);
			psignal += (double)gray_b * (double)gray_b / 255 / 255; //这里是求噪音所占信号的比例
			pnoise += (double)(gray_b - gray_a) * (double)(gray_b - gray_a) / 255 / 255;
		}
	}
	if (psignal < 1)
		psignal = 1;
	if (pnoise < 1)
		pnoise = 1;
	snr = 20 * log(((double)psignal) / ((double)pnoise));

	return snr; //返回信噪比，即图像质量
	
}
/*
模糊检测(清晰度检测)
一、模糊一般是摄像头焦距没调好造成的画面模糊。

二、原理

把图像分割成N*M的区域。
求每个区域的对比度：(max-min)/max.
求总的平均对比度即为模糊率。

*@brief 该函数为检测图片的清晰度度函数。
*@return 返回一个double类型的数，数值为0-1之间。返回的数值越接近1，说明该图越清晰。反之越模糊。
*/
double GMRCImageEnhancement::SVRSharpnessDetect(const cv::Mat &srcImg)
{
	//高斯模糊区域大小
	int gaussianSize = 3;

	cv::Mat img;

	if (srcImg.channels() != 1) //如果输入的图像不是单通道灰度图，则转换为灰度图
		cv::cvtColor(srcImg, img, cv::COLOR_BGR2GRAY);
	else
		img = srcImg;

	cv::Mat out;

	//进行高斯处理，处理的是指针img指向的内存，将处理后的数据交给out指针指向的内存，对每个像素周围gaussianSize*gaussianSize的区域进行高斯平滑处理（其实输入输出图像可以是相同的）
	cv::GaussianBlur(img, out, cv::Size(gaussianSize, gaussianSize), 0, 0);

	unsigned long d_Fver = 0, d_Fhor = 0, d_Bver = 0, d_Bhor = 0; //水平统计,垂直统计,F是原图,B是模糊图
	unsigned long vver = 0, vhor = 0;
	unsigned long s_Fver = 0, s_Fhor = 0, s_Vver = 0, s_Vhor = 0;
	double b_Fver = 0.0, b_Fhor = 0.0;
	double blur_F = 0.0;

	for (int r = 0; r < img.rows; r++)
	{
		for (int c = 0; c < img.cols; c++)
		{
			//垂直统计
			if (r != 0)                                                      //如果不是最上侧的点
				d_Fver = abs(img.at<uchar>(r, c) - img.at<uchar>(r - 1, c)); //与上侧点的像素值相减
			//水平统计
			if (c != 0) //如果不是最左侧的点，
				d_Fhor = abs(img.at<uchar>(r, c) - img.at<uchar>(r, c - 1));

			//垂直统计
			if (r != 0) //如果不是最上侧的点
				d_Bver = abs(out.at<uchar>(r, c) - out.at<uchar>(r - 1, c));
			//水平统计
			if (c != 0) //如果不是最左侧的点，
				d_Bhor = abs(out.at<uchar>(r, c) - out.at<uchar>(r, c - 1));

			vver = (d_Fver - d_Bver > 0) ? (d_Fver - d_Bver) : 0;
			vhor = (d_Fhor - d_Bhor > 0) ? (d_Fhor - d_Bhor) : 0;

			s_Fver += d_Fver;
			s_Fhor += d_Fhor;
			s_Vver += vver;
			s_Vhor += vhor;
		}
	}
	b_Fver = (s_Fver - s_Vver) / ((double)s_Fver + 1);
	b_Fhor = (s_Fhor - s_Vhor) / ((double)s_Fhor + 1);
	blur_F = (b_Fver > b_Fhor) ? b_Fver : b_Fhor;

	return 1 - blur_F;
}
//#include <opencv2/xfeatures2d.hpp>
/*
画面抖动检测
一、当摄像头立杆不稳或因车辆引起地面振动时，视频画面就会发生抖动。

二、原理

每隔N帧取一帧。
对取到的每帧进行特征点提取。
对检测的相邻2帧进行特征点匹配。
得到匹配矩阵，当匹配矩阵大于A时认为这2帧画面有抖动。
当抖动帧数大于B时认为画面发生抖动。

*@brief 该函数为检测视频抖动的函数。
*@param [in] img 为需要检测图片，为IplImage类型的指针
*@param [in] img_ref  为检测图片的参考图片，为IplImage类型的指针
*@param [out] x 待测图片与参考图的x轴方向上的偏移量
*@param [out] y 待测图片与参考图的y轴方向上的偏移量
*@return 返回函数执行的状态
*@retval 0 ִ执行成功
*@retval -1 匹配到的“关键点对”经过过滤筛选后，剩下的“点对”太少，可能会导致结果有较大的偏差

*/
int GMRCImageEnhancement::SVRJitterDetect(const cv::Mat &srcImg, const cv::Mat &srcImgRef, double &x, double &y)
{
	/*
	if (srcImg.empty() || srcImgRef.empty())
		return -1;

	cv::Mat img_1, img_2;
	cv::Mat img = srcImg.clone();
	cv::Mat img_ref = srcImgRef.clone();
	// cvShowImage("imgsrc",img);
	//设置roi区域
	cv::Rect roi;
	roi.x = 0;
	roi.y = img.rows / 5;
	roi.width = img.cols;
	roi.height = img.rows * 3 / 5;
	img = img(cv::Rect(roi.x, roi.y, roi.width, roi.height));
	img_ref = img_ref(cv::Rect(roi.x, roi.y, roi.width, roi.height));

	//图像缩放,宽度为800，高度按宽度的缩放比例缩放
	double scale = 1;
	cv::Mat imgScaled, img_refScaled;
	if (img.cols > 800)
	{
		// scale = (double)img.rows / 800;//缩放比例
		scale = (double)800 / (double)img.cols;
		cv::resize(img, imgScaled, cv::Size(800, scale * img.rows));
		cv::resize(img_ref, img_refScaled, cv::Size(800, scale * img.rows));
		img_1 = cv::Mat(imgScaled);
		img_2 = cv::Mat(img_refScaled);
	}
	else
	{
		img_1 = cv::Mat(img);
		img_2 = cv::Mat(img_ref);
	}

	//-- Step 1: Detect the keypoints using SURF Detector
	int minHessian = 400;
	cv::Ptr<cv::xfeatures2d::SURF> detector = cv::xfeatures2d::SURF::create();
	std::vector<cv::KeyPoint> keypoints_1, keypoints_2;

	detector->detect(img_1, keypoints_1);
	detector->detect(img_2, keypoints_2);
	if (keypoints_1.size() == 0 || keypoints_2.size() == 0)
	{
		return -1;
	}
	//-- Step 2: Calculate descriptors (feature vectors)
	cv::Ptr<cv::xfeatures2d::SURF> extractor = cv::xfeatures2d::SURF::create();
	cv::Mat descriptors_1, descriptors_2;
	extractor->compute(img_1, keypoints_1, descriptors_1);
	extractor->compute(img_2, keypoints_2, descriptors_2);

	//-- Step 3: Matching descriptor vectors using FLANN matcher
	cv::FlannBasedMatcher matcher;
	std::vector<cv::DMatch> matches;
	matcher.match(descriptors_1, descriptors_2, matches);

	double max_dist = 0;
	double min_dist = 100;

	//-- Quick calculation of max and min distances between keypoints
	for (int i = 0; i < descriptors_1.rows; i++)
	{
		double dist = matches[i].distance;
		if (dist < min_dist)
			min_dist = dist;
		if (dist > max_dist)
			max_dist = dist;
	}

	//-- Draw only "good" matches (i.e. whose distance is less than 2*min_dist )
	//-- PS.- radiusMatch can also be used here.
	std::vector<cv::DMatch> good_matches;

	//对匹配到的距离排序
	float *dist = (float *)malloc(descriptors_1.rows * sizeof(float));
	for (int i = 0; i < descriptors_1.rows; i++)
	{
		dist[i] = matches[i].distance;
	}
	std::sort(dist, dist + descriptors_1.rows);

	//取distance前50
	double dist_flag = 0;
	if (descriptors_1.rows < 50)
		dist_flag = matches[descriptors_1.rows - 1].distance;
	else
		dist_flag = dist[50];
	for (int k = 0, cnt_k = 0; k < matches.size() && cnt_k < 50; k++)
	{
		//去除图像上方和下方1/5的字幕区域
		if (matches[k].distance <= dist_flag)
		{
			//	if( keypoints_1[matches[k].queryIdx].pt.y>img_1.rows/5 && keypoints_1[matches[k].queryIdx].pt.y<img_1.rows*4/5)
			{
				good_matches.push_back(matches[k]);
				cnt_k++;
			}
		}
	}
	free(dist);

	//计算水平和垂直方向关键点的移动
	//需要进一步过滤错误匹配点，这里采用的方式是取中间一半的点

	float *mov_x = (float *)malloc(good_matches.size() * sizeof(float));
	float *mov_y = (float *)malloc(good_matches.size() * sizeof(float));
	memset(mov_x, 0, good_matches.size() * sizeof(float)); // mov_x,mov_y不一定会赋值，所以要显式初始化

	memset(mov_y, 0, good_matches.size() * sizeof(float));
	for (int i = 0; i < good_matches.size(); i++)
	{
		mov_x[i] = abs(keypoints_1[good_matches[i].queryIdx].pt.x - keypoints_2[good_matches[i].trainIdx].pt.x);
		mov_y[i] = abs(keypoints_1[good_matches[i].queryIdx].pt.y - keypoints_2[good_matches[i].trainIdx].pt.y);
	}
	std::sort(mov_x, mov_x + good_matches.size());
	std::sort(mov_y, mov_y + good_matches.size());

	for (int p = (int)good_matches.size() / 4; p < (int)good_matches.size() * 3 / 4; p++) //取中间一半的点
	{
		x += mov_x[p];
		y += mov_y[p];
	}
	free(mov_x);
	free(mov_y);
	//水平和垂直方向平均移动
	if (good_matches.size() <= 3) //如果两张图片匹配的点数过少，则认为匹配失败
	{
		x = 0;
		y = 0;
		return -1;
	}
	else
	{
		x /= (good_matches.size() / 2);
		y /= (good_matches.size() / 2);
	}

	if (scale != 1)
	{
		x *= scale; //将位移距离缩放还原回去
		y *= scale;
	}
	*/
	return 0;
}
/*
一、PTZ云台运动检测是通过配合云台运动的功能检测云台运动是否正常。

二、原理

取云台运动前N帧图像，进行背景建模，得到运动前背景A。
设备发送云台运动指令，让云台进行运动，改变场景。
取云台运动后N帧图像，进行背景建模，得到运动后背景B。
对比A,B颜色直方图的相似度，大于K时认为PTZ云台运动有故障。

*@brief 该函数为位移检测函数
*@param [in] srcImg 待检测图片
*@param [in] srcImg_ref 参考图片
*@param [out] x 水平方向位移
*@param [out] y 垂直方向位移
*@return 返回值为匹配到的“关键点对”中最小距离，该距离越小，表示两个关键点越相似


*/
double GMRCImageEnhancement::SVRCameraMoveDetect(const cv::Mat &srcImg, const cv::Mat &srcImgRef, double &x, double &y)
{
	return 0;//编译有问题
	/*
	if (srcImg.empty() || srcImgRef.empty())
		return -1;

	cv::Mat img_1, img_2;
	cv::Mat img = srcImg.clone();
	cv::Mat img_ref = srcImgRef.clone();
	// cvShowImage("imgsrc",img);
	//设置roi区域
	cv::Rect roi;
	roi.x = 0;
	roi.y = img.rows / 5;
	roi.width = img.cols;
	roi.height = img.rows * 3 / 5;
	img = img(cv::Rect(roi.x, roi.y, roi.width, roi.height));
	img_ref = img_ref(cv::Rect(roi.x, roi.y, roi.width, roi.height));

	//图像缩放,宽度为800，高度按宽度的缩放比例缩放
	double scale = 1;
	cv::Mat imgScaled, img_refScaled;
	if (img.cols > 800)
	{
		// scale = (double)img.rows/800;//缩放比例
		scale = (double)800 / (double)img.cols;
		cv::resize(img, imgScaled, cv::Size(800, scale * img.rows));
		cv::resize(img_ref, img_refScaled, cv::Size(800, scale * img.rows));
		img_1 = cv::Mat(imgScaled);
		img_2 = cv::Mat(img_refScaled);
	}
	else
	{
		img_1 = cv::Mat(img);
		img_2 = cv::Mat(img_ref);
	}

	//-- Step 1: Detect the keypoints using SURF Detector
	int minHessian = 400;
	cv::Ptr<cv::xfeatures2d::SURF> detector = cv::xfeatures2d::SURF::create();
	std::vector<cv::KeyPoint> keypoints_1, keypoints_2;
	detector->detect(img_1, keypoints_1);
	detector->detect(img_2, keypoints_2);
	if (keypoints_1.size() < 20 || keypoints_2.size() < 20) //没有足够关键点
	{
		std::vector<cv::KeyPoint>().swap(keypoints_1);
		std::vector<cv::KeyPoint>().swap(keypoints_2);
		x = 0;
		y = 0;
		return -1;
	}

	//-- Step 2: Calculate descriptors (feature vectors)
	cv::Ptr<cv::xfeatures2d::SURF> extractor = cv::xfeatures2d::SURF::create();
	cv::Mat descriptors_1, descriptors_2;
	extractor->compute(img_1, keypoints_1, descriptors_1);
	extractor->compute(img_2, keypoints_2, descriptors_2);

	//-- Step 3: Matching descriptor vectors using FLANN matcher
	cv::FlannBasedMatcher matcher;
	std::vector<cv::DMatch> matches;
	matcher.match(descriptors_1, descriptors_2, matches);

	double min_dist = 100;

	//-- Quick calculation of max and min distances between keypoints
	for (int i = 0; i < descriptors_1.rows; i++)
	{
		double dist = matches[i].distance;
		if (dist < min_dist)
			min_dist = dist;
	}

	std::vector<cv::DMatch> good_matches;

	//对匹配到的距离排序
	float *dist = (float *)malloc(descriptors_1.rows * sizeof(float));
	for (int i = 0; i < descriptors_1.rows; i++)
	{
		dist[i] = matches[i].distance;
	}
	std::sort(dist, dist + descriptors_1.rows);

	//过滤匹配点//取distance前1/20
	double dist_flag = dist[descriptors_1.rows / 20];
	for (int k = 0; k < matches.size(); k++)
	{
		if (matches[k].distance <= dist_flag)
		{
			{
				good_matches.push_back(matches[k]);
			}
		}
	}
	free(dist);

	//计算关键点的移动，取主移动方向内移动距离最小的1/2（过滤错误的关键点）

	int x_1 = 0, x_2 = 0, x_3 = 0; //方向计数
	int y_1 = 0, y_2 = 0, y_3 = 0;
	float *mov_x = (float *)malloc(good_matches.size() * sizeof(float));
	float *mov_y = (float *)malloc(good_matches.size() * sizeof(float));
	memset(mov_x, 0, good_matches.size() * sizeof(float)); // mov_x,mov_y不一定会赋值，所以要显式初始化
	memset(mov_y, 0, good_matches.size() * sizeof(float));
	for (int i = 0; i < good_matches.size(); i++)
	{
		mov_x[i] = keypoints_1[good_matches[i].queryIdx].pt.x - keypoints_2[good_matches[i].trainIdx].pt.x;
		mov_y[i] = keypoints_1[good_matches[i].queryIdx].pt.y - keypoints_2[good_matches[i].trainIdx].pt.y;
		if (mov_x[i] > 0)
		{
			x_1++;
		}
		if (mov_x[i] == 0)
		{
			x_2++;
		}
		if (mov_x[i] < 0)
		{
			x_3++;
		}
		if (mov_y[i] > 0)
		{
			y_1++;
		}
		if (mov_y[i] == 0)
		{
			y_2++;
		}
		if (mov_y[i] < 0)
		{
			y_3++;
		}
	}
#pragma region 计算方向
	//计算胜出的方向，额外要求主方向至少占有1/2个点
	int x_over = 0, y_over = 0;
	int max_x = 0, max_y = 0;
	if ((x_1 > x_3) && (x_1 > x_2) && (x_1 > good_matches.size() / 2))
	{
		max_x = x_1;
		x_over = -1;
	}
	else if ((x_3 > x_1) && (x_3 > x_2) && (x_3 > good_matches.size() / 2))
	{
		max_x = x_3;
		x_over = 1;
	}
	else if ((x_2 > x_1) && (x_2 > x_3) && (x_2 > good_matches.size() / 2))
	{
		max_x = x_2;
		x_over = 0;
	}
	else //没有胜出的方向
	{
		free(mov_x);
		free(mov_y);
		std::vector<cv::KeyPoint>().swap(keypoints_1);
		std::vector<cv::KeyPoint>().swap(keypoints_2);
		std::vector<cv::DMatch>().swap(matches);
		std::vector<cv::DMatch>().swap(good_matches);
		return -1;
	}
	if ((y_1 > y_3) && (y_1 > y_2) && (y_1 > good_matches.size() / 2))
	{
		max_y = y_1;
		y_over = -1;
	}
	else if ((y_3 > y_1) && (y_3 > y_2) && (y_3 > good_matches.size() / 2))
	{
		max_y = y_3;
		y_over = 1;
	}
	else if ((y_2 > y_1) && (y_2 > y_3) && (y_2 > good_matches.size() / 2))
	{
		max_y = y_2;
		y_over = 0;
	}
	else //没有胜出的方向
	{
		free(mov_x);
		free(mov_y);
		std::vector<cv::KeyPoint>().swap(keypoints_1);
		std::vector<cv::KeyPoint>().swap(keypoints_2);
		std::vector<cv::DMatch>().swap(matches);
		std::vector<cv::DMatch>().swap(good_matches);
		return -1;
	}
#pragma endregion
	//升序排序
	std::sort(mov_x, mov_x + good_matches.size());
	std::sort(mov_y, mov_y + good_matches.size());

	//计算位移
	if (x_over > 0) // x_1胜出，x_3是负数
	{
		for (int p = x_2 + x_3; p < x_2 + x_3 + x_1 / 2; p++) //取主流方向的1/2
		{
			x += mov_x[p];
		}
	}
	if (x_over < 0)
	{
		for (int p = 0; p < x_3 / 2; p++) //取主流方向的1/2
		{
			x += abs(mov_x[p]);
		}
	}
	if (x_over == 0)
	{
		x = 0;
	}
	if (y_over > 0) //将位移距离缩放还原回去
	{
		for (int p = y_2 + y_3; p < y_2 + y_3 + y_1 / 2; p++) //取主流方向的1/2
		{
			y += mov_y[p];
		}
	}
	if (y_over < 0)
	{
		for (int p = 0; p < y_3 / 2; p++) //取主流方向的1/2
		{
			y += abs(mov_y[p]);
		}
	}
	if (y_over == 0)
	{
		y = 0;
	}

	free(mov_x);
	free(mov_y);
	x /= (max_x * 2);
	y /= (max_y * 2);

	if (scale != 1)
	{
		x *= scale; //将位移距离缩放还原回去
		y *= scale;
	}
	std::vector<cv::KeyPoint>().swap(keypoints_1);
	std::vector<cv::KeyPoint>().swap(keypoints_2);
	std::vector<cv::DMatch>().swap(matches);
	std::vector<cv::DMatch>().swap(good_matches);

	// std::cout<<"min_dist:"<<min_dist<<std::endl<<"x:"<<x<<std::endl<<"y:"<<y<<std::endl;
	return min_dist;
	*/
}
















/*
通过计算图像的标准差来估计图像的对比度，如果标准差低于一个阈值，我们认为图像的对比度不足，可能是花屏的迹象。
*/
bool GMRCImageEnhancement::isImageFaulty(const cv::Mat& image, const double stddevThreshold)
{
	// 检查图像是否为空
	if (image.empty()) 
		return true;
	// 转换图像到灰度
	cv::Mat grayImage;
	cv::cvtColor(image, grayImage, cv::COLOR_BGR2GRAY);
	// 应用直方图均衡化
	cv::Mat equalizedImage;
	cv::equalizeHist(grayImage, equalizedImage);
	// 计算图像的对比度（例如，通过标准差）
	cv::Scalar mean, stddev;
	cv::meanStdDev(equalizedImage, mean, stddev);

	// 阈值设置：如果标准差低于某个值，我们认为对比度不足
	// 这里的阈值是示例，你需要根据实际情况调整
	//const double stddevThreshold = 10.0;
	if (stddev.val[0] < stddevThreshold) {
		//std::cout << "Image contrast is low." << std::endl;
		return true; // 对比度可能太低，可能是花屏的迹象
	}
	// 其他对比度分析方法...
	return false; // 对比度正常
}
/* 
峰值信噪比（PSNR）是衡量图像质量的一种方法，它通过比较原始图像和失真图像之间的差异来评估图像的压缩效果或质量。
在图像处理中，PSNR值越高，表示图像质量越好。
一般来说，PSNR值大于30 dB的图像质量是可以接受的。
*/
double GMRCImageEnhancement::calculatePSNR(const cv::Mat& original, const cv::Mat& compressed)
{
	cv::Mat diff;
	cv::subtract(original, compressed, diff);
	// 计算均值和标准差
	cv::Scalar mean, stddev;
	cv::meanStdDev(diff, mean, stddev);
	// 计算PSNR的公式为： 20 * log10(max(original) / mean_squared_error)
	// max(original)是原始图像中的最大像素值
	double maxOriginal = 255.0; // 对于8位图像
	double psnr = 20 * std::log10(maxOriginal / stddev.val[0]);
	return psnr;
	/*
	// 计算PSNR值
	double psnr = calculatePSNR(originalImage, compressedImage);
	// 根据PSNR值判断图像质量
	if (psnr < 30) {
		std::cout << "Image quality is unacceptable." << std::endl;
		// 图像质量不佳，可能花屏
	} else {
		std::cout << "Image quality is acceptable." << std::endl;
		// 图像质量良好
	}
	*/
}
/* 
	通过计算图像的直方图来估计图像的动态范围，如果动态范围低于一个阈值，
	我们认为图像的动态范围不足，可能是花屏的迹象。

	// 阈值设置：如果动态范围太低，我们认为动态范围不足
	// 这里的阈值是示例，你需要根据实际情况调整
	const double dynamicRangeThreshold = 20.0;
*/
double GMRCImageEnhancement::calculateDynamicRangeThreshold(const cv::Mat& image)
{
	// 检查图像是否为空
	if (image.empty()) 	
		return 0.0;
	// 转换图像到灰度
	cv::Mat grayImage;
	cv::cvtColor(image, grayImage, cv::COLOR_BGR2GRAY);
	// 计算图像的直方图
	// 创建一个空的Mat对象来存储直方图
	cv::Mat histogram;
	// 指定直方图的大小，这里假设我们有256个可能的灰度值
	int histSize = 256;
	// 创建一个浮点型数组来指定灰度值的范围
	float range[] = { 0, 256 };
	// 创建一个步长，这个参数可以设置为1
	float* histRange = { range };
	// 计算直方图
	int channels = 1;
	bool uniform = true;
	bool accumulate = false;
	cv::calcHist(&grayImage, 1, (const int*)&channels, cv::Mat(), histogram, 1, &histSize,(const float**) &histRange, uniform, accumulate);

	// 归一化直方图
	cv::normalize(histogram, histogram, 0, 1, cv::NORM_MINMAX);
	// 计算动态范围（最大值和最小值之间的差异）
	double minValue, maxValue;
	cv::minMaxLoc(grayImage, &minValue, &maxValue);
	double dynamicRange = maxValue - minValue;
	// 阈值设置：如果动态范围太低，我们认为动态范围不足
	// 这里的阈值是示例，你需要根据实际情况调整
	//const double dynamicRangeThreshold = 20.0;
	//if (dynamicRange < dynamicRangeThreshold) {
	//	std::cout << "Image dynamic range is low." << std::endl;
	//	return true; // 动态范围可能不足，可能是花屏的迹象
	//}
	//return false; // 动态范围正常
	return dynamicRange;
}


/*
	图像转换为灰度图，然后使用高斯滤波来估计均值和方差。接着，我们计算均值平方、方差平方以及均值和方差的乘积。
	最后，我们根据SSIM的公式计算 numerator 和 denominator，并计算出SSIM值。

	// 根据您的需要判断SSIM值是否表示图像花屏
	// 如果SSIM值低于某个阈值，则认为图像花屏
	bool isBlurred = ssimValue < 0.9; // 假设0.9是花屏的阈值
*/
double GMRCImageEnhancement::calculateSSIM(const cv::Mat& img1, cv::Mat& img2)
{
	// 检查图像是否为空
	if (img1.empty() || img2.empty())
		return 0;
	cv::Mat grayImg1, grayImg2;
	cv::cvtColor(img1, grayImg1, cv::COLOR_BGR2GRAY);
	cv::cvtColor(img2, grayImg2, cv::COLOR_BGR2GRAY);
	// 定义窗口大小
	cv::Mat window = cv::Mat::ones(7, 7, CV_32F);

	const cv::Size kSizeWindow = window.size();
	const double kC1 = 6.5025, kC2 = 58.5225;
	const int kMaxValue = 255;
	cv::Mat mu1, mu2;
	cv::GaussianBlur(grayImg1, mu1, kSizeWindow, 1.5);
	cv::GaussianBlur(grayImg2, mu2, kSizeWindow, 1.5);
	cv::Mat sigma1, sigma2;
	cv::GaussianBlur(grayImg1, sigma1, kSizeWindow, 1.5);
	cv::GaussianBlur(grayImg2, sigma2, kSizeWindow, 1.5);
	cv::Mat mu1_sq = mu1.mul(mu1);
	cv::Mat mu2_sq = mu2.mul(mu2);
	cv::Mat mu1_mu2 = mu1.mul(mu2);
	cv::Mat sigma1_sq = sigma1.mul(sigma1);
	cv::Mat sigma2_sq = sigma2.mul(sigma2);
	cv::Mat sigma1_sigma2 = sigma1.mul(sigma2);
	double c1 = kC1 * kC1;
	double c2 = kC2 * kC2;
	//double numerator = (2 * mu1_mu2 + c1) * (2 * sigma1_sigma2 + c2);
	cv::Mat matExpr = (2 * mu1_mu2 + c1) * (2 * sigma1_sigma2 + c2);
	double numerator = matExpr.at<double>(0, 0);
	cv::Mat matssim= (mu1_sq + mu2_sq + c1) * (sigma1_sq + sigma2_sq + c2);
	double denominator = matssim.at<double>(0, 0);
	double ssim_map = numerator / denominator;
	return ssim_map;
}




//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
/*
Create by jetleex 2024-10-22图像增强
多尺度对比度增强（Multi-Scale Contrast Enhancement, MSCE）是一种常用于增强X射线图像细节的技术，
它通过分解图像的不同尺度并增强对比度来改善图像的可视化效果，突出细微结构。
该算法能够同时处理不同尺寸的特征，并在多个分辨率下增强对比度。
该技术非常适用于医学图像处理，如X射线图像，CT图像等。

多尺度对比度增强的基本思路：
	1、多尺度图像分解：使用高斯金字塔或拉普拉斯金字塔将图像分解为多个不同分辨率的尺度，
		每个尺度对应于图像中不同大小的细节。
	2、局部对比度增强：在每个尺度上，对局部对比度进行增强，通常是通过对比拉伸或直方图均衡化来实现。
	3、图像重建：将增强后的各个尺度进行重建，合成为最终的增强图像。
实现步骤：
	1、构建高斯金字塔：逐步下采样图像，生成多个不同分辨率的图像（多尺度图像）。
	2、增强每个尺度的对比度：对每个尺度的图像，执行对比度增强操作。
	3、重构图像：将增强后的图像逐层向上采样并合并，得到增强后的最终图像。
*/
int	 GMRCImageEnhancement::DoMSCE(cv::Mat& src, cv::Mat& reconstructed, int numLevels)
{
	//金字塔层数：numLevels决定了图像被分解的尺度数量。更高的层数可以捕获更多的细节信息。
	if (src.empty())
		return -1;
	try
	{
		// 构建高斯金字塔（多尺度）
		std::vector<cv::Mat> gaussianPyramid;
		cv::Mat currentLevel;
		if(src.channels()==1)
			currentLevel = src;
		else
			cv::cvtColor(src, currentLevel, cv::COLOR_BGR2GRAY);
		//int numLevels = 5; // 金字塔的层数

		for (int i = 0; i < numLevels; ++i)
		{
			cv::Mat down;
			cv::pyrDown(currentLevel, down);  // 下采样生成下一层
			gaussianPyramid.push_back(down);
			currentLevel = down;
		}

		// 对每个尺度的图像进行对比度增强
		std::vector<cv::Mat> enhancedPyramid;
		for (size_t i = 0; i < gaussianPyramid.size(); ++i)
		{
			cv::Mat enhanced = DoMSCE_enhanceContrast(gaussianPyramid[i]);
			enhancedPyramid.push_back(enhanced);
		}

		// 重构图像：逐层上采样并合并
		//cv::Mat reconstructed = enhancedPyramid.back();
		reconstructed = enhancedPyramid.back();
		for (int i = numLevels - 2; i >= 0; --i)
		{
			cv::Mat up;
			cv::pyrUp(reconstructed, up, enhancedPyramid[i].size());  // 上采样
			cv::addWeighted(up, 0.5, enhancedPyramid[i], 0.5, 0, reconstructed); // 合并每一层
		}
	}
	catch (cv::Exception& osp)
	{
		return -1*osp.code;
	}
	catch (...)
	{
		#ifdef _WIN32
		return -1 * GetLastError();
		#endif // _WIN32

	}
	// 显示结果
	//cv::imshow("原始X射线图像", src);
	//cv::imshow("多尺度对比度增强后的图像", reconstructed);

	//cv::waitKey(0);
	return 1;
}
// 对图像进行局部对比度增强（如直方图均衡化）
cv::Mat GMRCImageEnhancement::DoMSCE_enhanceContrast(const cv::Mat& img) 
{
	cv::Mat enhanced;
	cv::equalizeHist(img, enhanced); // 直方图均衡化
	return enhanced;
}

//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
/*
	Create by jetleex 2024-10-22图像增强

	低照度图像增强的主要目标是提高在低光环境下拍摄的图像质量，使得隐藏的细节得以清晰呈现。
		而多尺度对比度增强算法能够很好地处理低照度X射线图像，通过提升各个尺度下的对比度来增强图像细节和边缘。

	在低照度图像中，通常面临的挑战是图像噪声增加、对比度低、细节模糊。因此，在实现多尺度对比度增强的过程中，
		除了对比度增强外，还需要注意噪声抑制。

	低照度X射线图像的多尺度对比度增强思路：
	1、降噪预处理：先对低照度图像进行降噪处理，以减少噪声对后续增强的影响。
	2、多尺度图像分解：将图像分解为多个不同的尺度，用于捕捉不同大小的细节。
	3、各尺度的对比度增强：在每个尺度上对局部对比度进行增强，通常使用直方图均衡化、自适应直方图均衡化（CLAHE）或对比度拉伸。
	4、图像重建：通过将增强后的各个尺度图像重新组合，得到最终的增强图像。
	实现步骤：
	1、降噪：使用双边滤波（Bilateral Filter）或非局部均值滤波（Non-local Means Filter）等方法来降低噪声。
	2、多尺度分解：使用高斯金字塔或拉普拉斯金字塔进行图像分解。
	3、对比度增强：对每个尺度使用自适应直方图均衡化（CLAHE）进行对比度增强，避免过度增强噪声。
	4、图像融合：通过多尺度图像重建，将不同尺度的信息融合在一起。

	可调参数：
	1、CLAHE的参数：可以通过调整clahe->setClipLimit()和网格大小cv::Size(8, 8)来控制对比度增强的强度。
	2、金字塔层数：numLevels控制多尺度分解的深度，更多的层数可以捕获更多的细节。
	3、降噪方法：可以根据具体情况选择其他降噪方法，如非局部均值滤波（cv::fastNlMeansDenoising）。
*/
int	 GMRCImageEnhancement::DoMSCE_CLAHE(cv::Mat& src, cv::Mat& reconstructed, int numLevels /*金字塔的层数*/, int nGridSize)
{
	if (src.empty())
		return -1;
	try
	{ 
		// 降噪处理 - 使用双边滤波（保持边缘的同时降低噪声）
		cv::Mat denoised;
		if (src.channels() == 1)
			cv::bilateralFilter(src, denoised, 9, 75, 75);
		else
		{
			cv::Mat gray;
			cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
			cv::bilateralFilter(gray, denoised, 9, 75, 75);
		}
		// 构建高斯金字塔（多尺度）
		std::vector<cv::Mat> gaussianPyramid;
		cv::Mat currentLevel = denoised;
		int numLevels = 5; // 金字塔层数，控制多尺度分解的深度

		for (int i = 0; i < numLevels; ++i) 
		{
			cv::Mat down;
			cv::pyrDown(currentLevel, down);  // 下采样生成下一层
			gaussianPyramid.push_back(down);
			currentLevel = down;
		}

		// 对每个尺度应用CLAHE增强对比度
		std::vector<cv::Mat> enhancedPyramid;
		for (size_t i = 0; i < gaussianPyramid.size(); ++i) 
		{
			cv::Mat enhanced = DoMSCE_applyCLAHE(gaussianPyramid[i], nGridSize);
			enhancedPyramid.push_back(enhanced);
		}

		// 从最低层开始重构图像
		//cv::Mat reconstructed = enhancedPyramid.back();
		reconstructed = enhancedPyramid.back();
		for (int i = numLevels - 2; i >= 0; --i) 
		{
			cv::Mat up;
			cv::pyrUp(reconstructed, up, enhancedPyramid[i].size());  // 上采样至上一层的大小
			cv::addWeighted(up, 0.5, enhancedPyramid[i], 0.5, 0, reconstructed);  // 融合当前尺度
		}
	}
	catch (cv::Exception& osp)
	{
		return osp.code;
	}
	catch (...)
	{
#ifdef _WIN32
		return -1 * GetLastError();
#endif // _WIN32

	}
	// 显示原始和增强后的图像
	//cv::imshow("原始低照度X射线图像", src);
	//cv::imshow("增强后的X射线图像", reconstructed);

	//cv::waitKey(0);
	return 1;
}
cv::Mat GMRCImageEnhancement::DoMSCE_applyCLAHE(const cv::Mat& img,int nGridSize)
{
	cv::Mat enhanced;
	cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.0, cv::Size(nGridSize, nGridSize)); // 自适应直方图均衡化
	clahe->apply(img, enhanced);
	return enhanced;
}













//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
/*
	Create by jetleex 2024-10-22图像增强
	多尺度Retinex（MSR，Multi-Scale Retinex）算法是一种有效的图像增强技术，特别适用于低照度图像和医学图像（如X射线图像）的增强。
	该算法基于Retinex理论，模仿人类视觉系统对光照和反射特性进行分离，从而提高图像的对比度和细节可见度。

	MSR算法的关键在于在多个尺度上应用Retinex变换，结合不同尺度的信息，达到对光照变化的鲁棒性，并同时增强细节。
	它能够很好地处理动态范围较大的图像，使得暗部细节变得清晰，同时抑制过曝区域。

	Retinex理论基本原理：
	Retinex模型可以认为图像𝐼(𝑥,𝑦)是由反射分量R(x,y) 和光照分量L(x,y) 的乘积构成，即：
	I(x,y)=R(x,y)×L(x,y) Retinex算法通过估计光照分量L(x,y)，并将其从图像中分离出来，以恢复反射分量	R(x,y)，从而增强图像对比度。

	多尺度Retinex (MSR) 算法流程：
	1、多尺度分解：将图像在多个尺度上进行滤波，生成不同的模糊图像来估计光照分量。
	2、Retinex变换：在每个尺度上计算Retinex变换，即将原始图像与模糊后的图像进行比值运算，得到不同尺度下的反射分量。
	3、融合不同尺度：对所有尺度下的结果进行加权融合，得到最终增强的图像。
	MSR算法的公式：对于单个尺度的Retinex，可以表示为：R(x,y)=log(I(x,y))−log(F(x,y)∗I(x,y)) 其中：
		I(x,y) 是原始图像。
		F(x,y) 是卷积核（如高斯卷积核），用于估计光照分量。
		∗ 表示卷积操作。
	在多尺度Retinex中，使用多个不同尺度的卷积核，分别计算Retinex结果并进行加权求和：
		RMSR (x,y)=∑i=1nwi(log(I(x,y))−log(Fi (x,y)∗I(x,y))) 其中𝑤𝑖是不同尺度的权重，Fi (x,y) 是第𝑖个尺度的卷积核。

	可调参数：
	1、Sigma值：决定高斯模糊的尺度，较小的sigma值对应较细的局部细节增强，较大的sigma值对应大尺度光照平滑。
	2、权重：不同尺度的权重决定了最终增强效果的强度，通常各个尺度的权重之和应为1。
	3、滤波核大小：可以根据图像的尺寸调整高斯滤波器的核大小，以获得最佳的光照估计。
*/
int GMRCImageEnhancement::DoMSR(cv::Mat& src, cv::Mat& dst)
{
	if (src.empty())return -1;
	try
	{ 
		// 设置不同尺度的sigma值和相应权重
		std::vector<int> sigmas = { 15, 80, 250 };  // 多尺度高斯模糊的sigma
		std::vector<float> weights = { 0.33, 0.33, 0.34 };  // 权重

		// 应用多尺度Retinex算法
		//cv::Mat msrResult = DoMSR_multiScaleRetinex(src, sigmas, weights);
		if(src.channels()==1)
			dst = DoMSR_multiScaleRetinex(src, sigmas, weights);
		else
		{
			cv::Mat gray;
			cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);
			dst = DoMSR_multiScaleRetinex(gray, sigmas, weights);
		}
		return 1;
	}
	catch (cv::Exception& osp)
	{
		return -1 * osp.code;
	}
	catch (...)
	{
#ifdef _WIN32
		return -1 * GetLastError();
#endif // _WIN32

	}
	// 显示原始和增强后的图像
	//cv::imshow("原始X射线图像", src);
	//cv::imshow("多尺度Retinex增强后的图像", msrResult);

	//cv::waitKey(0);
	return 1;
}
cv::Mat GMRCImageEnhancement::DoMSR_singleScaleRetinex(const cv::Mat& img, int sigma)// 单尺度Retinex (SSR) 实现
{
	cv::Mat imgLog, imgBlur, result;

	// 转换为浮点型并对数变换
	cv::Mat imgFloat;
	img.convertTo(imgFloat, CV_32F);
	cv::log(imgFloat + 1, imgLog);  // 避免 log(0)

	// 高斯模糊作为光照分量估计
	cv::GaussianBlur(imgFloat, imgBlur, cv::Size(0, 0), sigma);

	// 对数变换后的光照分量
	cv::Mat logBlur;
	cv::log(imgBlur + 1, logBlur);

	// SSR：原始图像对数减去模糊图像对数
	result = imgLog - logBlur;

	// 转换为可显示的8位图像
	cv::normalize(result, result, 0, 255, cv::NORM_MINMAX);
	result.convertTo(result, CV_8U);

	return result;
}
cv::Mat GMRCImageEnhancement::DoMSR_multiScaleRetinex(const cv::Mat& img, const std::vector<int>& sigmas, const std::vector<float>& weights)// 多尺度Retinex (MSR) 实现
{
	if (sigmas.size() != weights.size()) 
	{
		std::cerr << "Sigmas and weights must have the same size!" << std::endl;
		return cv::Mat();
	}

	cv::Mat msrResult = cv::Mat::zeros(img.size(), CV_32F);  // 初始为0
	for (size_t i = 0; i < sigmas.size(); ++i) 
	{
		cv::Mat ssrResult = DoMSR_singleScaleRetinex(img, sigmas[i]);
		ssrResult.convertTo(ssrResult, CV_32F);  // 转换为浮点型进行加权求和
		msrResult += weights[i] * ssrResult;
	}

	// 归一化并转换为8位图像
	cv::normalize(msrResult, msrResult, 0, 255, cv::NORM_MINMAX);
	msrResult.convertTo(msrResult, CV_8U);

	return msrResult;
}






//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
/*
	Create by jetleex 2024-10-22图像增强

	MSRCR（Multi-Scale Retinex with Color Restoration，具有色彩恢复的多尺度Retinex）算法是在多尺度Retinex（MSR）
	算法的基础上引入了色彩恢复机制，以解决单纯的Retinex变换带来的颜色失真问题。MSR算法虽然能够增强图像的对比度，
	改善低光或动态范围较大的图像的细节表现，但它在增强过程中会导致颜色失真或偏色问题。
	MSRCR通过加入色彩恢复项来解决这一问题，确保增强后的图像具有自然的颜色。

	MSRCR算法原理：
	1. 多尺度Retinex（MSR）：
	与MSR相同，MSRCR在多个尺度上对图像进行Retinex变换，计算出不同尺度下的光照成分和反射成分。公式如下：
	RMSR​ (x,y)=∑i=1n​ wi​ (log(I(x,y))−log(Fi​ (x,y)∗I(x,y))) 其中𝑤i是不同尺度的权重，Fi(x,y) 是第i 个尺度的卷积核。

	2. 色彩恢复（Color Restoration, CR）：
	色彩恢复的目标是纠正MSR增强后的颜色失真。为了恢复颜色信息，MSRCR通过引入色彩恢复项，使得颜色增强效果更符合人类视觉感知。
	色彩恢复项的公式为：C(x,y)=log(Imean​ (x,y)I(x,y) +1) 其中Imean​ (x,y) 是图像各通道的均值，用于衡量整体的亮度水平。
	最终，MSRCR的结果为：RMSRCR (x,y)=C(x,y)⋅RMSR(x,y) 这一步通过将多尺度Retinex的结果与色彩恢复项结合，达到增强对比度同时保留自然色彩的效果。

	可调参数：
	Sigma值：	决定高斯模糊的尺度，较小的sigma值对应较细的局部细节增强，较大的sigma值对应大尺度光照平滑。
	权重：		不同尺度的权重决定了最终增强效果的强度。
	色彩恢复项：通过对不同通道的均值进行对比，控制各个通道的亮度平衡，避免颜色失真。
*/

int GMRCImageEnhancement::DoMSRCR(cv::Mat& src, cv::Mat& dst)
{
	// 设置不同尺度的sigma值和相应权重
	std::vector<int> sigmas = { 15, 80, 250 };  // 多尺度高斯模糊的sigma
	std::vector<float> weights = { 0.33, 0.33, 0.34 };  // 权重

	if (src.empty())return -1;
	try
	{
		std::vector<cv::Mat> channels;
		if (src.channels() > 0)
			cv::split(src, channels);  // 分离RGB通道
		else
		{
			cv::Mat colx;
			cv::cvtColor(src, colx, cv::COLOR_GRAY2BGR);
			cv::split(colx, channels);  // 分离RGB通道
		}
		std::vector<cv::Mat> msrcrChannels;
		for (int i = 0; i < 3; ++i) {
			// 对每个通道进行MSR变换
			cv::Mat msrResult = DoMSRCR_multiScaleRetinex(channels[i], sigmas, weights);

			// 对每个通道计算色彩恢复项
			cv::Mat colorRestorationResult = DoMSRCR_colorRestoration(channels[i]);

			// 将多尺度Retinex结果与色彩恢复项结合
			cv::Mat msrcrResult = msrResult.mul(colorRestorationResult);

			// 归一化并保存结果
			cv::normalize(msrcrResult, msrcrResult, 0, 255, cv::NORM_MINMAX);
			msrcrResult.convertTo(msrcrResult, CV_8U);
			msrcrChannels.push_back(msrcrResult);
		}

		// 合并增强后的RGB通道
		//cv::Mat result;
		cv::merge(msrcrChannels, dst);
	}
	catch (cv::Exception& osp)
	{
		return -1 * osp.code;
	}
	catch (...)
	{
		#ifdef _WIN32
		return -1 * GetLastError();
		#endif // _WIN32
	}
	return 1;
}
cv::Mat GMRCImageEnhancement::DoMSRCR_singleScaleRetinex(const cv::Mat& img, int sigma)
{
	cv::Mat imgLog, imgBlur, result;

	// 转换为浮点型并对数变换
	cv::Mat imgFloat;
	img.convertTo(imgFloat, CV_32F);
	cv::log(imgFloat + 1, imgLog);  // 避免 log(0)

	// 高斯模糊作为光照分量估计
	cv::GaussianBlur(imgFloat, imgBlur, cv::Size(0, 0), sigma);

	// 对数变换后的光照分量
	cv::Mat logBlur;
	cv::log(imgBlur + 1, logBlur);

	// SSR：原始图像对数减去模糊图像对数
	result = imgLog - logBlur;

	return result;
}
cv::Mat GMRCImageEnhancement::DoMSRCR_multiScaleRetinex(const cv::Mat& img, const std::vector<int>& sigmas, const std::vector<float>& weights)
{
	cv::Mat msrResult = cv::Mat::zeros(img.size(), CV_32F);  // 初始为0
	for (size_t i = 0; i < sigmas.size(); ++i) 
	{
		cv::Mat ssrResult = DoMSRCR_singleScaleRetinex(img, sigmas[i]);
		ssrResult.convertTo(ssrResult, CV_32F);  // 转换为浮点型进行加权求和
		msrResult += weights[i] * ssrResult;
	}

	return msrResult;
}
cv::Mat GMRCImageEnhancement::DoMSRCR_colorRestoration(const cv::Mat& img)// 色彩恢复项计算
{
	cv::Mat imgFloat, imgMean, colorRestorationResult;

	// 转换为浮点型并计算图像均值
	img.convertTo(imgFloat, CV_32F);
	cv::Scalar imgMeanScalar = cv::mean(imgFloat);  // 各通道均值
	imgMean = cv::Mat(img.size(), CV_32F, imgMeanScalar);

	// 计算色彩恢复项
	colorRestorationResult = imgFloat / (imgMean + 1);  // 避免除以0
	cv::log(colorRestorationResult + 1, colorRestorationResult);  // 对数变换

	return colorRestorationResult;
}











//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
/*
	Create by jetleex 2024-10-22// 计算窗宽窗位
	自动窗宽窗位的实现主要用于医学图像（如CT、X光等），图像的窗宽和窗位调整可以帮助医生更清晰地观察到感兴趣的区域（ROI）。
		窗宽（window width）决定了图像中显示的灰度级别范围，窗位（window level）决定了该范围在图像的灰度直方图上的中心点。

	窗宽和窗位的定义：
		窗宽 (WW, Window Width)：表示图像显示的灰度范围，范围之外的像素值会被截断。
		窗位 (WL, Window Level)：灰度范围的中心位置。
	自动窗宽窗位的原理：
		自动窗宽窗位是基于图像的像素值分布自动计算合适的窗口设置，从而优化图像显示的对比度和细节。通常的方法是通过图像的统计信息，如最小值、最大值、中位数、或图像直方图的百分位数来动态调整窗宽和窗位。

	典型的计算方法：
		窗位 (WL)：可以选择图像的中位数或均值作为窗位。
		窗宽 (WW)：根据图像像素值的范围设定，比如通过图像的最小值和最大值的差计算窗宽，
					或者使用第5百分位数和第95百分位数之间的差。
*/
void GMRCImageEnhancement::computeWindowLevelWidth(const cv::Mat& img, double& windowLevel, double& windowWidth, double lowPercentile, double highPercentile)
{
	// 将图像转换为单通道灰度图像
	cv::Mat gray;
	if (img.channels() == 3) 
		cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
	else 
		gray = img.clone();
	

	// 将图像像素转换为一维向量
	std::vector<uchar> pixels;
	gray.reshape(1, 1).copyTo(pixels);

	// 对像素排序
	std::sort(pixels.begin(), pixels.end());

	// 计算百分位数
	int totalPixels = pixels.size();
	int lowIndex = static_cast<int>(lowPercentile / 100.0 * totalPixels);
	int highIndex = static_cast<int>(highPercentile / 100.0 * totalPixels);

	double lowValue = pixels[lowIndex];
	double highValue = pixels[highIndex];

	// 计算窗宽和窗位
	windowWidth = highValue - lowValue;
	windowLevel = (highValue + lowValue) / 2.0;
}
// 应用窗宽窗位到图像
cv::Mat GMRCImageEnhancement::applyWindowLevelWidth(const cv::Mat& img, double windowLevel, double windowWidth)
{
	double minValue = windowLevel - windowWidth / 2.0;
	double maxValue = windowLevel + windowWidth / 2.0;

	// 应用窗宽窗位调整
	cv::Mat result;
	img.convertTo(result, CV_8UC1, 255.0 / (maxValue - minValue), -minValue * 255.0 / (maxValue - minValue));

	// 裁剪像素值范围到 [0, 255]
	cv::threshold(result, result, 255, 255, cv::THRESH_TRUNC);
	cv::threshold(result, result, 0, 0, cv::THRESH_TOZERO);

	return result;
}





//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
/*
	Create by jetleex 2024-10-26
	通过频域滤波增强图像的清晰化可以使用以下步骤实现：

	傅里叶变换：

	使用快速傅里叶变换（FFT）将图像从空间域转换到频域。通常，图像是二维的，因此需要使用二维FFT。
	设计滤波器：

	根据需要增强的特征设计滤波器。例如，可以使用高通滤波器来增强边缘和细节，或者低通滤波器来去除噪声。
	常见的高通滤波器有拉普拉斯滤波器、巴特沃斯高通滤波器等。
	应用滤波器：

	将设计的滤波器应用于频域图像，通常通过在频域图像上进行点乘操作来实现。
	逆傅里叶变换：

	对滤波后的频域图像应用逆傅里叶变换（IFFT），将其转换回空间域。
	后处理：

	进行适当的后处理，例如调整对比度、亮度或进行归一化，以提高视觉效果。
	注意位深度：

	处理图像时，确保在每个步骤中正确处理像素值，以避免信息丢失。

	int main() {
	// 读取图像
	cv::Mat inputImage = cv::imread("input_image.jpg", cv::IMREAD_GRAYSCALE);
	if (inputImage.empty()) {
		std::cerr << "Error: Could not load image!" << std::endl;
		return -1;
	}

	cv::Mat outputImage;
	highPassFilter(inputImage, outputImage, 30); // 调整半径以改变滤波效果

	// 保存输出图像
	cv::imwrite("output_image.jpg", outputImage);

	return 0;
}
*/
void GMRCImageEnhancement::shiftDFT(cv::Mat& dft) //手动实现傅里叶变换结果的中心化，通过交换频谱的四个象限来实现。
{
	int cx = dft.cols / 2;
	int cy = dft.rows / 2;

	cv::Mat q1(dft, cv::Rect(0, 0, cx, cy)); // Top-Left
	cv::Mat q2(dft, cv::Rect(cx, 0, cx, cy)); // Top-Right
	cv::Mat q3(dft, cv::Rect(0, cy, cx, cy)); // Bottom-Left
	cv::Mat q4(dft, cv::Rect(cx, cy, cx, cy)); // Bottom-Right

	// 交换象限
	q1.copyTo(dft(cv::Rect(cx, cy, cx, cy)));
	q4.copyTo(dft(cv::Rect(0, 0, cx, cy)));
	q2.copyTo(dft(cv::Rect(0, cy, cx, cy)));
	q3.copyTo(dft(cv::Rect(cx, 0, cx, cy)));
}

void GMRCImageEnhancement::highPassFilter(cv::Mat& inputImage, cv::Mat& outputImage, int radius)
{
	// 转换到浮点型并归一化
	cv::Mat floatImage;
	inputImage.convertTo(floatImage, CV_32F, 1.0 / 255.0);

	// 进行二维傅里叶变换
	cv::Mat dft;
	cv::dft(floatImage, dft, cv::DFT_COMPLEX_OUTPUT);

	// 将结果移到中心
	cv::Mat dftShift;
	int cx = dft.cols / 2;
	int cy = dft.rows / 2;
	shiftDFT(dft);

	// 创建高通滤波器
	cv::Mat mask = cv::Mat::zeros(dft.size(), CV_32F);
	cv::circle(mask, cv::Point(cx, cy), radius, cv::Scalar(1), -1);

	// 应用滤波器
	cv::Mat filteredDft;
	cv::multiply(dft, mask, filteredDft);

	// 进行逆傅里叶变换
	cv::Mat imgBack;
	cv::idft(filteredDft, imgBack, cv::DFT_SCALE | cv::DFT_REAL_OUTPUT);

	// 归一化输出图像
	imgBack.convertTo(outputImage, CV_8U, 255);
}












//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
/*
	Create by jetleex 2024-10-26
	基于多尺度对比度的X射线图像增强算法，流程包括LOG校正、图像分解、图像细节处理、图像重建和输出曲线调整。
	LOG校正：		logTransform 函数对输入图像应用LOG变换，并进行归一化处理。
	图像分解：		imageDecomposition 函数使用高斯模糊来分解图像，以获得不同尺度的图像。
	图像细节处理：	enhanceDetails 函数通过减去模糊图像来增强细节。
	图像重建：		reconstructImage 函数将LOG校正后的图像和细节增强图像相加，生成重建图像。
	输出曲线调整：	curveAdjustment 函数对重建图像进行直方图均衡化，增强图像对比度。
*/
cv::Mat GMRCImageEnhancement::DoXX_logTransform(const cv::Mat& inputImage) {
	cv::Mat logImage;
	inputImage.convertTo(logImage, CV_32F, 1.0 / 255.0); // 转换到浮点型
	cv::log(logImage + 1, logImage); // LOG变换
	cv::normalize(logImage, logImage, 0, 1, cv::NORM_MINMAX); // 归一化
	return logImage;
}

std::vector<cv::Mat> GMRCImageEnhancement::DoXX_imageDecomposition(const cv::Mat& inputImage) {
	std::vector<cv::Mat> decomposedImages;
	for (int i = 1; i <= 3; ++i) {
		cv::Mat blurred;
		cv::GaussianBlur(inputImage, blurred, cv::Size(0, 0), 2 * i);
		decomposedImages.push_back(blurred);
	}
	return decomposedImages;
}

cv::Mat GMRCImageEnhancement::DoXX_enhanceDetails(const std::vector<cv::Mat>& decomposedImages) {
	cv::Mat enhancedImage = cv::Mat::zeros(decomposedImages[0].size(), CV_32F);
	for (const auto& img : decomposedImages) {
		cv::Mat detail = img.clone();
		cv::GaussianBlur(detail, detail, cv::Size(0, 0), 1);
		enhancedImage += (img - detail); // 细节增强
	}
	return enhancedImage;
}

cv::Mat GMRCImageEnhancement::DoXX_reconstructImage(const cv::Mat& logImage, const cv::Mat& detailImage) {
	cv::Mat reconstructed;
	cv::add(logImage, detailImage, reconstructed);
	cv::normalize(reconstructed, reconstructed, 0, 1, cv::NORM_MINMAX);
	return reconstructed;
}

cv::Mat GMRCImageEnhancement::DoXX_curveAdjustment(const cv::Mat& inputImage) {
	cv::Mat adjustedImage;
	inputImage.convertTo(adjustedImage, CV_8U, 255); // 转换为8位图像
	cv::equalizeHist(adjustedImage, adjustedImage); // 直方图均衡化
	return adjustedImage;
}
int GMRCImageEnhancement::DoXX_Main(cv::Mat& inputImage, cv::Mat& outputImage)
{
	// 读取X射线图像
	//cv::Mat inputImage = cv::imread("D:\\project\\郑州－和为佳\\图像\\6767.tif", cv::IMREAD_GRAYSCALE);
	//if (inputImage.empty()) {
	//	std::cerr << "Error: Could not load image!" << std::endl;
	//	return -1;
	//}

	// 1. LOG校正
	cv::Mat logImage = DoXX_logTransform(inputImage);

	// 2. 图像分解
	auto decomposedImages = DoXX_imageDecomposition(logImage);

	// 3. 图像细节处理
	cv::Mat detailEnhancedImage = DoXX_enhanceDetails(decomposedImages);

	// 4. 图像重建
	cv::Mat reconstructedImage = DoXX_reconstructImage(logImage, detailEnhancedImage);

	// 5. 输出曲线调整
	//cv::Mat outputImage = DoXX_curveAdjustment(reconstructedImage);
	outputImage = DoXX_curveAdjustment(reconstructedImage);
	// 保存输出图像
	//cv::imwrite("enhanced_xray_image.jpg", outputImage);

	return 0;
}