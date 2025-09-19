#include "stdafx.h"
#include "gbase_svr_evhttp.h"
#include <evhttp.h>
#include <event.h>
#ifdef WIN32	
#include <WinSock2.h>
#pragma comment(lib,"libevent_extras.lib")
#pragma comment(lib,"libevent_core.lib")
#pragma comment(lib,"libevent.lib")
#pragma comment(lib,"ws2_32.lib")
#pragma comment(lib,"wsock32.lib")
#pragma comment(lib,"Gdi32.lib")
#endif
//**************************************************************************************************************************************************
//INCLUDE 	D:\dev.code\Comm\libevent\include
//LIB		D:\devlibrary\libcurl\curl-7.79.1\builds\libcurl-vc-x64-release-dll-ipv6-sspi-schannel\lib
//sudo apt-get install libssl-dev
//sudo apt-get install libevent-dev
//-levent
//**************************************************************************************************************************************************
#include "gbase_ini.h"
#include "gbase_log.h"
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
extern GMRCSystemLog           m_oLog;
//=========================================================================================
extern int GB2312ToUTF8(char *inbuf, size_t inlen, char *outbuf, size_t outlen);
extern int UTF8ToGB2312(char *inbuf, size_t inlen, char *outbuf, size_t outlen);
//=========================================================================================
#define WEBROOT "./webroot/"
#define DEFAULT_INDEX "index.html"
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
GMRCServerHttp::GMRCServerHttp()
{
	m_strSvrAddr = "127.0.0.1";
	m_strSvrPort = "8081";
	m_pHttpServer = NULL;
	m_pHttpFileProcSender = NULL;
	m_fnHttpFileProc = NULL;
	m_fnHttpPostProc = NULL;
	m_fnHttpGetProc = NULL;
	m_nLocalANSINetUTF8 = 1;
}
GMRCServerHttp::~GMRCServerHttp()
{
	OnUninitialize();
}
int	GMRCServerHttp::OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* 毫秒 */)
{
#ifdef _WINDOWS
	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 0), &wsaData);
