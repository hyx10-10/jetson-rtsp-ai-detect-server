#include "EventDevice.h"
#include"fog_move.hpp"

DeviceEvent::DeviceEvent()
{
    m_trackCount = 0;
    m_lostCount = 0;
    m_scale = 1;
}

DeviceEvent::~DeviceEvent()
{
    vec_mean_val.clear();
}
bool isWhiteImage(const cv::Mat& srcImage, double threshold = 0.7) {
    if (srcImage.empty()) return false;
    
    // 转换为灰度图（如果是多通道）
    cv::Mat grayImage;
    if (srcImage.channels() > 1) {
        cv::cvtColor(srcImage, grayImage, cv::COLOR_BGR2GRAY);
    } else {
        grayImage = srcImage.clone();
    }
    
    // 计算白色像素比例（255）
    cv::Mat whitePixels;
    cv::compare(grayImage, 255, whitePixels, cv::CMP_EQ);
    int whiteCount = cv::countNonZero(whitePixels);
    
    // 计算比例
    double whiteRatio = static_cast<double>(whiteCount) / (grayImage.rows * grayImage.cols);
    return whiteRatio >= threshold;
}

bool isBlackImage(const cv::Mat& srcImage, double threshold = 0.7) {
    if (srcImage.empty()) return false;
    
    // 转换为灰度图（如果是多通道）
    cv::Mat grayImage;
    if (srcImage.channels() > 1) {
        cv::cvtColor(srcImage, grayImage, cv::COLOR_BGR2GRAY);
    } else {
        grayImage = srcImage.clone();
    }
    
    // 计算黑色像素比例（0）
    cv::Mat blackPixels;
    cv::compare(grayImage, 0, blackPixels, cv::CMP_EQ);
    int blackCount = cv::countNonZero(blackPixels);
    
    // 计算比例
    double blackRatio = static_cast<double>(blackCount) / (grayImage.rows * grayImage.cols);
    return blackRatio >= threshold;
}

cv::Rect DeviceEvent::getRoiRect(AnalysisRules rule)
{
    float fscale = 1.0;
    cv::Rect roiRect;
    int xlt = 65585;
    int ylt = 65585;
    int xrb = 0;
    int yrb = 0;
    for(auto point:rule.detect_areas.back().points)
    {
        xlt = xlt > point.x ? point.x:xlt;
        ylt = ylt > point.y ? point.y:ylt;
        xrb = xrb < point.x ? point.x:xrb;
        yrb = yrb < point.y ? point.y:yrb;
    }

    roiRect.x = xlt*fscale;
    roiRect.y = ylt*fscale;
    roiRect.width = abs(xrb - xlt)*fscale;
    roiRect.height = abs(yrb -ylt)*fscale;
    if(roiRect.width == 0 || roiRect.height == 0) // 修复如果平台没有下发坐标区域框，或下发的坐标区域框全是0 则会报错问题  随便给一个区域
    {
        roiRect.width = 640;//1280;
        roiRect.height = 360;
    }
    // cout<<"roiRect:"<<std::dec<<roiRect.x<<","<<roiRect.y<<","<<roiRect.width<<","<<roiRect.height<<endl;
    return roiRect;
}

bool DeviceEvent::getRoiContour(AnalysisRules rule)
{
    float fscale = 1;
    // m_rectContour.clear();
    for(auto area:rule.detect_areas)
    {
        // for(auto point:rule.detect_areas.back().points)
        for(auto point:area.points)
        {
            cv::Point p;
            p.x = point.x*fscale;
            p.y = point.y*fscale;
            // std::cout << "p.x: " << p.x << ", p.y: " << p.y << std::endl;
            m_rectContour.push_back(p);
            
        }
    }
    
    return true;
}

int DeviceEvent::isInRect(cv::Rect2f box,cv::Point2f point)
{
    if(point.x >= box.x && point.x <= (box.x + box.width))
    {
        if(point.y >= box.y && point.y <= (box.y + box.height))
        {
            return 1;
        }
    }
    return 0;
}

