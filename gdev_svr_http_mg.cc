#include "stdafx.h"
#include "gdev_svr_http_mg.h"
//-------------------------------------------------------------------------------------------------------
#define CONFIG_FILE				"config.json"
#define MAX_DEVICE_NAME			40
#define MAX_EVENTS_NO			400
#define MAX_EVENT_TEXT_SIZE		10
#define EVENTS_PER_PAGE			20

//E:\products\iParallelSeas
/*
	m_pMHttpSvr = new GMDevHttpServer();
	m_pMHttpSvr->OnInitialize("","",50);
	m_pMHttpSvr->DevInit(oUserConfig);
	m_pMHttpSvr->DevStart();
	m_pMHttpSvr->m_pThreadHandle = new std::thread(&GMDevHttpServer::OnRun, m_pMHttpSvr);
	m_pMHttpSvr->DevReady();


*/
//-------------------------------------------------------------------------------------------------------
GMDevHttpServer::GMDevHttpServer()
{
	m_pListenConn = NULL;
	mg_mgr_init(&m_mgr);
}
GMDevHttpServer::~GMDevHttpServer()
{
	OnUninitialize();
	mg_mgr_free(&m_mgr);
}
int	GMDevHttpServer::OnInitialize(char* sCaption, char* sDevGUID, int nScoutTime/* 毫秒 */)
{
	srand((unsigned)time(NULL));
	return GMRCStocker::OnInitialize(sCaption, sDevGUID, nScoutTime);
}
void  GMDevHttpServer::OnUninitialize()
{
	DevStop();
}
int	GMDevHttpServer::DevInit(GBaseIni& oUserConfig, const char* sAppName)
{
	memset(m_strHttpJsonHeader, 0, sizeof(m_strHttpJsonHeader));
	oUserConfig.iniGetString(sAppName,"JsonHeader", m_strHttpJsonHeader,sizeof(m_strHttpJsonHeader),"Content-Type: application/json\r\nCache-Control: no-cache\r\n");
	if (m_strHttpJsonHeader[0] == 0)
		strcpy(m_strHttpJsonHeader,"Content-Type: application/json\r\nCache-Control: no-cache\r\n");
	
	memset(m_strListenURL, 0, sizeof(m_strListenURL));
	oUserConfig.iniGetString(sAppName,"ListenURL", m_strListenURL,sizeof(m_strListenURL),"http://0.0.0.0:9090");
	if (m_strListenURL[0] == 0)
		strcpy(m_strListenURL,"http://0.0.0.0:9090");
	memset(m_strWEBRootFile, 0, sizeof(m_strWEBRootFile));
	oUserConfig.iniGetString(sAppName,"RootFile", m_strWEBRootFile,sizeof(m_strWEBRootFile),"/index.html");
	memset(m_strWEBRootDir, 0, sizeof(m_strWEBRootDir));
	oUserConfig.iniGetString(sAppName,"RootDir", m_strWEBRootDir,sizeof(m_strWEBRootDir),"./web_root/");
	if (m_strWEBRootDir[0] == 0)
		strcpy(m_strWEBRootDir,"./web_root/");

	m_oLog.OnLogText(__FUNCTION__, "Starting config server on %s,root:%s.", m_strListenURL, m_strWEBRootDir);
	return 1;
}
int	GMDevHttpServer::DevStart()
{
	m_pListenConn = mg_http_listen(&m_mgr, m_strListenURL, GMDevHttpServer::EAOSoftCBHttpHandler,this);
	return GMRCStocker::DevStart();
}
void GMDevHttpServer::DevStop()
{
	GMRCStocker::DevStop();
}
int GMDevHttpServer::OnProcesserCenter()
{
	if (CheckFinish())
		return 0;
	mg_mgr_poll(&m_mgr, 40);
	return 1;
}

