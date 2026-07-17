
#define USE_FP16 // comment out this if want to use FP32
#define DEVICE 0 // GPU id
#define NMS_THRESH 0.4
#define CONF_THRESH 0.5
#define BATCH_SIZE 1
#define MAX_IMAGE_INPUT_SIZE_THRESH 3000 * 3000 // ensure it exceed the maximum size in the input images !


#define NET l // s m l x
#define NETSTRUCT(str) createEngine_##str
#define CREATENET(net) NETSTRUCT(net)
#define STR1(x) #x
#define STR2(x) STR1(x)
// #ifndef __YOLO_V5__
// #define __YOLO_V5__



#include <fstream>
#include <cstdint>
#include "opencv2/opencv.hpp"
#include <sys/time.h>
#include "../modules/bmutility/bmutility.h"
#include "../common/inference3.h"
#include "../modules/tracker/bm_tracker.h"
#include "../modules/bmutility/bmutility_basemodel.hpp"
#include "./algofuncs/utils.h"
#include "NvInfer.h"
#include "yololayer.h"
#include <cuda_runtime_api.h>
#include <device_launch_parameters.h>
#include "cuda_utils.h"
#include "logging.h"


#define MODEL_INPUT_WIDTH	640
#define MODEL_INPUT_HEIGHT	640
#define RGB_IMAGE_SIZE_F32(width, height, channel) ((width) * (height) * (channel) * 4)
#define RGB_IMAGE_SIZE_U8(width, height, channel) ((width) * (height) * (channel))
#define IMAGE_CHAN_SIZE_F32(width, height) ((width) * (height) * 4)
#define IMAGE_CHAN_SIZE_U8(width, height) ((width) * (height))





class YoloV5 : public bm::DetectorDelegate<bm::FrameBaseInfo, bm::FrameInfo> 
             , public bm::BaseModel 
{
    int m_net_h, m_net_w;
    int src_w,src_h;

    //acsend 
    const uint32_t kGridSize[3][2] = {{80, 80}, {40, 40}, {20, 20}};
    const int anchor[3][3][2] = {{{10,13},{16,30},{33,23}}, {{30,61},{62,45},{59,119}}, {{116,90},{156,198},{373,326}}};
    const int stride[3] = {8, 16, 32};       
    std::vector<std::vector<std::vector<int>>> m_anchors{{{10, 13}, {16, 30}, {33, 23}},
                                                         {{30, 61}, {62, 45}, {59, 119}},
                                                         {{116, 90}, {156, 198}, {373, 326}}};    
    // float YoloV5::sigmoid(float val){
    //     return 1.0/(1.0+exp(-val));
    // }
    struct v5Rect {
        uint32_t ltX = 0;
        uint32_t ltY = 0;
        uint32_t rbX = 0;
        uint32_t rbY = 0;
    };

    typedef struct Box_t {
        v5Rect rect;
        float score;
        uint32_t cls;
        char labels[64];
        float value;
    }Box;

    typedef struct BBox_t {
        Box box[800];
        uint32_t num;
    }BBox;


private:
   
    const char* omModelPath;

    std::thread thread_;
    char *outFolder_;
    PicDesc picDesc_;
    int m_numClass;
   

    size_t size;
    uint8_t* img_host = nullptr;
    uint8_t* img_device = nullptr;
    void *buffers[2];
    int inputIndex;
    int outputIndex;
    Logger gLogger;

    cudaStream_t stream;
    IRuntime *runtime;
    ICudaEngine *engine;
    IExecutionContext *context;
    char *trtModelStream;
    const int INPUT_H,INPUT_W,CLASS_NUM,OUTPUT_SIZE;
    const char *INPUT_BLOB_NAME,*OUTPUT_BLOB_NAME;




    float YoloV5::sigmoid(float x);

    int YoloV5::argmax(float* data, int dsize);


    //vector<BBox> YoloV5::nmsAllClasses(const float nmsThresh,vector<BBox>& binfo, const uint numClasses);
    int YoloV5::nmsAllClasses(float nmsThresh, std::vector<YoloV5::Box>& binfo,YoloV5::BBox *boxlists,uint numClasses);
    void YoloV5::NMS(std::vector<bds::BoundingBox> &binfo, float nmsConfidence);
    //vector<Box> YoloV5::nonMaximumSuppression(const float nmsThresh,vector<Box> binfo);
    vector<YoloV5::Box> YoloV5::nonMaximumSuppression(float nmsThresh,vector<Box> binfo);

    //ascend date copy
    //void YoloV5::extract_yolobox_cpu(bm::FrameInfo& frameInfo);

    

public:

    YoloV5(const char* omModelPath_,int class_num,int device_id);  // 添加这个声明
    ~YoloV5();
    int YoloV5::InitResource(const char* engine_name);
    
    char m_labels[80][64];
    virtual int get_Batch();
    virtual int preprocess(std::vector<bm::FrameBaseInfo>& frames, std::vector<bm::FrameInfo>& frame_info) override ;
    virtual int forward(std::vector<bm::FrameInfo>& frame_info) override ;
    virtual int postprocess(std::vector<bm::FrameInfo> &frame_info) override;
    virtual int track(std::vector<bm::FrameInfo> &frames) override;

protected:
        void ReadImageData(cv::Mat image,float data[]);
        void doInference(IExecutionContext &context, cudaStream_t &stream, void **buffers,\
                            float *input, float *output, int batchSize);
        cv::Rect2f Getrect(cv::Mat &img, float bbox[4]);
};