void DeviceEvent::ch4Sensor(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int ch4_num = 0;
    vector<BoundingBox> filter_boxes;
#if 0
    FilterBoundingBox(*rule, yolo_boxes, filter_boxes);
        
    for (auto box : filter_boxes)
    {   
        if ((box.class_id == 0  || box.class_id == 1)&& box.conf > (float)(rule->threshold /100.0))
        { 
            ch4_num++;
            sprintf(box.label,"%s","传感器");
            res_boxes.push_back(box);
        }
    }
    // cout<<"PersonIntrude Num:"<<person_num<<endl;
#endif

    // 获取 ROI 区域内的图像
    cv::Rect judgeRect = ensureRectInImage(getRoiRect(*rule), frame);
    cv::Mat roiImage = frame(judgeRect).clone();
    // 定义 ROI 区域的掩码
    cv::Mat mask = cv::Mat::zeros(roiImage.size(), CV_8UC1);
    cv::rectangle(mask, cv::Rect(0, 0, roiImage.cols, roiImage.rows), cv::Scalar(255), -1);

    // 将 ROI 图像转换为 HSV 颜色空间
    cv::Mat hsvImage;
    cv::cvtColor(roiImage, hsvImage, cv::COLOR_BGR2HSV);
    
    // 定义颜色范围（白色、红色、黄色、橙色）
    // cv::Scalar lower_white(0, 0, 221);
    // cv::Scalar upper_white(180, 30, 255);
    cv::Scalar lower_red1(0, 43, 46);
    cv::Scalar upper_red1(10, 255, 255);
    cv::Scalar lower_red2(156, 43, 46);
    cv::Scalar upper_red2(180, 255, 255);
    // cv::Scalar lower_yellow(26, 43, 46);
    // cv::Scalar upper_yellow(34, 255, 255);
    // cv::Scalar lower_orange(11, 43, 46);
    // cv::Scalar upper_orange(25, 255, 255);

    // 提取多边形区域内的颜色
    cv::Mat region_hsv;
    cv::bitwise_and(hsvImage, hsvImage, region_hsv, mask);

    cv::Mat red_region1, red_region2, red_region;
    cv::inRange(region_hsv, lower_red1, upper_red1, red_region1);
    cv::inRange(region_hsv, lower_red2, upper_red2, red_region2);
    cv::bitwise_or(red_region1, red_region2, red_region);
    
    int non_zero_count = cv::countNonZero(red_region);
    if (non_zero_count > 0) {
        cv::Scalar mean_value = cv::mean(red_region);
        double mean_val = mean_value[0];
        if(rule->vec_mean_val.size() < 100)
        {
            rule->vec_mean_val.push_back(mean_val); //存储目标的高宽比序列。
        }else{
            rule->vec_mean_val.insert(rule->vec_mean_val.end(),mean_val);
            rule->vec_mean_val.erase(rule->vec_mean_val.begin());
        }

        double sum = accumulate(rule->vec_mean_val.begin(),rule->vec_mean_val.end(), 0.0);
        double vec_mean_av = sum / rule->vec_mean_val.size();

        std::cout <<" ====camera_id: " <<rule->camera_id<<"  ====vec_mean_av: " << vec_mean_av*2.0  << " threshold:  " << (float)(rule->threshold)<< std::endl;
        if (vec_mean_av*2.0 >= (float)(rule->threshold)) {
            BoundingBox box;
            box.bbox.x = judgeRect.x + 10;
            box.bbox.y = judgeRect.y + 10;
            box.bbox.width = judgeRect.width - 20;
            box.bbox.height = judgeRect.height - 20;
            box.class_id = 0;
            box.conf = 1;
            sprintf(box.label,"%s","传感器");
            box.conf = 1;
            res_boxes.push_back(box);
            ch4_num++;
        }
    }

    if(ch4_num == 0) //连续给定的时间都检测不到 再上传报警信息
    {
        int time = GetCurrTimePoint();
        if((time - rule->iFilterTime) >= rule->event_filter_interval)
        {
            rule->iFilterTime = GetCurrTimePoint();
            rule->ieventNum = ch4_num;
            rule->mp4Activate = true;
            create_send_pthread(rule, frame,"coverCH4",res_boxes,0);
        }     
    }else
    {
        rule->iFilterTime = GetCurrTimePoint();
        rule->ieventNum = 0;
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"coverCH4",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
    
    filter_boxes.clear();
    filter_boxes.shrink_to_fit();
}

void DeviceEvent::winchUp(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox> yolo_boxes,vector<BoundingBox>& res_boxes)
{
    int winchUp_status = 0;
    cv::Mat grayImage = frame.clone();
    cv::Rect judgeRect = ensureRectInImage(getRoiRect(*rule), frame);
    cv::cvtColor(grayImage, grayImage, cv::COLOR_BGR2GRAY);
    cv::Mat roiImage = grayImage(judgeRect);
    
    if(!roiImage.empty())
    {
        // iCount++;
        rule->preframe = roiImage; //静态变量 存储上一帧图像
        if(roiImage.rows == rule->preframe.rows && roiImage.cols == rule->preframe.cols)
        {
            cv::Mat diffImage;
            cv::absdiff(roiImage, rule->preframe, diffImage);

            int ipiexlCount = 0;
            for (int row = 0; row < diffImage.rows; row++)
            {
                for (int col = 0; col < diffImage.cols; col++)
                {
                    int piexlvalue = diffImage.at<uchar>(row, col);
                    if(piexlvalue > rule->event_check_duration)
                    {
                        ipiexlCount++;
                    }
                }
            }

            int ithresh = (floor)(judgeRect.width * judgeRect.height * (float)(rule->event_check_duration /100.0));
            printf("ipiexlCount = %d  ithresh = %d  w = %d h = %d\n",ipiexlCount,ithresh,judgeRect.width,judgeRect.height);
            if(ipiexlCount > ithresh)
            {
                int time = GetCurrTimePoint();
                BoundingBox box;
                box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0):(frame.cols-50);
                box.bbox.y = (judgeRect.y-50)>0?(judgeRect.y-50):50;
                box.bbox.width = 1;
                box.bbox.height = 1;
                box.class_id = 0;
                box.conf = 1;
                sprintf(box.label,"%s","绞车运行");
                box.conf = 1;
                res_boxes.push_back(box);

                if((time - rule->iFilterTime) >= rule->event_filter_interval)
                {
                
                    rule->ieventNum = 1;
                    rule->iFilterTime = time;
                    rule->mp4Activate = true;           
                    create_send_pthread(rule, frame,"winchUp",res_boxes,0);
                }
            }else
            {
                rule->ieventNum = 0;
            }
        }
        rule->preframe = roiImage.clone();
    }

    grayImage.release();
    roiImage.release();

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"winchUp",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
    
}

