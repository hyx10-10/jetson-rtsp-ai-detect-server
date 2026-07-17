#include "yolov5s.h"
#define USE_ASPECT_RATIO 1
#define USE_MULTICLASS_NMS 1

float YoloV5::sigmoid(float x)
{
    return 1.0 / (1 + expf(-x));
}

int YoloV5::argmax(float* data, int num) {
    float max_value = 0.0;
    int max_index = 0;
    for(int i = 0; i < num; ++i) {
        float sigmoid_value = sigmoid(data[i]);
        if (sigmoid_value > max_value) {
            max_value = sigmoid_value;
            max_index = i;
        }
    }

    return max_index;
}


vector<YoloV5::Box> YoloV5::nonMaximumSuppression(float nmsThresh,vector<YoloV5::Box> binfo)
{
    auto overlap1D = [](float x1min, float x1max, float x2min, float x2max) -> float 
    {
        float left = max(x1min, x2min);
        float right = min(x1max, x2max);
        return right-left;
    };
    auto computeIoU =[&overlap1D](YoloV5::Box& bbox1, YoloV5::Box& bbox2) -> float 
    {
        float overlapX = overlap1D(bbox1.rect.ltX, bbox1.rect.rbX, bbox2.rect.ltX, bbox2.rect.rbX);
        float overlapY = overlap1D(bbox1.rect.ltY, bbox1.rect.rbY, bbox2.rect.ltY, bbox2.rect.rbY);
        if(overlapX <= 0 or overlapY <= 0) return 0;
        float area1 = (bbox1.rect.rbX - bbox1.rect.ltX) * (bbox1.rect.rbY - bbox1.rect.ltY);
        float area2 = (bbox2.rect.rbX - bbox2.rect.ltX) * (bbox2.rect.rbY - bbox2.rect.ltY);
        float overlap2D = overlapX * overlapY;
        float u = area1 + area2 - overlap2D;
        return u == 0 ? 0 : overlap2D / u;
    };

    std::stable_sort(binfo.begin(), binfo.end(),
    [](const Box& b1, const Box& b2) { return b1.score > b2.score;});
    std::vector<Box> out;

    for (auto& i : binfo)
    {
        bool keep = true;
        for (auto& j : out)
        {
            if (keep)
            {
                float overlap = computeIoU(i, j);
                keep = overlap <= nmsThresh;
            }
            else
                break;
        }
        if (keep) out.push_back(i);
    }
    return out;
}


void YoloV5::NMS(std::vector<bds::BoundingBox> &binfo, float nmsConfidence)
{
    int length = binfo.size();
    int index = length - 1;

    std::sort(binfo.begin(), binfo.end(), [](bds::BoundingBox a, bds::BoundingBox b) {
        return a.conf < b.conf;
    });

    std::vector<float> areas(length);
    for (int i=0; i<length; i++)
    {   
        areas[i] = binfo[i].bbox.width * binfo[i].bbox.height;
    }

    while (index  > 0)
    {
        int i = 0;
        while (i < index)
        {
            float left    = std::max(binfo[index].bbox.x, binfo[i].bbox.x);
            float top     = std::max(binfo[index].bbox.y, binfo[i].bbox.y);
            float right   = std::min(binfo[index].bbox.x + binfo[index].bbox.width, binfo[i].bbox.x + binfo[i].bbox.width);
            float bottom  = std::min(binfo[index].bbox.y + binfo[index].bbox.height, binfo[i].bbox.y + binfo[i].bbox.height);
            float overlap = std::max(0.0f, right - left) * std::max(0.0f, bottom - top);
            if (overlap / (areas[index] + areas[i] - overlap) > nmsConfidence)
            {
                areas.erase(areas.begin() + i);
                binfo.erase(binfo.begin() + i);
                index --;
            }
            else
            {
                i++;
            }
        }
        index--;
    }
}

bool cmp(const Yolo::Detection& a, const Yolo::Detection& b) {
    return a.conf > b.conf;
}

float iou(float lbox[4], float rbox[4]) {
    float interBox[] = {
        (std::max)(lbox[0] - lbox[2] / 2.f , rbox[0] - rbox[2] / 2.f), //left
        (std::min)(lbox[0] + lbox[2] / 2.f , rbox[0] + rbox[2] / 2.f), //right
        (std::max)(lbox[1] - lbox[3] / 2.f , rbox[1] - rbox[3] / 2.f), //top
        (std::min)(lbox[1] + lbox[3] / 2.f , rbox[1] + rbox[3] / 2.f), //bottom
    };

    if (interBox[2] > interBox[3] || interBox[0] > interBox[1])
        return 0.0f;

    float interBoxS = (interBox[1] - interBox[0])*(interBox[3] - interBox[2]);
    return interBoxS / (lbox[2] * lbox[3] + rbox[2] * rbox[3] - interBoxS);
}