// 接收固件上传并执行脚本
static void handle_upload(struct mg_http_message *hm, struct mg_connection *c) 
{
	char zip_path[256] = "firmware.zip";
	FILE *fp = fopen(zip_path, "wb");
	if (fp) {
		fwrite(hm->body.buf, 1, hm->body.len, fp);
		fclose(fp);
		system("chmod +x update.sh && ./update.sh firmware.zip");  // 执行更新脚本
		mg_http_reply(c, 200, "", "Firmware uploaded and update started\n");
	}
	else {
		mg_http_reply(c, 500, "", "Upload failed\n");
	}
}
// 读取配置文件内容
static void serve_config(struct mg_connection *c) 
{
	FILE *fp = fopen(CONFIG_FILE, "r");
	if (fp) {
		fseek(fp, 0, SEEK_END);
		long len = ftell(fp);
		rewind(fp);
		char *data = (char*)malloc(len + 1);
		fread(data, 1, len, fp);
		data[len] = 0;
		fclose(fp);
		mg_http_reply(c, 200, "Content-Type: application/json\r\n", "%s", data);
		free(data);
	}
	else {
		mg_http_reply(c, 500, "", "Failed to read config\n");
	}
}
// 写入配置文件内容
static void write_config(struct mg_http_message *hm, struct mg_connection *c) {
	FILE *fp = fopen(CONFIG_FILE, "w");
	if (fp) {
		fwrite(hm->body.buf, 1, hm->body.len, fp);
		fclose(fp);
		mg_http_reply(c, 200, "", "Config updated\n");
	}
	else {
		mg_http_reply(c, 500, "", "Failed to write config\n");
	}
}

void GMDevHttpServer::CBListenEventHandler(struct mg_connection * c, int ev, void *ev_data)
{
	struct mg_http_message *hm = (struct mg_http_message *) ev_data;
	char sInfo[200];
	if (hm != NULL)
	{
		snprintf(sInfo, sizeof(sInfo), "\r\nev:%d,uri:%s", ev, hm->uri); OutputDebugStringA(sInfo);
	}
	if (ev == MG_EV_CONNECT) 
	{
		snprintf(sInfo, sizeof(sInfo),"%s/%s", m_strWEBRootDir, m_strWEBRootFile);
		struct mg_str host = mg_url_host(sInfo);
		// Send request
		mg_printf(c,
			"GET %s HTTP/1.0\r\n"
			"Host: %.*s\r\n"
			"\r\n",
			mg_url_uri(sInfo), (int)host.len, host.buf);
	}
	if (ev == MG_EV_HTTP_MSG) 
	{
		if (mg_match(hm->uri, mg_str("/index.html"),NULL)) 
		{
			//serve_config(c);
		}
		else if (mg_match(hm->uri, mg_str("/api/hello"), NULL)) {              // REST API call?
			mg_http_reply(c, 200, "", "{%m:%d}\n", MG_ESC("status"), 1);    // Yes. Respond JSON
		}
		else if (mg_match(hm->uri, mg_str("/api/sum"), NULL)) {
			double num1 = 0.0, num2 = 0.0;
			mg_json_get_num(hm->body, "$[0]", &num1);  // Extract first number
			mg_json_get_num(hm->body, "$[1]", &num2);  // Extract second number
			mg_http_reply(c, 200, "Content-Type: application/json\r\n",
				"{%m:%g}\n", MG_ESC("result"), num1 + num2);
		}
		//else if (mg_match(hm->uri, mg_str("/login"), NULL))
		/*
		else if (_stricmp(hm->uri.buf, "/api/set_config")) 
		{
			//write_config(hm, c);
		}
		else if (_stricmp(hm->uri.buf, "/api/reboot")) 
		{
			mg_http_reply(c, 200, "", "Rebooting...\n");
			system("reboot");
		}
		else if (_stricmp(hm->uri.buf, "/api/upload_firmware")) {
			handle_upload(hm, c);
		}
		*/
		else 
		{
			// Serve web root directory
			struct mg_http_serve_opts opts = { 0 };
			opts.root_dir = m_strWEBRootDir;
			//opts.ssi_pattern = s_ssi_pattern;
			mg_http_serve_dir(c, hm, &opts);
		}
	}
}


