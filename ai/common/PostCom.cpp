#include "PostCom.h"
CPostData::CPostData()
{
    m_is_debug = 0;
    m_curl_heart = NULL;
    m_headerlist_heart = NULL;
    m_curl_data = NULL;
    m_headerlist_data = NULL;
}
CPostData::~CPostData()
{
    curl_easy_cleanup(m_curl_heart);
    curl_slist_free_all(m_headerlist_heart);
    curl_easy_cleanup(m_curl_data);
    curl_slist_free_all(m_headerlist_data);
    curl_global_cleanup();
    // cout<<"-----------------~CPostData"<<endl;
}
void CPostData::SetPostHeartUrl(const char *url, int delay_ms)
{
    curl_global_init(CURL_GLOBAL_ALL); //全局初始化
    m_curl_heart = curl_easy_init();
    curl_easy_setopt(m_curl_heart, CURLOPT_VERBOSE, 0);
    curl_easy_setopt(m_curl_heart, CURLOPT_TIMEOUT_MS, delay_ms);
    // 设置URL
    curl_easy_setopt(m_curl_heart, CURLOPT_URL, url);
    m_headerlist_heart = curl_slist_append(m_headerlist_heart, "Content-Type:application/json");
    curl_easy_setopt(m_curl_heart, CURLOPT_HTTPHEADER, m_headerlist_heart);
    curl_easy_setopt(m_curl_heart, CURLOPT_TCP_NODELAY, 0);
    curl_easy_setopt(m_curl_heart, CURLOPT_CONNECTTIMEOUT_MS, 10);
    curl_easy_setopt(m_curl_heart, CURLOPT_POST, 1); // POST
}
void CPostData::SetPostMsgDataUrl(const char *url, int delay_ms)
{
    curl_global_init(CURL_GLOBAL_ALL); //全局初始化
    m_curl_data = curl_easy_init();
    curl_easy_setopt(m_curl_data, CURLOPT_VERBOSE, 0);
    curl_easy_setopt(m_curl_data, CURLOPT_TIMEOUT_MS, delay_ms);
    // 设置URL
    curl_easy_setopt(m_curl_data, CURLOPT_URL, url);
    m_headerlist_data = curl_slist_append(m_headerlist_data, "Content-Type:application/json");
    curl_easy_setopt(m_curl_data, CURLOPT_HTTPHEADER, m_headerlist_data);
    curl_easy_setopt(m_curl_data, CURLOPT_TCP_NODELAY, 0);
    curl_easy_setopt(m_curl_data, CURLOPT_CONNECTTIMEOUT_MS, 10);
    // curl_easy_setopt(m_curl_data, CURLOPT_TCP_KEEPINTVL, 60L);
    // curl_easy_setopt(m_curl_data, CURLOPT_TCP_KEEPALIVE, 60L);
    curl_easy_setopt(m_curl_data, CURLOPT_POST, 1); // POST
}
void CPostData::PostHeart(string data)
{
    //std::cout<<"post data "<< data<<std::endl;
    curl_easy_setopt(m_curl_heart, CURLOPT_POSTFIELDS, data.c_str()); //json data
    m_res_heart = curl_easy_perform(m_curl_heart);
    if (m_res_heart != CURLE_OK)
    {
        if (m_is_debug >= 0)
        {
            const char *szErr = curl_easy_strerror(m_res_data);
            fprintf(stderr, "***************heart post failed: %s\n", szErr);
        }
        else
        {
            ;
        }
    }
    else
    {
        if (m_is_debug >= 0)
        {
            std::cout << "***heart*****:" << m_res_data << std::endl;
        }
        else
        {
            ;
        }
    }
    curl_global_cleanup();
}
void CPostData::PostMsgData(string data)
{
    //std::string data = msg.dump(4);
    curl_easy_setopt(m_curl_data, CURLOPT_POSTFIELDS, data.c_str()); //json data
    m_res_data = curl_easy_perform(m_curl_data);
    if (m_res_data != CURLE_OK)
    {
        if (m_is_debug >= 0)
        {
            const char *szErr = curl_easy_strerror(m_res_data);
            //fprintf(stderr, "***************data post failed: %s\n", szErr);
            LOGE("PostEvent PostMsgData failed:",szErr);
        }
        else
        {
            ;
        }
    }
    else
    {

        if (m_is_debug >= 0)
        {
            // std::cout << "***data*****:" << m_res_data << std::endl;
            // LOGI("PostEvent PostMsgData:",m_res_data);
            LOGI("PostEvent PostMsgData Success!","");
        }
        else
        {
            ;
        }
    }
    curl_global_cleanup();
}
void CPostData::SetDebug(int is_debug)
{
    m_is_debug = is_debug;
}