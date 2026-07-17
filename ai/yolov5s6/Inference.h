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
#ifndef __YOLO_V5__
#define __YOLO_V5__
    #include <iostream>
    //#include <chrono>
    #include <cstdint>
    #include "logging.h"
    #include "cuda_utils.h"
    #include <opencv2/opencv.hpp>
    #include "common.hpp"
    #include "../../basefunc/basetype.h"
    #include "../../encode/encode.h"
    using namespace std;
    using namespace bds;
  
    class CInference
    {
    public:
        CInference();
        ~CInference();
        bool LoadEngine(string engine_name);
        unsigned int Predict(cv::Mat image,vector<BoundingBox> & box,float confident);
        char m_labels[80][64];
    protected:
        void ReadImageData(cv::Mat image,float data[]);
        void doInference(IExecutionContext &context, cudaStream_t &stream, void **buffers,\
                            float *input, float *output, int batchSize);
        cv::Rect2f Getrect(cv::Mat &img, float bbox[4]);
    private:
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
    };
#endif
