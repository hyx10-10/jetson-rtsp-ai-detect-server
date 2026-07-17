#include "EventEquipment.h"

EquipmentEvent::EquipmentEvent()
{

}

EquipmentEvent::~EquipmentEvent()
{

}

void EquipmentEvent::monitorFire(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    static int collectFireCount = 0;
    static int countOfFrames = 5;
    static bool getRectFlag = true;
    static vector<Mat> waitForProcessFire;
    static int picIndex = 0;

    int fire_num = 0;
    vector<BoundingBox> filter_boxes;
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
    
    for (auto box : filter_boxes)
    {   
        // cout << "box.class_id ==" << box.class_id  << endl;
        if ((box.class_id == 8) && box.conf > (float)(rule->threshold /100.0))
        {
            // cout<<"box.conf:"<<box.conf<<"threshold:"<<(float)(rule->threshold /100.0)<<endl;
            strcpy(box.label,"火焰");
            res_boxes.push_back(box);
            fire_num++;
        }
    }

    if(fire_num > 0)
    {
        getRectFlag = false;
    }

    if(!frame.empty() && !getRectFlag && (collectFireCount < countOfFrames))
    {
        waitForProcessFire.push_back(frame);
        collectFireCount++;
    }

    if(!frame.empty() && !getRectFlag && collectFireCount >= countOfFrames)
    {
        int nonum = 0;
        for (auto box : filter_boxes)
        {  
            cv::Point point;
            point.x = box.bbox.x > 0? box.bbox.x:0;
            point.y = box.bbox.y > 0? box.bbox.y:0;
            int iwidth = (point.x + box.bbox.width) > frame.cols? (frame.cols - point.x):box.bbox.width;
            int iheight = (point.y + box.bbox.height) > frame.rows? (frame.rows - point.y):box.bbox.height;
            if(isFire(waitForProcessFire, point, iwidth, iheight))
            {
                nonum++;
            }
        }
        if(nonum)
        {
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"fire",res_boxes,0);
            
        }
        getRectFlag = true;
        collectFireCount = 0;
        waitForProcessFire.clear();
        vector<Mat>().swap(waitForProcessFire);
    }else
    {
        rule->ieventStatus = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"fire",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
   
}

