#ifndef __EAOSOFT_JETLEEX_LIBEVENT_HTTPSERVER_20230203_130678_HXX__
#define __EAOSOFT_JETLEEX_LIBEVENT_HTTPSERVER_20230203_130678_HXX__
#pragma once
#ifdef _WINDOWS
#include <vector>
#else
#include <unistd.h>
#endif // _WINDOWS

#include <event2/event.h>
#include <event2/bufferevent.h>
#include <event2/buffer.h>
#include <event2/http.h>
#include <event2/http_struct.h>
#include <event2/keyvalq_struct.h>
#include <event2/bufferevent_compat.h>
#include <event2/http_compat.h>
#include <event2/util.h>
#include <event2/listener.h>

#include "gbase_stocker.h"
//**************************************************************************************************************************************************
//**************************************************************************************************************************************************
#include "gbase_ini.h"
#include "gbase_log.h"
//**************************************************************************************************************************************************
typedef void(*eao_cb_http_file_proc)(std::string strimage, std::string& strOutText, void*);
typedef void(*eao_cb_http_post_proc)(void*,std::string& strOutText,const char *uri, const char *path, const char *query, char *data, int ndatasize);
typedef void(*eao_cb_http_get_proc)(void*,std::string& strOutText, const char *uri, const char *path, const char *query);
#define EAOB_POST_BUFF_SIZE			32768//32*1024
//**************************************************************************************************************************************************
class GMRCServerHttp : public GMRCStocker
{

public:
	GMRCServerHttp();
	~GMRCServerHttp();
public:
	int								OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* ºÁÃë */);
	void  							OnUninitialize();
	virtual int						DevInit(GBaseIni& oCfg);
	virtual int						DevStart();
	virtual void					DevStop();
public:
	void							SetProcCallback(eao_cb_http_file_proc fa, eao_cb_http_get_proc fb, eao_cb_http_post_proc fc, void* pSender) { m_fnHttpFileProc = fa; m_fnHttpGetProc=fb; m_fnHttpPostProc = fc; m_pHttpFileProcSender = pSender; };
protected:
	virtual int 					OnProcesserCenter();
	virtual int						StartHTTPServer();
public:
	static void						HandlerMsgPOST(struct evhttp_request *req, void *arg);
	static void						HandlerMsgGET(struct evhttp_request *req, void *arg);
	static void 					HandlerFileUpload(struct evhttp_request *req, void *arg);
	static void						HandlerHttpRequest(struct evhttp_request *req, void *arg);
private:
	void							get_post_message(char *buf, struct evhttp_request *req);
	char*							find_http_header(struct evhttp_request *req, struct evkeyvalq *params, const char *query_char);
public:
	virtual int						OnRequestGET(struct evhttp_request *req, std::string& strReply, const char *uri, const char *path, const char *query);
	virtual std::string				OnRespondGET(struct evhttp_request *req, const char *uri, const char *path, const char *query);
	virtual std::string				OnRespondPOST(struct evhttp_request *req, const char *uri, const char *path, const char *query,char *data,int ndatasize);
private:
	struct evhttp *					m_pHttpServer;
public:
	std::string						m_strSvrAddr;
	std::string						m_strSvrPort;
	std::string						m_strBasePath;
	int								m_nLocalANSINetUTF8;
public:
	void 							on_http_upload(struct evhttp_request *req);
	static int 						ODHttpParameterValue(const char* sData, const char* sKey, char* sValue, size_t nValueSize);
	static int 						OnHttpBoundaryData2File(char* strBasePath, char* strOutFileName, size_t nOutFileNameSize, const char *sBoundary, const char* sData, size_t nDataLength);
	static unsigned char* 			ODFindBinaryData(unsigned char* sData, size_t nDataSize, unsigned char* sUserData, size_t nUserDataSize);
private:
	eao_cb_http_file_proc			m_fnHttpFileProc;
	eao_cb_http_post_proc			m_fnHttpPostProc;
	eao_cb_http_get_proc			m_fnHttpGetProc;
	void*							m_pHttpFileProcSender;
};
/*



	#include "gbase_svr_evhttp.h"
	GMRCServerHttp*	m_pHttpSvr;
	std::thread*    m_tHttpSvr;


	m_pHttpSvr = new GMRCServerHttp();
	m_pHttpSvr->OnInitialize("eaosoft_http_server","",1000);
	m_pHttpSvr->DevInit("0.0.0.0", "8081");
	m_pHttpSvr->DevStart();
	m_tHttpSvr = new std::thread(&GMRCServerHttp::OnRun, m_pHttpSvr);




*/
#endif // !__EAOSOFT_JETLEEX_LIBEVENT_HTTPSERVER_20230203_130678_HXX__

