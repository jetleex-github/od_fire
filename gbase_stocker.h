#ifndef __EAOSOFT_JETLEEX_BASE_USER_INTERFACE_20200627_071978_HXX__
#define __EAOSOFT_JETLEEX_BASE_USER_INTERFACE_20200627_071978_HXX__
#include <thread>
#include <mutex>
#include <condition_variable>
#include "gbase_ini.h"
#ifdef _WINDOWS
	#ifndef _ULONGLONG_
		typedef unsigned __int64 ULONGLONG;
		typedef			 __int64  LONGLONG;
	#endif
#endif
//#include "gmrc_base_def.h"
//#define EAO_ODS_CLOSE				0x0000/* 关闭 */
//#define EAO_ODS_CONNECTING			0x0100/* 启动中 */
//#define EAO_ODS_IDLE				0x0200/* 空闲 */
//#define EAO_ODS_DETECTING			0x0300/* 检测中 */
//#define EAO_ODS_RET_OK				0x0400/* 检测结果OK */
//#define EAO_ODS_RET_NG				0x0500/* 检测结果NG */
//#define EAO_ODS_NOWEIGHT			0x0600/* 检测结果无权者 */
//#define EAO_ODS_NG_TIMEOUT			0x0700/* 检测结果NG超时 */
//#define EAO_ODS_NG_DEVBAD			0x0800/* 设备故障 */

class GMRCStocker
{
public:
	GMRCStocker();
	~GMRCStocker();
public:
	int								OnInitialize(char* sCaption,char* sDevGUID,int nScoutTime/* 毫秒 */);
	void  							OnUninitialize();
	virtual void 					OnRun();
	virtual int						DevInit(std::string strVideoFileName,std::string strVideoPath);
	virtual int						DevInit(GBaseIni& oCfg, const char* sAppName="");
	virtual int						DevStart();
	virtual void					DevReady();
	virtual void					DevStop();
	virtual int						DevIsRunning();
	virtual long					GetODTimeout();
	virtual void					SetODTimeout(long x);
	virtual bool					IsODTimeout();/* 是否执行超时 */
	virtual int						GetScountTime() { return m_nScountTime; };
public:
	virtual void 					RequestFinish();
	virtual bool 					isFinished();
	virtual char*					GetCaption(){return m_strCaption;};
	virtual char*					GetDevGUID(){return m_strDevGUID;};
	virtual char*					GetErrorText(){return m_strErrorText;}
	virtual int 					GetErrorCode() { return m_nLastErrorCode; }
	virtual int						GetObjectDetectRet(){return m_nObjectDetect;}
	void							OnLogText(const char* strTitle, char* strText, ...);
	void							SetErrorText(char* strText, ...);
	virtual bool 					CheckFinish();
	virtual	void					OnWaitFinish(int nWaitTimeout=3000);
	virtual	void					SetDevGUID(char* s);
	virtual	void					SetCaption(char* s);
	virtual	void					SetScountTime(int nTime);
protected:
	virtual int 					OnProcesserCenter();
	virtual void					SetFinish();
protected:
	std::mutex 						m_oMutexFinish;
	char							m_strErrorText[4096];
	char							m_strCaption[200];/* 模块名称	 */
	char							m_strDevGUID[40];/* 设备索引 */
	bool 							m_bFinishRequested;
	bool 							m_bFinished;
	int								m_nScountTime;/* 巡检时间，单位毫秒 */
	int								m_nLastErrorCode;

	double      						m_oTimeStart;
	double      						m_oTimeFinish;
	double								m_oODTimeStart;
	double      						m_oODTimeFinish;
	double								m_lRunODTimeout;/* 执行超时时长 */
protected:/* 目标检测 */
	std::condition_variable				m_oConditionVariable;
	std::mutex 							m_oMutexObjectDetect;
	int									m_nObjectDetect;/* 是否需要检测目标【0-空闲，1-检测中，2-检测ok-3ng,4-other】 */
public:
	virtual bool 						CheckObjectDetect();/* 是否有目标需要检测 */
	virtual void						SetObjectDetectFinish(int n=4000);/* 检测结束 */
	virtual void 						RequestObjectDetectInit();/* 在检测前需要做一个准备工作【一般只执行一次】 */
	virtual void 						RequestObjectDetect();/* 需要检测目标 */
	virtual bool 						IsFinishObjectDetect();/* 是否检测结束 */
	virtual long 						GetObjectDetectTime();/* 取得当前执行时长 */
	virtual long 						GetObjectDetectTimeFinish();/* 取得最终执行时长 */
	virtual bool 						IsIdle();
	virtual void						SetIdle();/* 把这个重置为空闲状态 */
	virtual bool 						IsObjectDetectOK();
	virtual bool 						IsObjectDetectNG();
	virtual int							GetObjectDetectResult();
	virtual long						GetRunClock(bool isFinish=true);/* 执行时常【毫秒】 */

	virtual void						SetConnecting();/* 设置进入链接状态 */
	virtual bool						IsConnecting();/* 是否链接状态 */
	virtual int							GetObjectDetectStatus();
	virtual int							SetObjectDetectStatus(int nStatus);
public:
	int									GetPriority();/* 取得当前线程优先级 */
	int									SetPriority(int nPriority);
	int									PriorityIncrease();/* 提高一个等级 */
	int									PriorityDecrease();/* 减少一个等级 */
	std::string							GetUserThreadID();
public:
	std::thread::native_handle_type 	m_hThreadHandle;
	std::thread*						m_pThreadHandle;
	std::thread::id						m_nThreadID;
};
#endif//__EAOSOFT_JETLEEX_BASE_USER_INTERFACE_20200627_071978_HXX__