void nms(std::vector<Yolo::Detection>& res, float *output, float conf_thresh, float nms_thresh /*= 0.5*/) {
    int det_size = sizeof(Yolo::Detection) / sizeof(float);
    std::map<float, std::vector<Yolo::Detection>> m;
    for (int i = 0; i < output[0] && i < Yolo::MAX_OUTPUT_BBOX_COUNT; i++) {
        if (output[1 + det_size * i + 4] <= conf_thresh) continue;
        Yolo::Detection det;
        memcpy(&det, &output[1 + det_size * i], det_size * sizeof(float));
        if (m.count(det.class_id) == 0) m.emplace(det.class_id, std::vector<Yolo::Detection>());
        m[det.class_id].push_back(det);
    }
    for (auto it = m.begin(); it != m.end(); it++) {
        //std::cout << it->second[0].class_id << " --- " << std::endl;
        auto& dets = it->second;
        std::sort(dets.begin(), dets.end(), cmp); //升序
        for (size_t m = 0; m < dets.size(); ++m) {
            auto& item = dets[m];
            res.push_back(item);
            for (size_t n = m + 1; n < dets.size(); ++n) {
                if (iou(item.bbox, dets[n].bbox) > nms_thresh) {
                    dets.erase(dets.begin() + n);
                    --n;
                }
            }
        }
    }
}

cv::Rect2f YoloV5::Getrect(cv::Mat &img, float bbox[4])
{

     // 原始模型输出已是绝对坐标（基于INPUT_W x INPUT_H），无需乘以INPUT_W/INPUT_H
    float x_center = bbox[0];  // 直接使用原始x中心
    float y_center = bbox[1];  // 直接使用原始y中心
    float width = bbox[2];     // 直接使用原始宽度
    float height = bbox[3];    // 直接使用原始高度

    // 后续Letterbox逆转换逻辑不变
    int l, r, t, b;
    float r_w = Yolo::INPUT_W / (img.cols * 1.0);  // 输入宽/原图宽（缩放比例）
    float r_h = Yolo::INPUT_H / (img.rows * 1.0);  // 输入高/原图高（缩放比例）
    if (r_h > r_w)
    {
        // 宽方向缩放比例更小，以宽为准，高方向有补边
        l = x_center - width / 2.f;
        r = x_center + width / 2.f;
        t = y_center - height / 2.f - (Yolo::INPUT_H - r_w * img.rows) / 2;  // 减去补边偏移
        b = y_center + height / 2.f - (Yolo::INPUT_H - r_w * img.rows) / 2;
        // 转换回原图坐标（除以缩放比例）
        l = l / r_w;
        r = r / r_w;
        t = t / r_w;
        b = b / r_w;
    }
    else
    {
        // 高方向缩放比例更小，以高为准，宽方向有补边
        l = x_center - width / 2.f - (Yolo::INPUT_W - r_h * img.cols) / 2;  // 减去补边偏移
        r = x_center + width / 2.f - (Yolo::INPUT_W - r_h * img.cols) / 2;
        t = y_center - height / 2.f;
        b = y_center + height / 2.f;
        // 转换回原图坐标（除以缩放比例）
        l = l / r_h;
        r = r / r_h;
        t = t / r_h;
        b = b / r_h;
    }

    return cv::Rect2f(l, t, r - l, b - t);
}


//接口名称可以不变
//将昇腾的推理模块集成到这个类里面；   int bmctx 这是昇腾的程序上下文
//deviceId(1) 目前是这个设备id;
YoloV5::YoloV5(const char* omModelPath_, int class_num, int device_id)
    : runtime(nullptr),
      engine(nullptr),
      context(nullptr),
      trtModelStream(nullptr),
      stream(nullptr),
      INPUT_H(Yolo::INPUT_H),
      INPUT_W(Yolo::INPUT_W),
      CLASS_NUM(Yolo::CLASS_NUM),
      OUTPUT_SIZE(Yolo::MAX_OUTPUT_BBOX_COUNT * sizeof(Yolo::Detection) / sizeof(float) + 1),
      INPUT_BLOB_NAME("data"),
      OUTPUT_BLOB_NAME("prob"),
      size(0)  // 初始化size
{
    // 正确初始化二维数组m_labels（通过循环赋值）
    for (int i = 0; i < 80; ++i) {
        for (int j = 0; j < 64; ++j) {
            m_labels[i][j] = 0;  // 逐个元素初始化，避免越界
        }
    }

    // 初始化buffers数组（避免野指针）
    buffers[0] = nullptr;
    buffers[1] = nullptr;

    // // 处理device_id（若需要设置CUDA设备，建议在这里检查有效性）
    // this->device_id = device_id;  // 假设类中有device_id成员
    cudaError_t err = cudaSetDevice(0);
    if (err != cudaSuccess) {
        std::cerr << "Warning: cudaSetDevice(" << device_id << ") failed! " << cudaGetErrorString(err) << std::endl;
    }
}