#endif
	return GMRCStocker::OnInitialize(sCaption,sDevGUID, nScoutTime);
}
void  GMRCServerHttp::OnUninitialize()
{
	DevStop();
	GMRCStocker::OnUninitialize();
}
int	GMRCServerHttp::DevInit(GBaseIni& oCfg)
{
	char sInfo[400];
	//==================================================================================================================================================
	memset(sInfo,0,sizeof(sInfo));
	oCfg.iniGetString("HttpServer","SvrAddr", sInfo,sizeof(sInfo),"");
	m_strSvrAddr = sInfo;
	//==================================================================================================================================================
	memset(sInfo, 0, sizeof(sInfo));
	oCfg.iniGetString("HttpServer", "SvrPort", sInfo, sizeof(sInfo), "8989");
	if (sInfo[0] == 0)strcpy(sInfo, "8989");
	m_strSvrPort = sInfo;
	//==================================================================================================================================================
	memset(sInfo, 0, sizeof(sInfo));
	oCfg.iniGetString("HttpServer", "BasePath", sInfo, sizeof(sInfo), "./webroot/");
	if (sInfo[0] == 0)strcpy(sInfo, "./webroot/");
	m_strBasePath = sInfo;
	m_nLocalANSINetUTF8 = oCfg.iniGetInt("HttpServer","LocalANSINetUTF8",1);
	//==================================================================================================================================================
	return  GMRCStocker::DevInit(oCfg);
}
int	GMRCServerHttp::DevStart()
{
	return GMRCStocker::DevStart();
}
void GMRCServerHttp::DevStop()
{
	try
	{
		if (m_pHttpServer != NULL)
			evhttp_free(m_pHttpServer);
		m_pHttpServer = NULL;
	}
	catch (...)
	{
	}	
	GMRCStocker::DevStop();
}
void GMRCServerHttp::on_http_upload(struct evhttp_request *req)
{
	struct evbuffer*	evb = NULL;
	struct evkeyvalq	params;
	const char *		data;
	size_t				len;
	char *				content_type;
	int					n;

	//--DEBUGstd::cout<<"on_http_upload-->>1111111..."<<std::endl;

	if (evhttp_request_get_command(req) != EVHTTP_REQ_POST)
	{
		evhttp_send_error(req, HTTP_BADREQUEST, "Bad request");
		return;
	}
	//--DEBUGstd::cout<<"on_http_upload-->>2222..."<<std::endl;
		// 获取上传文件的Content-Type和文件名
	content_type = (char*)evhttp_find_header(evhttp_request_get_input_headers(req), "Content-Type");
	if (!content_type || strstr(content_type, "multipart/form-data") == NULL)
	{
		evhttp_send_error(req, HTTP_BADREQUEST, "Bad request");
		return;
	}
	//--DEBUGstd::cout<<"on_http_upload-->>3333..."<<std::endl;
	const char *boundary = strchr(content_type, '=');
	if (!boundary)
	{
		evhttp_send_error(req, HTTP_BADREQUEST, "Bad request");
		return;
	}
	boundary++;
	//--DEBUGstd::cout<<"on_http_upload-->>44444..."<<std::endl;
		// 解析上传的表单数据
	evhttp_parse_query_str(evhttp_request_get_uri(req), &params);

	// 获取上传文件的内容和长度
	struct evbuffer *buf = evhttp_request_get_input_buffer(req);
	len = evbuffer_get_length(buf);
	data = (const char *)evbuffer_pullup(buf, -1);


	char strFileName[400];
	memset(strFileName, 0, sizeof(strFileName));
	OnHttpBoundaryData2File((char*)m_strBasePath.data(), strFileName, sizeof(strFileName), boundary, data, len);
	//===================================================================================================
	std::string strReply;
	if (m_fnHttpFileProc != NULL)
	{
		(m_fnHttpFileProc)(strFileName, strReply, m_pHttpFileProcSender);
		#ifdef _WIN32
		DeleteFileA(strFileName);
		#else
		unlink(strFileName);
		#endif // _WIN32
	}
	//--DEBUGstd::cout<<"on_http_upload-->>5555..."<<std::endl;
		//===================================================================================================
		// 发送响应
	evb = evbuffer_new();
	evhttp_add_header(evhttp_request_get_output_headers(req), "Content-Type", "application/json");
	if (strReply.size() > 0)
		evbuffer_add_printf(evb, strReply.data());
	else
		evbuffer_add_printf(evb, "File uploaded: %s\n", strFileName);
	evhttp_send_reply(req, HTTP_OK, "OK", evb);
}
int GMRCServerHttp::OnProcesserCenter()
{
	/*
	//初始化
	event_init();
	//启动http服务端
	m_pHttpServer = evhttp_start(m_strSvrAddr.data(), atoi(m_strSvrPort.data()));
	if (m_pHttpServer == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,%s\n", __LINE__, "http server start failed.");
		return -1;
	}
	m_oLog.OnLogText(__FUNCTION__, (char*)"Http Server start[%s:%s]", m_strSvrAddr.data(),m_strSvrPort.data());
	//设置请求超时时间(s)
	evhttp_set_timeout(m_pHttpServer, 75);
	//设置事件处理函数，evhttp_set_cb针对每一个事件(请求)注册一个处理函数，
	//区别于evhttp_set_gencb函数，是对所有请求设置一个统一的处理函数
	evhttp_set_cb(m_pHttpServer, "/post", HandlerMsgPOST, this);
	evhttp_set_cb(m_pHttpServer, "/get", HandlerMsgGET, this);
	evhttp_set_cb(m_pHttpServer, "/upload", HandlerFileUpload, this);
	//循环监听
	event_dispatch();
	
	if (m_pHttpServer != NULL)
		evhttp_free(m_pHttpServer);
	m_pHttpServer = NULL;
	*/
	return StartHTTPServer();
}
int	GMRCServerHttp::StartHTTPServer()
{
	int nRet;
#ifdef _WINDOWS
	WSADATA wsaData;
	WSAStartup(MAKEWORD(1, 1), &wsaData);
#endif

	struct event_base *base = event_base_new();
	if (base == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"Failed to create event base");
		return -1;
	}

	struct evhttp *http_server = evhttp_new(base);
	if (http_server == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"Failed to create http server");
		return -1;
	}
	if(m_strSvrAddr.size()<1)
		nRet = evhttp_bind_socket(http_server, NULL, atol(m_strSvrPort.data()));
	else
		nRet = evhttp_bind_socket(http_server, m_strSvrAddr.data(), atol(m_strSvrPort.data()));
	if (nRet != 0)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"Http server start[%s:%d]=%d", m_strSvrAddr.data(), atol(m_strSvrPort.data()), nRet);
		return -2;
	}
	evhttp_set_gencb(http_server,HandlerHttpRequest, this);
	/*
	nRet = evhttp_set_cb(http_server, "/post", HandlerMsgPOST, this);
	nRet = evhttp_set_cb(http_server, "/get", HandlerMsgGET, this);
	nRet = evhttp_set_cb(http_server, "/upload", HandlerFileUpload, this);
	*/
	m_oLog.OnLogText(__FUNCTION__, (char*)"Http server evhttp_set_cb[%s:%d]=%d", m_strSvrAddr.data(), atol(m_strSvrPort.data()), nRet);

	m_oLog.OnLogText(__FUNCTION__, (char*)"Http server start[%s:%d]=%d", m_strSvrAddr.data(), atol(m_strSvrPort.data()), nRet);
	event_base_dispatch(base);

	m_oLog.OnLogText(__FUNCTION__, (char*)"Http server stop[%s:%d]=%d", m_strSvrAddr.data(), atol(m_strSvrPort.data()), nRet);
	evhttp_free(http_server);
	event_base_free(base);
	return 1;
}