// 计算交并比
float calculateIOU(const vector<int>& box1, const vector<int>& box2) {
    int x1 = box1[0], y1 = box1[1], w1 = box1[2], h1 = box1[3];
    int x2 = box2[0], y2 = box2[1], w2 = box2[2], h2 = box2[3];

    int xLeft = max(x1, x2);
    int yTop = max(y1, y2);
    int xRight = min(x1 + w1, x2 + w2);
    int yBottom = min(y1 + h1, y2 + h2);

    if (xRight < xLeft || yBottom < yTop) {
        return 0.0f;
    }

    float intersection = (xRight - xLeft) * (yBottom - yTop);
    float unionArea = (float)(w1 * h1 + w2 * h2 - intersection);
    return unionArea > 0 ? intersection / unionArea : 0.0f;
}

// 增强版非极大值抑制，结合 IOU 和中心点距离判断
vector<vector<int>> applyAdvancedNMS(vector<vector<int>> boxes, float iouThreshold) {
    if (boxes.empty()) {
        return {};
    }

    // 按面积从大到小排序（面积存在 boxes[4] 中）
    sort(boxes.begin(), boxes.end(), [](const vector<int>& a, const vector<int>& b) {
        return a[4] > b[4];
    });

    vector<vector<int>> keepBoxes;
    while (!boxes.empty()) {
        vector<int> currentBox = boxes[0];
        boxes.erase(boxes.begin());
        keepBoxes.push_back(currentBox);

        // 获取当前框的中心点
        int x1 = currentBox[0], y1 = currentBox[1], w1 = currentBox[2], h1 = currentBox[3];
        float cx1 = x1 + w1 / 2.0f;
        float cy1 = y1 + h1 / 2.0f;

        vector<vector<int>> filteredBoxes;
        for (const auto& box : boxes) {
            int x2 = box[0], y2 = box[1], w2 = box[2], h2 = box[3];
            float cx2 = x2 + w2 / 2.0f;
            float cy2 = y2 + h2 / 2.0f;

            // 计算中心点距离
            float centerDist = sqrt(pow(cx2 - cx1, 2) + pow(cy2 - cy1, 2));
            // 计算 IOU
            float iou = calculateIOU(currentBox, box);

            // 仅保留中心点距离远且 IOU 小的框
            if (centerDist > max(w1, h1) * 0.3f && iou <= iouThreshold) {
                filteredBoxes.push_back(box);
            }
        }

        boxes = filteredBoxes;
    }

    return keepBoxes;
}


