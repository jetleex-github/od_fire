#ifndef __EAOSOFT_JETLEEX_HTTP_SERVER_FROM_MONGMOOSE_20250509_102178_HXX__
#define __EAOSOFT_JETLEEX_HTTP_SERVER_FROM_MONGMOOSE_20250509_102178_HXX__
#pragma once
#include "gbase_stocker.h"
#include "gbase_object_store.h"
#include "gbase_json_object.h"
#include "gbase_ini.h"
#include <map>
#include <iostream>
//----------------------------------------------------------------------------------
//D:\devlibrary\http\mongoose-7.17
//选中 mongoose.c 文件 右键 → 属性 → C / C++ > 高级 > 编译为 → 选择：编译为 C 代码 (/TC)
//右键 → 属性 → C / C++ > 预编译头 > 不采用预编译头
//Unicode 支持	Mongoose 默认使用 UTF-8，注意 MFC 字符集的转换（CStringA / CStringW）
//多线程	推荐在独立线程中运行 Mongoose 事件循环（mg_mgr_poll）

#include "mongoose.h"
//----------------------------------------------------------------------------------
//----------------------------------------------------------------------------------
// Event log entry
typedef struct ui_event
{
	uint8_t type, prio;
	unsigned long timestamp;
	char text[10];
};
// Settings
typedef struct settings
{
	bool log_enabled;
	int log_level;
	long brightness;
	char *device_name;
};
typedef struct _tgaSHttpUser 
{
	const char *name, *pass, *access_token;
}SHttpUser;
//----------------------------------------------------------------------------------
class GMDevHttpServer : public GMRCStocker
{
public:
	GMDevHttpServer();
	~GMDevHttpServer();
public:
	int								OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* 毫秒 */);
	void  							OnUninitialize();
	virtual int						DevInit(GBaseIni& oUserConfig, const char* sAppName = "MSvrHttp");
	virtual int						DevStart();
	virtual void					DevStop();
public:
	void							CBListenEventHandler(struct mg_connection *, int ev, void *ev_data);
	void							CBHttpHandler(struct mg_connection *, int ev, void *ev_data);
protected:
	virtual int 					OnProcesserCenter();
public:
	static void						EAOSoftCBEventHandler(struct mg_connection * c, int ev, void *ev_data)
	{if (c == NULL)return;if (c->fn_data != NULL)((GMDevHttpServer*)c->fn_data)->CBListenEventHandler(c, ev, ev_data);}
	static void						EAOSoftCBHttpHandler(struct mg_connection *c, int ev, void *ev_data)
	{if (c == NULL)return; if (c->fn_data != NULL)((GMDevHttpServer*)c->fn_data)->CBHttpHandler(c, ev, ev_data); }
protected:
	mg_connection*					m_pListenConn;
	mg_mgr							m_mgr;
	char							m_strListenURL[320];
	char							m_strWEBRootDir[320];
	char							m_strWEBRootFile[320];
private:
	char							m_strHttpJsonHeader[320];
	struct settings					m_s_settings = { true, 1, 57, NULL };
private:
	SHttpUser *						authenticate(struct mg_http_message *hm);
	void							handle_login(struct mg_connection *c, SHttpUser *u);
	void							handle_logout(struct mg_connection *c);
	void							handle_debug(struct mg_connection *c, struct mg_http_message *hm);
	void							handle_events_get(struct mg_connection *c, struct mg_http_message *hm);
	void							handle_stats_get(struct mg_connection *c);
	void							handle_settings_set(struct mg_connection *c, struct mg_str body);
	void							handle_settings_get(struct mg_connection *c);
	void							handle_device_reset(struct mg_connection *c,struct mg_http_message *hm);
	void							handle_firmware_upload(struct mg_connection *c, struct mg_http_message *hm);
	static size_t							print_int_arr(void(*out)(char, void *), void *ptr, va_list *ap);
	static size_t							print_events(void(*out)(char, void *), void *ptr, va_list *ap);
	static int								ui_event_next(int no, struct ui_event *e);
};
#endif // !__EAOSOFT_JETLEEX_HTTP_SERVER_FROM_MONGMOOSE_20250509_102178_HXX__