YoloV5::~YoloV5()
{
    cudaStreamDestroy(stream);
    context->destroy();
    //CUDA_CHECK(cudaFree(buffers[inputIndex]));
    //CUDA_CHECK(cudaFree(buffers[outputIndex]));
    engine->destroy();
    runtime->destroy();
   
}

int YoloV5::get_Batch(){
    // return MAX_BATCH;
}

cv::Mat preprocess_img(cv::Mat &img)
{
        int w, h, x, y;
        float r_w = Yolo::INPUT_W / (img.cols * 1.0);
        float r_h = Yolo::INPUT_H / (img.rows * 1.0);
        if (r_h > r_w)
        {
            w = Yolo::INPUT_W;
            h = r_w * img.rows;
            x = 0;
            y = (Yolo::INPUT_H - h) / 2;
        }
        else
        {
            w = r_h * img.cols;
            h = Yolo::INPUT_H;
            x = (Yolo::INPUT_W - w) / 2;
            y = 0;
        }
        cv::Mat re(h, w, CV_8UC3);
        cv::resize(img, re, re.size(), 0, 0, cv::INTER_LINEAR);
        cv::Mat out(Yolo::INPUT_H, Yolo::INPUT_W, CV_8UC3, cv::Scalar(128, 128, 128));
        re.copyTo(out(cv::Rect(x, y, re.cols, re.rows)));
        return out;
}


void YoloV5::ReadImageData(cv::Mat image,float data[])
{
    cv::Mat pr_img = preprocess_img(image); // letterbox BGR to RGB
    int i = 0, b = 0;
    for (int row = 0; row < INPUT_H; ++row)
    {
        uchar *uc_pixel = pr_img.data + row * pr_img.step;
        for (int col = 0; col < INPUT_W; ++col)
        {
            data[b * 3 * INPUT_H * INPUT_W + i] = (float)uc_pixel[2] / 255.0;
            data[b * 3 * INPUT_H * INPUT_W + i + INPUT_H * INPUT_W] = (float)uc_pixel[1] / 255.0;
            data[b * 3 * INPUT_H * INPUT_W + i + 2 * INPUT_H * INPUT_W] = (float)uc_pixel[0] / 255.0;
            uc_pixel += 3;
            ++i;
        }
    }
}

void YoloV5::doInference(IExecutionContext &context, cudaStream_t &stream, void **buffers, float *input, float *output, int batchSize)
{
    // DMA input batch data to device, infer on the batch asynchronously, and DMA output back to host
   CUDA_CHECK(cudaMemcpyAsync(buffers[0], input, batchSize * 3 * INPUT_H * INPUT_W * sizeof(float), cudaMemcpyHostToDevice, stream));
    context.enqueue(batchSize, buffers, stream, nullptr);
    CUDA_CHECK(cudaMemcpyAsync(output, buffers[1], batchSize * OUTPUT_SIZE * sizeof(float), cudaMemcpyDeviceToHost, stream));
    cudaStreamSynchronize(stream);
}

int YoloV5::InitResource(const char* engine_name)
{
    cout << "Prepare Engine Data..." << endl;
    runtime = nullptr;
    engine = nullptr;
    context = nullptr;
    trtModelStream = nullptr;
    cudaError_t err = cudaSetDevice(DEVICE);
    if (err != cudaSuccess) {
        cout << "Error: cudaSetDevice failed! " << cudaGetErrorString(err) << endl;
        return false;
    }


    // 仅保留必要的检查，移除其他操作
    if (engine_name == nullptr) return false;
    cout << "Engine path: " << engine_name << endl;
    ifstream file(engine_name, ios::binary);
    if (file.good())
    {
#ifdef VERIFY
        file.seekg(0, file.end);
        int file_len = file.tellg();
        size = file_len -40;
        file.seekg(0, file.beg);
        trtModelStream = new char[size];
        assert(trtModelStream);
        file.read(trtModelStream, size-1024);
        file.seekg(0, file.beg);
        file.seekg(file_len-1024, file.beg);
        file.read(trtModelStream+size-1024,1024);
        file.close();
#else
        file.seekg(0, file.end);
        size = file.tellg();
        file.seekg(0, file.beg);
        trtModelStream = new char[size];
        assert(trtModelStream);
        file.read(trtModelStream, size);
        file.close();
#endif
    }else
    {
        cout << "Prepare Engine Data Error..." << endl;
        return false;
    }
    runtime = createInferRuntime(gLogger);
    assert(runtime != nullptr);
    engine = runtime->deserializeCudaEngine(trtModelStream, size);
    assert(engine != nullptr);
    context = engine->createExecutionContext();
    assert(context != nullptr);
    delete[] trtModelStream;
    assert(engine->getNbBindings() == 2);
    // In order to bind the buffers, we need to know the names of the input and output tensors.
    // Note that indices are guaranteed to be less than IEngine::getNbBindings()
    const int inputIndex = engine->getBindingIndex(INPUT_BLOB_NAME);
    const int outputIndex = engine->getBindingIndex(OUTPUT_BLOB_NAME);
    assert(inputIndex == 0);
    assert(outputIndex == 1);
    // Create GPU buffers on device
    CUDA_CHECK(cudaMalloc(&buffers[inputIndex], BATCH_SIZE * 3 * INPUT_H * INPUT_W * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&buffers[outputIndex], BATCH_SIZE * OUTPUT_SIZE * sizeof(float)));
    // Create stream
    CUDA_CHECK(cudaStreamCreate(&stream));

    // // prepare input data cache in pinned memory 
    // CUDA_CHECK(cudaMallocHost((void**)&img_host, MAX_IMAGE_INPUT_SIZE_THRESH * 3));
    // // prepare input data cache in device memory
    // CUDA_CHECK(cudaMalloc((void**)&img_device, MAX_IMAGE_INPUT_SIZE_THRESH * 3));

    cout << "Prepare Engine Data Ok..." << endl;
    return true;
   
}