int GMDevHttpServer::ui_event_next(int no, struct ui_event *e)
{
	if (no < 0 || no >= MAX_EVENTS_NO) return 0;

	srand((unsigned)no);
	e->type = (uint8_t)rand() % 4;
	e->prio = (uint8_t)rand() % 3;
	e->timestamp =
		(unsigned long)((int64_t)mg_now() - 86400 * 1000 /* one day back */ +
			no * 300 * 1000 /* 5 mins between alerts */ +
			1000 * (rand() % 300) /* randomize event time */) /
		1000UL;

	mg_snprintf(e->text, MAX_EVENT_TEXT_SIZE, "event#%d", no);
	return no + 1;
}

static void timer_sntp_fn(void *param) {  // SNTP timer function. Sync up time
	mg_sntp_connect((mg_mgr*)param, "udp://time.google.com:123", NULL, NULL);
}

// Parse HTTP requests, return authenticated user or NULL
SHttpUser *GMDevHttpServer::authenticate(struct mg_http_message *hm)
{
	// In production, make passwords strong and tokens randomly generated
	// In this example, user list is kept in RAM. In production, it can
	// be backed by file, database, or some other method.
	static SHttpUser users[] = {
		{"admin", "admin", "admin_token"},
		{"user1", "user1", "user1_token"},
		{"user2", "user2", "user2_token"},
		{NULL, NULL, NULL},
	};
	char user[64], pass[64];
	SHttpUser *u, *result = NULL;
	mg_http_creds(hm, user, sizeof(user), pass, sizeof(pass));
	MG_VERBOSE(("user [%s] pass [%s]", user, pass));

	if (user[0] != '\0' && pass[0] != '\0') {
		// Both user and password is set, search by user/password
		for (u = users; result == NULL && u->name != NULL; u++)
			if (strcmp(user, u->name) == 0 && strcmp(pass, u->pass) == 0) result = u;
	}
	else if (user[0] == '\0') {
		// Only password is set, search by token
		for (u = users; result == NULL && u->name != NULL; u++)
			if (strcmp(pass, u->access_token) == 0) result = u;
	}
	return result;
}

void GMDevHttpServer::handle_login(struct mg_connection *c, SHttpUser *u)
{
	char cookie[256];
	const char *cookie_name = c->is_tls ? "secure_access_token" : "access_token";
	mg_snprintf(cookie, sizeof(cookie),
		"Set-Cookie: %s=%s; Path=/; "
		"%sHttpOnly; SameSite=Lax; Max-Age=%d\r\n",
		cookie_name, u->access_token,
		c->is_tls ? "Secure; " : "", 3600 * 24);
	mg_http_reply(c, 200, cookie, "{%m:%m}", MG_ESC("user"), MG_ESC(u->name));
}

void GMDevHttpServer::handle_logout(struct mg_connection *c)
{
	char cookie[256];
	const char *cookie_name = c->is_tls ? "secure_access_token" : "access_token";
	mg_snprintf(cookie, sizeof(cookie),
		"Set-Cookie: %s=; Path=/; "
		"Expires=Thu, 01 Jan 1970 00:00:00 UTC; "
		"%sHttpOnly; Max-Age=0; \r\n", cookie_name,
		c->is_tls ? "Secure; " : "");
	mg_http_reply(c, 200, cookie, "true\n");
}

void GMDevHttpServer::handle_debug(struct mg_connection *c, struct mg_http_message *hm) 
{
	int level = mg_json_get_long(hm->body, "$.level", MG_LL_DEBUG);
	mg_log_set(level);
	mg_http_reply(c, 200, "", "Debug level set to %d\n", level);
}

size_t GMDevHttpServer::print_int_arr(void(*out)(char, void *), void *ptr, va_list *ap)
{
	size_t i, len = 0, num = va_arg(*ap, size_t);  // Number of items in the array
	int *arr = va_arg(*ap, int *);              // Array ptr
	for (i = 0; i < num; i++) {
		len += mg_xprintf(out, ptr, "%s%d", i == 0 ? "" : ",", arr[i]);
	}
	return len;
}

void GMDevHttpServer::handle_stats_get(struct mg_connection *c) 
{
	int points[] = { 21, 22, 22, 19, 18, 20, 23, 23, 22, 22, 22, 23, 22 };
	mg_http_reply(c, 200, m_strHttpJsonHeader, "{%m:%d,%m:%d,%m:[%M]}\n",
		MG_ESC("temperature"), 21,  //
		MG_ESC("humidity"), 67,     //
		MG_ESC("points"), print_int_arr,
		sizeof(points) / sizeof(points[0]), points);
}

