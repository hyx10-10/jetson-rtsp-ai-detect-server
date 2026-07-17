#ifndef __POST_COM__
#define __POST_COM__
#include <iostream>
#include <fstream>
#include <iomanip>
#include <curl/curl.h>

#include <string>
#include "ylog.h"
using namespace std;
class CPostData
{
public:
    CPostData();
    ~CPostData();
    void SetDebug(int is_debug);
    void SetPostHeartUrl(const char *url, int delay_ms);
    void SetPostMsgDataUrl(const char *url, int delay_ms);
    void PostHeart(string data);
    void PostMsgData(string data);
private:
    int m_is_debug;
    string m_post_data_url;
    string m_post_heart_url;
    CURL *m_curl_heart, *m_curl_data;
    struct curl_slist *m_headerlist_heart, *m_headerlist_data;
    CURLcode m_res_heart, m_res_data;
};
#endif