//解析post请求数据
void GMRCServerHttp::get_post_message(char *buf, struct evhttp_request *req)
{
	size_t post_size = 0;

	post_size = evbuffer_get_length(req->input_buffer);//获取数据长度
	m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,post len:%d", __LINE__, post_size);
	if (post_size <= 0)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,post msg is empty!", __LINE__);
		return;
	}
	else
	{
		size_t copy_len = post_size > EAOB_POST_BUFF_SIZE ? EAOB_POST_BUFF_SIZE : post_size;
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,post len:%d, copy_len:%d", __LINE__, post_size, copy_len);
		memcpy(buf, evbuffer_pullup(req->input_buffer, -1), copy_len);
		buf[post_size] = '\0';
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,post msg:%s", __LINE__, buf);
	}
}

//解析http头，主要用于get请求时解析uri和请求参数
char *GMRCServerHttp::find_http_header(struct evhttp_request *req, struct evkeyvalq *params, const char *query_char)
{
	if (req == NULL || params == NULL || query_char == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,%s", __LINE__, "input params is null.");
		return NULL;
	}

	struct evhttp_uri *decoded = NULL;
	char *query = NULL;
	char *query_result = NULL;
	const char *path;
	const char *uri = evhttp_request_get_uri(req);//获取请求uri

	if (uri == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,evhttp_request_get_uri return null", __LINE__);
		return NULL;
	}
	else
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,Got a GET request for <%s>", __LINE__, uri);
	}

	//解码uri
	decoded = evhttp_uri_parse(uri);
	if (!decoded)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,It's not a good URI. Sending BADREQUEST", __LINE__);
		evhttp_send_error(req, HTTP_BADREQUEST, 0);
		return "";
	}

	//获取uri中的path部分
	path = evhttp_uri_get_path(decoded);
	if (path == NULL)
	{
		path = "/";
	}
	else
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,path is:%s\n", __LINE__, path);
	}

	//获取uri中的参数部分
	query = (char*)evhttp_uri_get_query(decoded);
	if (query == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"====line:%d,evhttp_uri_get_query return null\n", __LINE__);
		return NULL;
	}

	//查询指定参数的值
	evhttp_parse_query_str(query, params);
	query_result = (char*)evhttp_find_header(params, query_char);

	return query_result;
}
//curl -i -X POST -H "Content-Type: application/json" -d "{\"key\":\"val\"}"  http://192.168.1.45:8899
void GMRCServerHttp::HandlerHttpRequest(struct evhttp_request *req, void *arg)
{
	GMRCServerHttp* pSvr = (GMRCServerHttp*)arg;
	if (req == NULL || arg == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"input param req or arg is null.");
		return;
	}
	const char*			uri = evhttp_request_get_uri(req);
	const char *		path;
	if (uri == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"evhttp_request_get_uri return null");
		return;
	}
	struct evhttp_uri *	decoded = evhttp_uri_parse(uri);
	//解码uri
	decoded = evhttp_uri_parse(uri);
	if (!decoded)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"It's not a good URI. Sending BADREQUEST");
		evhttp_send_error(req, HTTP_BADREQUEST, 0);
		return;
	}
	//============================================================================================
	//获取uri中的path部分
	path = evhttp_uri_get_path(decoded);
	if (path == NULL)path = "/";
	//获取uri中的参数部分
	char *	query = (char*)evhttp_uri_get_query(decoded);
	if (query == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"evhttp_uri_get_query return null");
		query = "";
	}
	//============================================================================================
	//消息报头
	evkeyvalq* headers = evhttp_request_get_input_headers(req);
	for (evkeyval* p = headers->tqh_first; p != NULL; p = p->next.tqe_next) 
		std::cout << p->key << ":" << p->value << std::endl;
	//============================================================================================
	std::string strData ="OK" ;
	//=======================================================================================
	switch (evhttp_request_get_command(req))
	{
		case EVHTTP_REQ_GET: if(pSvr->OnRequestGET(req,strData, uri, path, query)==0)return; break;
		case EVHTTP_REQ_POST:
		{
			//获取请求数据，一般是json格式的数据
			size_t post_size = 0;
			char buf[EAOB_POST_BUFF_SIZE] = { 0 };
			post_size = evbuffer_get_length(req->input_buffer);//获取数据长度
			m_oLog.OnLogText(__FUNCTION__, (char*)"post data len:%d", post_size);
			if (post_size <= 0)
				m_oLog.OnLogText(__FUNCTION__, (char*)"post msg is empty!\n");
			else
			{
				size_t copy_len = post_size > EAOB_POST_BUFF_SIZE ? EAOB_POST_BUFF_SIZE : post_size;
				if (pSvr->m_nLocalANSINetUTF8 == 0)
				{
					memcpy(buf, evbuffer_pullup(req->input_buffer, -1), copy_len);
					buf[post_size] = '\0';
				}
				else
				{
					memset(buf,0,sizeof(buf));
					UTF8ToGB2312((char*)evbuffer_pullup(req->input_buffer, -1), copy_len,buf,sizeof(buf));
				}
			}
			strData = pSvr->OnRespondPOST(req, uri, path, query, buf, post_size);
		}break;
	}
	if (strData.size() < 1)
	{
		evhttp_send_reply(req, HTTP_NOTFOUND, "", 0);
		return;
	}
	//回响应
	struct evbuffer *retbuff = NULL;
	retbuff = evbuffer_new();
	if (retbuff == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"retbuff is null.");
		evhttp_send_reply(req, HTTP_NOTFOUND, "", retbuff);
		return;
	}
	evbuffer_add_printf(retbuff, strData.data());
	evhttp_send_reply(req, HTTP_OK, "", retbuff);
	evbuffer_free(retbuff);
}
//处理get请求
void GMRCServerHttp::HandlerMsgGET(struct evhttp_request *req, void *arg)
{
	struct evhttp_uri *	decoded = NULL;
	const char *		path;
	const char *		uri = evhttp_request_get_uri(req);//获取请求uri
	char *				query = NULL;
	char *				query_result = NULL;
	if (uri == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"evhttp_request_get_uri return null");
		return ;
	}
	//解码uri
	decoded = evhttp_uri_parse(uri);
	if (!decoded)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"It's not a good URI. Sending BADREQUEST");
		evhttp_send_error(req, HTTP_BADREQUEST, 0);
		return;
	}
	//获取uri中的path部分
	path = evhttp_uri_get_path(decoded);
	if (path == NULL)
		path = "/";
	//获取uri中的参数部分
	query = (char*)evhttp_uri_get_query(decoded);
	if (query == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"evhttp_uri_get_query return null");
		query = "";
	}
	std::string strData = ((GMRCServerHttp*)arg)->OnRespondGET(req,uri,path,query);
	//回响应
	struct evbuffer *retbuff = NULL;
	retbuff = evbuffer_new();
	if (retbuff == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"retbuff is null.");
		return;
	}
	evbuffer_add_printf(retbuff, strData.data());
	evhttp_send_reply(req, HTTP_OK, "Client", retbuff);
	evbuffer_free(retbuff);
}