size_t GMDevHttpServer::print_events(void(*out)(char, void *), void *ptr, va_list *ap) 
{
	size_t len = 0;
	struct ui_event ev;
	int pageno = va_arg(*ap, int);
	int no = (pageno - 1) * EVENTS_PER_PAGE;
	int end = no + EVENTS_PER_PAGE;

	while ((no = ui_event_next(no, &ev)) != 0 && no <= end) 
	{
		len += mg_xprintf(out, ptr, "%s{%m:%lu,%m:%d,%m:%d,%m:%m}\n",  //
			len == 0 ? "" : ",",                         //
			MG_ESC("time"), ev.timestamp,                //
			MG_ESC("type"), ev.type,                     //
			MG_ESC("prio"), ev.prio,                     //
			MG_ESC("text"), MG_ESC(ev.text));
	}

	return len;
}

void GMDevHttpServer::handle_events_get(struct mg_connection *c,struct mg_http_message *hm)
{
	int pageno = mg_json_get_long(hm->body, "$.page", 1);
	mg_http_reply(c, 200, m_strHttpJsonHeader, "{%m:[%M], %m:%d}\n", MG_ESC("arr"),
		print_events, pageno, MG_ESC("totalCount"), MAX_EVENTS_NO);
}

void GMDevHttpServer::handle_settings_set(struct mg_connection *c, struct mg_str body)
{
	struct settings settings;
	char *s = mg_json_get_str(body, "$.device_name");
	bool ok = true;
	memset(&settings, 0, sizeof(settings));
	mg_json_get_bool(body, "$.log_enabled", &settings.log_enabled);
	settings.log_level = mg_json_get_long(body, "$.log_level", 0);
	settings.brightness = mg_json_get_long(body, "$.brightness", 0);
	if (s && strlen(s) < MAX_DEVICE_NAME) 
	{
		free(settings.device_name);
		settings.device_name = s;
	}
	else {
		free(s);
	}
	m_s_settings = settings; // Save to the device flash
	mg_http_reply(c, 200, m_strHttpJsonHeader,
		"{%m:%s,%m:%m}",                          //
		MG_ESC("status"), ok ? "true" : "false",  //
		MG_ESC("message"), MG_ESC(ok ? "Success" : "Failed"));
}
void GMDevHttpServer::handle_device_reset(struct mg_connection *c, struct mg_http_message *hm)
{
	mg_http_reply(c, 200, m_strHttpJsonHeader, "true\n");
}
void GMDevHttpServer::handle_settings_get(struct mg_connection *c)
{
	mg_http_reply(c, 200, m_strHttpJsonHeader, "{%m:%s,%m:%hhu,%m:%hhu,%m:%m}\n",  //
		MG_ESC("log_enabled"),
		m_s_settings.log_enabled ? "true" : "false",    //
		MG_ESC("log_level"), m_s_settings.log_level,    //
		MG_ESC("brightness"), m_s_settings.brightness,  //
		MG_ESC("device_name"), MG_ESC(m_s_settings.device_name));
}

