#include "Inference.h"
CInference::CInference():INPUT_H(Yolo::INPUT_H),
                         INPUT_W(Yolo::INPUT_W),
                         CLASS_NUM(Yolo::CLASS_NUM),
                         OUTPUT_SIZE(Yolo::MAX_OUTPUT_BBOX_COUNT * sizeof(Yolo::Detection) / sizeof(float) + 1),
                         INPUT_BLOB_NAME("data"),
                         OUTPUT_BLOB_NAME("prob")
{
    size = 0;
    m_labels[80][64] = {0};
}
CInference::~CInference()
{
    cudaStreamDestroy(stream);
    context->destroy();
    //CUDA_CHECK(cudaFree(buffers[inputIndex]));
    //CUDA_CHECK(cudaFree(buffers[outputIndex]));
    engine->destroy();
    runtime->destroy();
   
}
bool CInference::LoadEngine(string engine_name)
{
    cout << "Prepare Engine Data..." << endl;
    runtime = nullptr;
    engine = nullptr;
    context = nullptr;
    trtModelStream = nullptr;
    cudaSetDevice(DEVICE);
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
void CInference::ReadImageData(cv::Mat image,float data[])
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
cv::Rect2f CInference::Getrect(cv::Mat &img, float bbox[4])
{
    int l, r, t, b;
    float r_w = Yolo::INPUT_W / (img.cols * 1.0);
    float r_h = Yolo::INPUT_H / (img.rows * 1.0);
    if (r_h > r_w)
    {
        l = bbox[0] - bbox[2] / 2.f;
        r = bbox[0] + bbox[2] / 2.f;
        t = bbox[1] - bbox[3] / 2.f - (Yolo::INPUT_H - r_w * img.rows) / 2;
        b = bbox[1] + bbox[3] / 2.f - (Yolo::INPUT_H - r_w * img.rows) / 2;
        l = l / r_w;
        r = r / r_w;
        t = t / r_w;
        b = b / r_w;
    }
    else
    {
        l = bbox[0] - bbox[2] / 2.f - (Yolo::INPUT_W - r_h * img.cols) / 2;
        r = bbox[0] + bbox[2] / 2.f - (Yolo::INPUT_W - r_h * img.cols) / 2;
        t = bbox[1] - bbox[3] / 2.f;
        b = bbox[1] + bbox[3] / 2.f;
        l = l / r_h;
        r = r / r_h;
        t = t / r_h;
        b = b / r_h;
    }
    return cv::Rect2f(l, t, r - l, b - t);
}
void CInference::doInference(IExecutionContext &context, cudaStream_t &stream, void **buffers, float *input, float *output, int batchSize)
{
    // DMA input batch data to device, infer on the batch asynchronously, and DMA output back to host
   CUDA_CHECK(cudaMemcpyAsync(buffers[0], input, batchSize * 3 * INPUT_H * INPUT_W * sizeof(float), cudaMemcpyHostToDevice, stream));
    context.enqueue(batchSize, buffers, stream, nullptr);
    CUDA_CHECK(cudaMemcpyAsync(output, buffers[1], batchSize * OUTPUT_SIZE * sizeof(float), cudaMemcpyDeviceToHost, stream));
    cudaStreamSynchronize(stream);
}

unsigned int CInference::Predict(cv::Mat image,vector<BoundingBox> & dst,float confident)
{
    float data[3 * INPUT_H * INPUT_W];
    float prob[OUTPUT_SIZE];
    vector<Yolo::Detection> res;
    ReadImageData(image,data);
    //auto start = chrono::system_clock::now();

    //auto end = chrono::system_clock::now();
    //cout <<"time span:"<< chrono::duration_cast<chrono::milliseconds>(end - start).count() << "ms" << endl;
    // size_t size_image = image.cols * image.rows * 3;
    // size_t size_image_dst = INPUT_H * INPUT_W * 3;
    // //copy data to pinned memory
    // memcpy(img_host, image.data, size_image);
    // //copy data to device memory
    // CUDA_CHECK(cudaMemcpyAsync(img_device, img_host, size_image, cudaMemcpyHostToDevice, stream));
    // preprocess_kernel_img(img_device, image.cols, image.rows, (float*)buffers[inputIndex], INPUT_W, INPUT_H, stream);

    doInference(*context, stream, buffers, data, prob, BATCH_SIZE);
    nms(res, prob, CONF_THRESH, NMS_THRESH);
    unsigned int num = res.size();
    for (size_t j = 0; j < num; j++)
    {
        BoundingBox tmpbox;
        cv::Rect2f tmp = Getrect(image, res[j].bbox);
        tmpbox.class_id = res[j].class_id;
        tmpbox.conf = res[j].conf;
        tmpbox.bbox = tmp;
        if(tmpbox.conf >= confident)
            dst.push_back(tmpbox);
    }
    return num;
}