// 露天堆煤检测函数
vector<BoundingBox> PileCoal_opencast(cv::Mat srcImage, int threshold)
{
    vector<BoundingBox> res_boxes;
    // 动态阈值计算
    double min_area = 0.0;
    double max_area = 0.0;
    if (threshold > 0) {
        min_area = threshold * 0.6;
        max_area = threshold * 2.0;
    }

    // 颜色空间转换和二值化（微调颜色阈值）
    Mat hsv;
    cvtColor(srcImage, hsv, COLOR_BGR2HSV);

    Scalar lower_coal = Scalar(0, 0, 25);   // 降低亮度下限，捕获更暗区域
    Scalar upper_coal = Scalar(180, 60, 110); // 提高饱和度上限，增强对比度
    Mat mask;
    inRange(hsv, lower_coal, upper_coal, mask);

    // 形态学操作（增强闭运算合并相邻区域）
    Mat kernel = getStructuringElement(MORPH_RECT, Size(9, 9));
    morphologyEx(mask, mask, MORPH_OPEN, kernel);
    morphologyEx(mask, mask, MORPH_CLOSE, kernel, Point(-1, -1), 3);

    // 查找轮廓
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    findContours(mask, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    // 过滤轮廓并收集有效检测框 [x, y, w, h, area]
    vector<vector<int>> validBoxes;
    for (const auto& contour : contours) {
        double area = (contourArea(contour)/10000)*2;  //缩放面积范围，适配阈值比较
        cout << "Contour area: " << area << endl;
        cout << "Min area: " << min_area << ", Max area: " << max_area << endl;
        if (area > min_area && area < max_area) {
            cv::Rect rect = boundingRect(contour);
            // 显式构造 vector<int> 对象
            vector<int> tempBox = {rect.x, rect.y, rect.width, rect.height, static_cast<int>(area)};
            validBoxes.push_back(tempBox);
        }
    }

    // 应用增强版 NMS 算法（增加中心点距离判断）
    float iouThreshold = 0.3f;
    vector<vector<int>> nmsBoxes = applyAdvancedNMS(validBoxes, iouThreshold);

   // 将NMS后的检测框转换为BoundingBox并存储到res_boxes
    for (const auto& box : nmsBoxes) {
        int x = box[0], y = box[1], w = box[2], h = box[3];
        int area = box[4];  // 从validBoxes中存储的area获取
        // 构造BoundingBox结构体
        BoundingBox bbox;

        // 存储检测框坐标（Rect2f需要浮点型，直接转换即可）
        bbox.bbox = cv::Rect2f(static_cast<float>(x), 
                               static_cast<float>(y), 
                               static_cast<float>(w), 
                               static_cast<float>(h));
        // 添加到结果向量
        res_boxes.push_back(bbox);
    }
    return res_boxes;
}
/*
//露天堆煤检测函数
void DeviceEvent::opencastCoal(cv::Mat &frame,AnalysisRules *rule,vector<BoundingBox>& res_boxes)
{
    //static cv::Rect judgeRect = getBeltRoi(*rule);
    cv::Rect judgeRect = ensureRectInImage(getRoiRect(*rule), frame);
    // if(rule->iscalScale)
    // {
    //     judgeRect = getBeltRoi(*rule);
    //     rule->iscalScale = false;
    // } 
    
    if(!frame.empty())
    {
        cv::Mat roiImage = frame(cv::Rect(judgeRect));
        // cv::Mat grayImage;
        // cv::cvtColor(roiImage, grayImage, cv::COLOR_BGR2GRAY);
        
        if(!isWhiteImage(roiImage) && !isBlackImage(roiImage))
        {
            vector<BoundingBox> detected_boxes = PileCoal_opencast(roiImage,rule->threshold); 
            cout << "detected_boxes.size() =========== " << detected_boxes.size() << endl;
            int time = GetCurrTimePoint();
            if(detected_boxes.size() > 0)
            {
                //将检测到的框返回给res_boxes
                for (auto box : detected_boxes)
                {   
                    box.class_id = 50;
                    box.conf = 1;
                    strcpy(box.label,"露天堆煤");
                    res_boxes.push_back(box);
                }
                if((time - rule->iFilterTime) >= rule->event_filter_interval)
                {
                    rule->ieventStatus = 1;
                    rule->iFilterTime = time;
                    create_send_pthread(rule, frame,"coalVideo",res_boxes,0); 
                    rule->mp4Activate = true; 
                }              
            }
            else
            {
                rule->ieventStatus = 0;
                rule->iCheckTime = GetCurrTimePoint();
            }
        }else
        {
            rule->ieventStatus = 0;
            rule->iCheckTime = GetCurrTimePoint();
        }

        //grayImage.release();
        roiImage.release();
    }

    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"opencastCoal",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
}
*/
void DeviceEvent::opencastCoal(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox>& res_boxes) {
    cv::Rect judgeRect = ensureRectInImage(getRoiRect(*rule), frame);
    if (!frame.empty()) {
        // 1. 截取ROI子图（局部坐标）
        cv::Mat roiImage = frame(judgeRect);  

        if (!isWhiteImage(roiImage) && !isBlackImage(roiImage)) {
            // 2. 在子图上检测，得到基于子图的局部坐标
            vector<BoundingBox> detected_boxes = PileCoal_opencast(roiImage, rule->threshold); 

            // 3. 将子图的局部坐标转换为原图的全局坐标
            for (auto& box : detected_boxes) {
                // 子图的局部坐标 → 原图的全局坐标
                box.bbox.x += judgeRect.x;  // 加上ROI在原图的x偏移
                box.bbox.y += judgeRect.y;  // 加上ROI在原图的y偏移
                box.class_id = 50;
                box.conf = 1;
                strcpy(box.label, "露天堆煤");
                res_boxes.push_back(box);
            }

            // 4. 其他逻辑（事件触发、计时等）保持不变
            int time = GetCurrTimePoint();
            if (detected_boxes.size() > 0) {
                if ((time - rule->iFilterTime) >= rule->event_filter_interval) {
                    rule->ieventStatus = 1;
                    rule->iFilterTime = time;
                    create_send_pthread(rule, frame, "coalVideo", res_boxes, 0); 
                    rule->mp4Activate = true; 
                }              
            } else {
                rule->ieventStatus = 0;
                rule->iCheckTime = GetCurrTimePoint();
            }
        } else {
            rule->ieventStatus = 0;
            rule->iCheckTime = GetCurrTimePoint();
        }

        roiImage.release();
    }

    if (rule->mp4Finshed) {
        create_send_pthread(rule, frame, "opencastCoal", res_boxes, 1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
}


// 扬尘检测函数
// 使用去雾算法处理图像，计算像素差异
void DeviceEvent::flyingDust(cv::Mat &frame, AnalysisRules *rule, vector<BoundingBox>& res_boxes)
{
    cv::Rect judgeRect = ensureRectInImage(getRoiRect(*rule), frame);   
    if(!frame.empty())
    {
        cv::Mat roiImage = frame(cv::Rect(judgeRect));
        if(!isWhiteImage(roiImage) && !isBlackImage(roiImage))
        {
            Mat img_rfog = deHaze(roiImage); 
            
            cv::Scalar orgmean=cv::mean(roiImage); 
            cv::Scalar retmean=cv::mean(img_rfog);

            int pixel = abs((orgmean.val[0] + orgmean.val[1] + orgmean.val[2]) - (retmean.val[0] + retmean.val[1] + retmean.val[2]))/3;
            
            // cout<<"pixel =========== " << pixel << endl;
            // cout<<"rule->threshold =========== " << rule->threshold << endl;
            int time = GetCurrTimePoint();
            if(pixel > rule->threshold) //阈值判断
            {
                BoundingBox box;
                    box.bbox.x = (judgeRect.x+judgeRect.width/2.0)<frame.cols?(judgeRect.x+judgeRect.width/2.0):(frame.cols-50);
                    box.bbox.y = (judgeRect.y-50)>0?(judgeRect.y-50):50;
                    // box.class_id = 51;
                    box.conf = 1;
                    strcpy(box.label,"扬尘");
                    res_boxes.push_back(box);
                if((time - rule->iFilterTime) >= rule->event_filter_interval)
                {
                    rule->ieventStatus = 1;
                    rule->iFilterTime = time;
                    create_send_pthread(rule, frame,"flyingDust",res_boxes,0); 
                    rule->mp4Activate = true; 
                }              
            }
            else
            {
                rule->ieventStatus = 0;
                rule->iCheckTime = GetCurrTimePoint();
            }
        }else
        {
            rule->ieventStatus = 0;
            rule->iCheckTime = GetCurrTimePoint();
        }
        roiImage.release();
    }
  
    if(rule->mp4Finshed)
    {
        create_send_pthread(rule, frame,"flyingDustVideo",res_boxes,1);
        rule->mp4Activate = false;
        rule->mp4Finshed = false;
    }
}