//处理post请求
void GMRCServerHttp::HandlerMsgPOST(struct evhttp_request *req, void *arg)
{
	if (req == NULL || arg == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"input param req or arg is null.");
		return;
	}
	//获取请求数据，一般是json格式的数据
	size_t post_size = 0;
	char buf[EAOB_POST_BUFF_SIZE] = { 0 };
	post_size = evbuffer_get_length(req->input_buffer);//获取数据长度
	m_oLog.OnLogText(__FUNCTION__, (char*)"post data len:%d", post_size);
	if (post_size <= 0)
		m_oLog.OnLogText(__FUNCTION__, (char*)"post msg is empty!\n");
	else
	{
		size_t copy_len = post_size > EAOB_POST_BUFF_SIZE ? EAOB_POST_BUFF_SIZE : post_size;
		memcpy(buf, evbuffer_pullup(req->input_buffer, -1), copy_len);
		buf[post_size] = '\0';
	}
	struct evhttp_uri *decoded = NULL;
	char *query = NULL;
	char *query_result = NULL;
	const char *path;
	const char *uri = evhttp_request_get_uri(req);//获取请求uri
	if (uri == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"evhttp_request_get_uri return null");
		return;
	}
	//解码uri
	decoded = evhttp_uri_parse(uri);
	if (!decoded)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"It's not a good URI. Sending BADREQUEST");
		evhttp_send_error(req, HTTP_BADREQUEST, 0);
		return;
	}
	//获取uri中的path部分
	path = evhttp_uri_get_path(decoded);
	if (path == NULL)
		path = "/";
	//获取uri中的参数部分
	query = (char*)evhttp_uri_get_query(decoded);
	if (query == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"evhttp_uri_get_query return null");
		query = "";
	}
	std::string	strRespond = ((GMRCServerHttp*)arg)->OnRespondPOST(req,uri, path,query,buf, post_size);
	//回响应
	struct evbuffer *retbuff = NULL;
	retbuff = evbuffer_new();
	if (retbuff == NULL)
	{
		m_oLog.OnLogText(__FUNCTION__, (char*)"retbuff is null.");
		return;
	}
	evbuffer_add_printf(retbuff, strRespond.data());
	evhttp_send_reply(req, HTTP_OK, "Client", retbuff);
	evbuffer_free(retbuff);
}
int GMRCServerHttp::OnHttpBoundaryData2File(char* strBasePath, char* strOutFileName, size_t nOutFileNameSize, const char *sBoundary, const char* sData, size_t nDataLength)
{
	const char*			sHead;
	const char*			sTail;
	char				strInfo[400], strName[400], strFileName[400];
	FILE*				fp;
	//==========================================================================================================================
	//https://blog.csdn.net/lt_xiaodou/article/details/126759770
	//--${Boundary}CRLF作为分界符
	//Content-Disposition: form-data; name = "y"
	//Content-type: text/plain; charset = ascii
	//多个Boundary解析没有实现
	if (strBasePath == NULL || strOutFileName == NULL || sBoundary == NULL || sData == NULL || nDataLength < 1)
		return -1;
	//==========================================================================================================================
	if (strOutFileName[0] == 0)
	{
		memset(strInfo, 0, sizeof(strInfo));
		if (ODHttpParameterValue((const char*)sData, (const char*)"filename", strInfo, sizeof(strInfo)) > 0)
		{
#ifdef _WINDOWS
			snprintf(strOutFileName, nOutFileNameSize, "%s\\%s", strBasePath, strInfo);
#else
			snprintf(strOutFileName, nOutFileNameSize, "%s/%s", strBasePath, strInfo);
#endif
		}
		else
		{
#ifdef _WINDOWS
			SYSTEMTIME ost;
			GetLocalTime(&ost);
			snprintf(strOutFileName, nOutFileNameSize, "%s\\eao_http_%04d%02d%02d%02d%02d%02d%06d.tmp", strBasePath, ost.wYear, ost.wMonth, ost.wDay, ost.wHour, ost.wMinute, ost.wSecond, ::GetTickCount());
#else
			snprintf(strOutFileName, nOutFileNameSize, "%s/eao_http_%s.tmp", strBasePath, GMRCSystemLog::GetCurrentDataTime(false));
#endif
		}
	}
	//==========================================================================================================================
	sHead = strstr(sData, sBoundary);
	if (sHead == NULL)
		return -2;
	sHead += strlen(sBoundary);
	sHead = strstr(sHead, "\r\n\r\n");
	if (sHead == NULL)
		return  -3;
	sHead += 4;
	memset(strInfo, 0, sizeof(strInfo));
	snprintf(strInfo, sizeof(strInfo), "\r\n--%s--\r\n", sBoundary);
	sTail = strstr(sHead, sBoundary);
	if (sTail == NULL)
	{
		if (memcmp(&sData[nDataLength - strlen(strInfo)], strInfo, strlen(strInfo)) == 0)
			sTail = &sData[nDataLength - strlen(strInfo)];
		else
			return -4;
	}
	//==========================================================================================================================
	fp = fopen(strOutFileName, "wb");
	if (fp == NULL)return -5;
	fwrite(sHead, 1, sTail - sHead, fp);
	fclose(fp);
	//==========================================================================================================================
	return 1;
}
//查内存中目标数据位置
unsigned char* GMRCServerHttp::ODFindBinaryData(unsigned char* sData, size_t nDataSize, unsigned char* sUserData, size_t nUserDataSize)
{
	size_t m, n, iStart;

	if (sData == NULL || nDataSize <= 0 || sUserData == NULL || nUserDataSize <= 0 || nUserDataSize > nDataSize)
		return NULL;
	for (m = 0; m < nDataSize; m++)
	{
		iStart = 0;
		for (n = 0; n < nUserDataSize; n++)
		{
			if (sUserData[n] != sData[m + n])
				break;
			iStart++;
		}
		if (iStart >= nUserDataSize)//找到匹配点了
			return &sData[m - iStart];
	}
	return NULL;
}
int GMRCServerHttp::ODHttpParameterValue(const char* sData, const char* sKey, char* sValue, size_t nValueSize)
{
	const char* sHead;
	const char* sTail;
	size_t		m, n, nLength = 0;

	if (sData == NULL || sKey == NULL || sValue == NULL || nValueSize < 1)
		return -1;
	sHead = strstr(sData, sKey);
	if (sHead == NULL)
		return 0;
	sHead += strlen(sKey);
	sHead++;//"="
	sTail = strstr(sHead, "\r\n");
	if (sTail != NULL)
		nLength = sTail - sHead;
	else
		nLength = strlen(sHead);
	if (nLength <= 0)
		return 0;
	if (nLength >= nValueSize)
		nLength = nValueSize - 1;
	m = 0;
	for (n = 0; n < nLength; n++)
	{
		if (sHead[n] == '"')continue;
		sValue[m] = sHead[n]; m++;
	}
	return m;
}
void GMRCServerHttp::HandlerFileUpload(struct evhttp_request *req, void *arg)
{
	if (arg != NULL)
		((GMRCServerHttp*)arg)->on_http_upload(req);
}
std::string	GMRCServerHttp::OnRespondPOST(struct evhttp_request *req, const char *uri, const char *path, const char *query, char* strData, int ndatasize)
{
	if (m_fnHttpPostProc)
	{
		std::string strReply;
		(m_fnHttpPostProc)(m_pHttpFileProcSender,strReply,uri, path,query, strData, ndatasize);
		return strReply;
	}
	m_oLog.OnLogText(__FUNCTION__, (char*)"URI:%s", uri);
	m_oLog.OnLogText(__FUNCTION__, (char*)"PATH:%s", path);
	m_oLog.OnLogText(__FUNCTION__, (char*)"Query:%s", query);
	m_oLog.OnLogText(__FUNCTION__, (char*)"strData:%s", strData);
	return "OK";//OnRespondPOST->
}
std::string	GMRCServerHttp::OnRespondGET(struct evhttp_request *req, const char *uri, const char *path, const char *query)
{
	if (m_fnHttpGetProc)
	{
		std::string strReply;
		(m_fnHttpGetProc)(m_pHttpFileProcSender,strReply, uri, path, query);
		return strReply;
	}
	m_oLog.OnLogText(__FUNCTION__, (char*)"URI:%s", uri);
	m_oLog.OnLogText(__FUNCTION__, (char*)"PATH:%s", path);
	m_oLog.OnLogText(__FUNCTION__, (char*)"Query:%s", query);
	return "OK";//OnRespondGET->
}
int	GMRCServerHttp::OnRequestGET(struct evhttp_request *req, std::string& strReply,const char *uri, const char *path, const char *query)
{
	//$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
	std::string filepath = WEBROOT;
	char		buf[4096];

	if (strcmp(path, "/") == 0)
		filepath += DEFAULT_INDEX;
	else
		filepath += path;
	FILE* fp = fopen(filepath.c_str(), "rb");
	if (fp == NULL)
	{
		evhttp_send_reply(req, HTTP_NOTFOUND, "", 0);
		return 0;
	}
	//状态行 消息报头 响应正文
	evbuffer* outbuf = evhttp_request_get_output_buffer(req);
	for (; ;)
	{
		int len = fread(buf, 1, sizeof(buf), fp);
		if (len <= 0) break;
			evbuffer_add(outbuf, buf, len);
	}
	fclose(fp);
	evhttp_send_reply(req, HTTP_OK, "", outbuf);
	return 0;
}