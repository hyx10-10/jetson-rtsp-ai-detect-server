#include <opencv2/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include "opencv2/imgproc/imgproc.hpp"
#include "opencv2/imgproc/types_c.h"
#include <iostream>
#include <stdio.h>
#include "EventEquipment.h"
#include <vector>
using namespace std;
using namespace cv;
bool frist = false;
cv::Mat framepro, dframe, Rect_pro,Rect_cur;
int symbol=0;

double CheckMove_std(vector<cv::Mat> inputImgs);
bool CheckMove_std1(vector<cv::Mat> inputImgs);

vector<vector<cv::Mat>> waitForProcessFireAreas;
vector<vector<cv::Rect>> waitForProcessFireBoxs;
bool getNewBoxFlag = true;
bool beginProcessFlag = false;

int colorStatus;
int moveStatus;

int Rth = 230;
int Gth = 230;
int T1 = 0;
int T2 = 0;
int T3 = 0;
int Th1 = 10;
int Th2 = 10;
int Th3 = 5;
int threshold_diff1 = 5;
int redThre = 135;
int saturationTh = 45;

double CheckMove_std(vector<cv::Mat> inputImgs){
	if(!inputImgs.empty()){
		for(int i = 0; i < inputImgs.size(); i++){
			Mat meanMat, stdMat;
			meanStdDev(inputImgs[i],meanMat,stdMat);
		}
	}
}

bool CheckMove_std1(vector<cv::Mat> inputImgs){
	Mat afterCat,meanMat, stdMat;
	hconcat(inputImgs,afterCat);
	meanStdDev(afterCat,meanMat,stdMat);

	if(stdMat.at<double>(0,0) >= 25 && stdMat.at<double>(1,0) >= 18){
		return true;
	}
	return false;
}

int CheckMove(cv::Mat Check_pro,cv::Mat Check_cur)
{
	resize(Check_pro,Check_pro,Check_cur.size(),0,0,INTER_LINEAR);
	int Move_count=0;
	absdiff(Check_cur, Check_pro, dframe);//帧间差分计算两幅图像各个通道的相对应元素的差的绝对值。
	threshold(dframe, dframe, 80, 255, CV_THRESH_BINARY);//阈值分割
	Mat_<uchar>::iterator it = dframe.begin<uchar>();
	Mat_<uchar>::iterator itend = dframe.end<uchar>();
	for (; it != itend; ++it)
	{
		if ((*it)>0) 
			Move_count += 1;
	}
	if(Move_count >= (Check_cur.rows * Check_cur.cols)*0.25){
	}
	return Move_count;

}

int CheckColor(cv::Mat inImg)
{
	// imwrite("./yellow_src.jpg",inImg);
	Mat fireImg;
	fireImg.create(inImg.size(), CV_8UC1);
	Mat multiRGB[3];
	split(inImg, multiRGB); //将图片拆分成R,G,B,三通道的颜色
	int Color_count=0;

	for (int i = 0; i < inImg.rows; i++)
	{
		for (int j = 0; j < inImg.cols; j++)
		{
			float B, G, R;
			B = multiRGB[0].at<uchar>(i, j); //每个像素的R,G,B值,动态地址计算法  
			G = multiRGB[1].at<uchar>(i, j);
			R = multiRGB[2].at<uchar>(i, j);

			float maxValue = max(max(B, G), R);
			float minValue = min(min(B, G), R);
			//与HSI中S分量的计算公式
			double S = (1 - 3.0*minValue / (R + G + B));//

            T1 = abs(R - G);
            T2 = abs(G - B);
            T3 = abs(R - B);

			if (R > redThre &&R >= B && G >= B && S >((255 - R) * saturationTh / redThre) && ((R >= Rth && G > Gth)||(T1 >= Th1 && T2 >= Th2)) && ((T2+T3)>=Th3))
			{
				fireImg.at<uchar>(i, j) = 255;
				Color_count+=1;
			}
			else
			{
				fireImg.at<uchar>(i, j) = 0;
			}
		}
	}

	medianBlur(fireImg, fireImg, 5);
	dilate(fireImg, fireImg, Mat(5, 5, CV_8UC1));
	return Color_count;
}

bool isFire(vector<cv::Mat> inputImgs, Point point, int width, int height)
{
	// cout << "width = " << width << endl;
	// cout << "height = " << height << endl;
	if(inputImgs.size() <= 0)
		return false;
	
	vector<int> colorStatusVec;

	int area = width * height;
	int inputImgsSize = inputImgs.size();

	int tmpRGBPoints_pro = CheckColor(inputImgs[0](cv::Rect(point.x,point.y,width,height)));
	int tmpRGBPoints_after = CheckColor(inputImgs[inputImgsSize-1](cv::Rect(point.x,point.y,width,height)));
	colorStatusVec.push_back(tmpRGBPoints_pro);
	colorStatusVec.push_back(tmpRGBPoints_after);
	vector<Mat> tmp_centerPointOfInputImgs;
	int x = point.x + width/2;
	int y = point.y + height/2;
	int std_roi_width = 4;
	int std_roi_height = 4;

	for(int i = 0; i < inputImgs.size(); i++){
		tmp_centerPointOfInputImgs.push_back(inputImgs[i](cv::Rect(x - std_roi_width/2,y - std_roi_height/2,std_roi_width,std_roi_height)));
	}

	bool tmpfangchaFlag = CheckMove_std1(tmp_centerPointOfInputImgs);

	moveStatus = CheckMove(inputImgs[0](cv::Rect(point.x,point.y,width,height)),inputImgs[inputImgsSize-1](cv::Rect(point.x,point.y,width,height)));

	if (colorStatusVec[0]/(double)area > 0.05 &&  colorStatusVec[1]/(double)area > 0.05 && moveStatus / (double)area > 0.1 && tmpfangchaFlag){
		return true;
	}
	return false;
}