void GMDevHttpServer::handle_firmware_upload(struct mg_connection *c,struct mg_http_message *hm)
{
	char name[64], offset[20], total[20];

	struct mg_str data = hm->body;
	long ofs = -1, tot = -1;
	name[0] = offset[0] = '\0';
	mg_http_get_var(&hm->query, "name", name, sizeof(name));
	mg_http_get_var(&hm->query, "offset", offset, sizeof(offset));
	mg_http_get_var(&hm->query, "total", total, sizeof(total));
	MG_INFO(("File %s, offset %s, len %lu", name, offset, data.len));

	snprintf(m_strErrorText, sizeof(m_strErrorText), "\r\nFile %s, offset %s, len %lu,total %lu,recv.len:%d\r\n", name, offset, data.len, total,c->recv.len); OutputDebugStringA(m_strErrorText);
	FILE* fp = fopen(name,"ab");
	if (fp != NULL)
	{
		mg_iobuf_del(&c->recv, 0, hm->head.len);  // Delete HTTP headers
		fwrite(c->recv.buf, c->recv.len, 1, fp);
		fclose(fp);
	}

	if ((ofs = mg_json_get_long(mg_str(offset), "$", -1)) < 0 ||
		(tot = mg_json_get_long(mg_str(total), "$", -1)) < 0) {
		mg_http_reply(c, 500, "", "offset and total not set\n");
	}
	else if (ofs == 0 && mg_ota_begin((size_t)tot) == false) {
		mg_http_reply(c, 500, "", "mg_ota_begin(%ld) failed\n", tot);
	}
	else if (data.len > 0 && mg_ota_write(data.buf, data.len) == false) {
		mg_http_reply(c, 500, "", "mg_ota_write(%lu) @%ld failed\n", data.len, ofs);
		mg_ota_end();
	}
	else if (data.len == 0 && mg_ota_end() == false) {
		mg_http_reply(c, 500, "", "mg_ota_end() failed\n", tot);
	}
	else {
		mg_http_reply(c, 200, m_strHttpJsonHeader, "true\n");
	}
}
/*
struct upload_state {
	size_t expected;  // POST data length, bytes
	size_t received;  // Already received bytes
	void *fp;         // Opened uploaded file
};
#define UPLOAD_DIR "./web_root/tmp"
static void handle_uploads(struct mg_connection *c, int ev, void *ev_data) 
{
	struct upload_state *us = (struct upload_state *) c->data;
	struct mg_fs *fs = &mg_fs_posix;

	// Catch /upload requests early, without buffering whole body
	// When we receive MG_EV_HTTP_HDRS event, that means we've received all
	// HTTP headers but not necessarily full HTTP body
	if (ev == MG_EV_HTTP_HDRS) 
	{
		struct mg_http_message *hm = (struct mg_http_message *) ev_data;
		if (mg_match(hm->uri, mg_str("/api/firmware/upload"), NULL)) 
		{
			char path[MG_PATH_MAX];
			mg_snprintf(path, sizeof(path), "%s/%.*s", UPLOAD_DIR, hm->uri.len - 8,
				hm->uri.buf + 8);
			us->expected = hm->body.len;  // Store number of bytes we expect
			mg_iobuf_del(&c->recv, 0, hm->head.len);  // Delete HTTP headers
			c->pfn = NULL;  // Silence HTTP protocol handler, we'll use MG_EV_READ
			if (mg_path_is_sane(mg_str(path))) 
			{
				fs->rm(path);                        // Delete file if it exists
				us->fp = fs->op(path, MG_FS_WRITE);  // Open file for writing
			}
		}
	}

	// Catch uploaded file data for both MG_EV_READ and MG_EV_HTTP_HDRS
	if (us->expected > 0 && c->recv.len > 0) {
		us->received += c->recv.len;
		if (us->fp) fs->wr(us->fp, c->recv.buf, c->recv.len);  // Write to file
		c->recv.len = 0;  // Delete received data
		if (us->received >= us->expected) {
			// Uploaded everything. Send response back
			MG_INFO(("Uploaded %lu bytes", us->received));
			mg_http_reply(c, 200, NULL, "%lu ok\n", us->received);
			if (us->fp) fs->cl(us->fp);  // Close file
			memset(us, 0, sizeof(*us));  // Cleanup upload state
			c->is_draining = 1;          // Close connection when response gets sent
		}
	}
}
*/
// HTTP request handler function
void GMDevHttpServer::CBHttpHandler(struct mg_connection *c, int ev, void *ev_data)
{
	if (ev == MG_EV_ACCEPT) 
	{
		/*
		if (c->fn_data != NULL) {  // TLS listener!
			struct mg_tls_opts opts = { 0 };
			opts.cert = mg_unpacked("/certs/server_cert.pem");
			opts.key = mg_unpacked("/certs/server_key.pem");
			mg_tls_init(c, &opts);
		}
		*/
	}
	else if (ev == MG_EV_HTTP_MSG) 
	{
		struct mg_http_message *hm = (struct mg_http_message *) ev_data;
		SHttpUser *u = authenticate(hm);
		
		//OutputDebugStringA("\r\n"); OutputDebugStringA(hm->uri.buf);

		if (mg_match(hm->uri, mg_str("/api/#"), NULL) && u == NULL) 
		{
			mg_http_reply(c, 403, "", "Not Authorised\n");
		}
		else if (mg_match(hm->uri, mg_str("/api/login"), NULL)) {
			handle_login(c, u);
		}
		else if (mg_match(hm->uri, mg_str("/api/logout"), NULL)) {
			handle_logout(c);
		}
		else if (mg_match(hm->uri, mg_str("/api/debug"), NULL)) {
			handle_debug(c, hm);
		}
		else if (mg_match(hm->uri, mg_str("/api/stats/get"), NULL)) {
			handle_stats_get(c);
		}
		else if (mg_match(hm->uri, mg_str("/api/events/get"), NULL)) {
			handle_events_get(c, hm);
		}
		else if (mg_match(hm->uri, mg_str("/api/settings/get"), NULL)) {
			handle_settings_get(c);
		}
		else if (mg_match(hm->uri, mg_str("/api/settings/set"), NULL)) {
			handle_settings_set(c, hm->body);
		}
		else if (mg_match(hm->uri, mg_str("/api/firmware/upload"), NULL)) {
			handle_firmware_upload(c, hm);
		}
		else if (mg_match(hm->uri, mg_str("/api/device/reset"), NULL)) {
			handle_device_reset(c, hm);
		}

		else {
			struct mg_http_serve_opts opts;
			memset(&opts, 0, sizeof(opts));
			#if MG_ARCH == MG_ARCH_UNIX || MG_ARCH == MG_ARCH_WIN32
			opts.root_dir = m_strWEBRootDir;// "./web_root";  // On workstations, use filesystem
			#else
			opts.root_dir = "/web_root";  // On embedded, use packed files
			opts.fs = &mg_fs_packed;
			#endif
			mg_http_serve_dir(c, hm, &opts);
		}
		MG_DEBUG(("%lu %.*s %.*s -> %.*s", c->id, (int)hm->method.len,
			hm->method.buf, (int)hm->uri.len, hm->uri.buf, (int)3,
			&c->send.buf[9]));

		c->is_draining = 1;//发送后立即断开
	}
}