void EquipmentEvent::cameraOcclusion(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes)
{
    if(!frame.empty())
    {
        cv::Mat grayImage; 
        cv::cvtColor(frame,grayImage,COLOR_RGB2GRAY);  
        cv::resize(grayImage, grayImage, cv::Size(grayImage.cols/2, grayImage.rows/2)); // 将 grayImage 图像缩小一半
        int time = GetCurrTimePoint();
        if(judgeImageQuality_dark(grayImage,(float)(rule->threshold/100.0)) == 1)
        {
            if((time - rule->iFilterTime) >= rule->event_filter_interval)
            {
                rule->ieventNum = 1;
                rule->iFilterTime = time;
                //last_occlusion_time = std::time(nullptr);
                BoundingBox box;
                box.bbox.x = frame.cols/2.0;
                box.bbox.y = 200;
                box.bbox.width = 1;
                box.bbox.height = 1;
                box.class_id = 0;
                box.conf = 1;
                strcpy(box.label,"相机遮挡");
                res_boxes.push_back(box);
                create_send_pthread(rule, frame,"occlusionMoveAngleVideo",res_boxes,0);
                rule->mp4Activate = true;
            }else
            {
                rule->ieventNum = 0;
            }
        }
        grayImage.release();
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"occlusionMoveAngleVideo",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }

}
//相机移动；
void EquipmentEvent::cameraMove(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes)
{
    //相机的移动检测需要设置时间，当相机移动后三十分钟不做检测，不上报报警信息；
    static time_t last_move_time = std::time(nullptr);
    if( std::difftime(std::time(nullptr), last_move_time) < 3600)
        rule->ieventStatus = 0;
    else
        rule->ieventStatus = 1;
    if(!frame.empty()&&rule->ieventStatus != 0)
    {
        cv::Mat curframe; 
        cv::cvtColor(frame,curframe,COLOR_RGB2GRAY);
        cv::resize(curframe, curframe, cv::Size(curframe.cols/2, curframe.rows/2)); //将图像缩小一半
        static cv::Mat preframe = curframe.clone();            
        if(!preframe.empty() && !curframe.empty())               
        {

            int time = GetCurrTimePoint();
            if(getImgMove(preframe,curframe) >= (float)(rule->threshold) /100.0)
            {
                //if((time - rule->iCheckTime) >= rule->event_check_duration)
                {
                    rule->ieventStatus = 1;
                    rule->iCheckTime = time;
                    last_move_time = std::time(nullptr);

                    BoundingBox box;
                    box.bbox.x = frame.cols/2.0;
                    box.bbox.y = 200;
                    box.bbox.width = 1;
                    box.bbox.height = 1;
                    box.class_id = 0;
                    box.conf = 1;
                    strcpy(box.label,"相机移动");
                    res_boxes.push_back(box);
                    create_send_pthread(rule, frame,"occlusionMoveAngleVideo",res_boxes,0);
                    rule->mp4Activate = true;
                }           
            }
        }
        else
        {
            cout<<"prephoto or currentphot was empty!!!!"<<endl;
        }
        preframe=curframe.clone();
        curframe.release();
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"occlusionMoveAngleVideo",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
    
}

int EquipmentEvent::judgeImageQuality_dark(cv::Mat inputFrame, double threshold)
{
    cv::Mat imgOut;
    const int channels[]={0};
    cv::Mat hist;
    int dims = 1;
    const int histSize[]={256};
    float pranges[] = {0,255};
    const float* ranges[] = {pranges};
    calcHist(&inputFrame,1,channels,cv::Mat(),imgOut,dims,histSize,ranges,true,false);
    double result = 0.0;
    for(int i = 0; i < 128; i++)  //128
    {
        result = result + imgOut.at<float>(i);
    }
	//std::cout << "result/(inputFrame.rows*inputFrame.cols) = " << result/(inputFrame.rows*inputFrame.cols) << std::endl;
	double firstThreshold = result/(inputFrame.rows*inputFrame.cols);
	if(firstThreshold>0.90)
	{
		double subResult = 0.0;
		for(int j = 0; j < 64; j++)  //64
		{
			subResult = subResult + imgOut.at<float>(j);
		}
		double secondThreshold = subResult/(inputFrame.rows*inputFrame.cols);
		if(secondThreshold>0.8)    //0.8
		{
			double subSonResult = 0.0;
			for(int k = 0; k < 32; k++)  //32
			{
				subSonResult = subSonResult + imgOut.at<float>(k);
  		    }
            double thirdThreshold = subSonResult/(inputFrame.rows*inputFrame.cols);
            if(thirdThreshold >0.5)     //0.5
            {
                return 1;
            }
		}
	}
    return 0;
}

double EquipmentEvent::getImgMove(cv::Mat preImg, cv::Mat curImg)
{
	cv::Mat tmp_pre,tmp_cur;
	//preImg.convertTo(tmp_pre,CV_32FC1);
	//curImg.convertTo(tmp_cur,CV_32FC1);
	preImg.convertTo(tmp_pre,CV_32FC2);
	curImg.convertTo(tmp_cur,CV_32FC2);
	cv::Mat tmp_pre1,tmp_cur1,flowdata;
	resize(tmp_pre, tmp_pre1, cv::Size(152, 152), 0, 0, cv::INTER_CUBIC);
	resize(tmp_cur, tmp_cur1, cv::Size(152, 152), 0, 0, cv::INTER_CUBIC);
    //resize(tmp_pre, tmp_pre1, cv::Size(64, 64), 0, 0, cv::INTER_CUBIC);
    //resize(tmp_cur, tmp_cur1, cv::Size(64, 64), 0, 0, cv::INTER_CUBIC);

	calcOpticalFlowFarneback(tmp_pre1, tmp_cur1, flowdata, 0, 3, 12, 3, 5, 1.1, 0);
	double result = 0;
	//cv::Mat RGB_flow;
	//cvtColor(tmp_pre1, RGB_flow, CV_GRAY2RGB);
	for (int row = 0; row < tmp_pre1.rows; row++) 
    {
		for (int col = 0; col < tmp_pre1.cols; col++) 
        {
			const Point2f fxy = flowdata.at<Point2f>(row, col);
			if (abs(fxy.x) > 1.5 || abs(fxy.y) > 1.5)    // 152  --  2
            {	
				result++;
				//line(RGB_flow, Point(row, col), Point(cvRound(row+fxy.x), cvRound(col+fxy.y)), CV_RGB(0,255,0));
				//circle(RGB_flow, Point(row, col), 2, CV_RGB(255, 0, 0), -1);
			}
		}
	}

	//imwrite("./test.jpg",RGB_flow);
	double result_val = result/(tmp_pre1.rows*tmp_pre1.cols);  
	return result_val;
}