int YoloV5::preprocess(std::vector<bm::FrameBaseInfo>& frames, std::vector<bm::FrameInfo>& frame_infos) 
{   
    for (auto& fr : frames) {
        cv::Mat img = fr.original.clone();  // 克隆原始图像
        if (img.empty()) {
            cout << "传入的图片到preprocess是空的" << endl;
            ERROR_LOG("Empty frame detected");
            continue;
        }

        // 预处理图像
        cv::Mat processed_img = preprocess_img(img);  // 注意：确保此函数不修改原图
        if (processed_img.empty()) {
            cout << "预处理后的图像为空" << endl;
            continue;
        }

        // 更新帧信息
        fr.resized = processed_img.clone();  // 保存预处理后的图像到 resized
        fr.original = img.clone();           // 保留原始图像（可选，根据需求决定是否覆盖）
        cv::resize(fr.original,fr.cvimg ,cv::Size(1280,720));
        

        // 创建 FrameInfo 并添加当前帧
        bm::FrameInfo fr_info;
        fr_info.frames.push_back(fr);
        frame_infos.push_back(fr_info);
    }
    return 0;
}



int YoloV5::forward(std::vector<bm::FrameInfo>& frame_infos)
{
    float data[3 * INPUT_H * INPUT_W];
    float prob[OUTPUT_SIZE];
    vector<Yolo::Detection> res;
     
    for(auto &fr : frame_infos)
    {
       for(auto & f : fr.frames)
       {
            if(f.resized.empty()) {
                continue;  // 跳过当前帧
            }
            ReadImageData(f.resized,data);
            doInference(*context, stream, buffers, data, prob, BATCH_SIZE);
            nms(res, prob, CONF_THRESH, NMS_THRESH);
            unsigned int num = res.size();
            for (size_t j = 0; j < num; j++)
            {
                BoundingBox tmpbox;
                cv::Rect2f tmp = Getrect(f.cvimg, res[j].bbox);
                tmpbox.class_id = res[j].class_id;
                tmpbox.conf = res[j].conf;
                tmpbox.bbox = tmp;
                //if(tmpbox.conf >= confident)
                fr.obj_boxes.push_back(tmpbox);
            }  
        }
        if (m_pfnDetectFinish != nullptr) {
            m_pfnDetectFinish(fr);
        }
    }
    return 0;
}

//主要功能是从 YOLOv5 模型的输出中提取目标框（bounding box）信息
// 并进行非极大值抑制（NMS）等处理，最终将处理后的目标框信息存储到 FrameInfo 对象中
int YoloV5::postprocess(std::vector<bm::FrameInfo> &frame_infos)
{
    //后处理逻辑和检测都在一个地方实现
    // unsigned int num;
    // float prob[OUTPUT_SIZE];
    // for(auto &fi : frame_infos)
    //  {
    //     if (m_pfnDetectFinish != nullptr) {
    //         m_pfnDetectFinish(fi);
    //     }
    // }
    // return 0;
}

int YoloV5::track(std::vector<bm::FrameInfo> &frames) {
    // 处理每一帧的目标检测结果
    // 这里可以根据需要进行目标跟踪的逻辑
    for (int i = 0; i < frames.size(); ++i) {
        auto &frame_info = frames[i];
        if (m_nextMediaPipe) {
             m_nextMediaPipe->push_frame(frames[i]);
           // m_nextMediaPipe->push_frame(frame_info);
        }
     
    }
    return 0;
}