/*update.sh（示例更新脚本）
#!/bin/bash
ZIPFILE="$1"
echo "[UPDATE] Updating from $ZIPFILE ..."
# 模拟解压和更新流程
mkdir -p /tmp/update && unzip -o "$ZIPFILE" -d /tmp/update
echo "[UPDATE] Update completed"

*/

/*config.json（初始配置）
{
  "device_name": "my_device",
  "ip": "192.168.1.100",
  "mode": "auto"
}



*/


/*web/index.html（Web配置界面）

<!DOCTYPE html>
<html>
<head><title>Config Server</title></head>
<body>
  <h1>设备配置</h1>
  <div>
	<textarea id="config" rows="10" cols="50"></textarea><br>
	<button onclick="save()">保存配置</button>
	<button onclick="reboot()">重启设备</button>
  </div>
  <hr>
  <div>
	<input type="file" id="fw">
	<button onclick="upload()">上传固件</button>
  </div>
  <script>
	fetch('/api/get_config')
	  .then(res => res.text())
	  .then(text => document.getElementById('config').value = text);

	function save() {
	  fetch('/api/set_config', {
		method: 'POST',
		body: document.getElementById('config').value
	  }).then(res => alert("配置已保存"));
	}

	function reboot() {
	  fetch('/api/reboot').then(() => alert("设备即将重启"));
	}

	function upload() {
	  let file = document.getElementById('fw').files[0];
	  if (!file) return alert("请选择固件文件");
	  let reader = new FileReader();
	  reader.onload = () => {
		fetch('/api/upload_firmware', {
		  method: 'POST',
		  body: reader.result
		}).then(() => alert("上传成功，开始更新"));
	  };
	  reader.readAsArrayBuffer(file);
	}
  </script>
</body>
</html>

*/