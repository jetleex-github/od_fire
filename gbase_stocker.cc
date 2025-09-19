#include "stdafx.h"
#ifdef _WIN32
//#include <sysinfoapi.h>//for GetTickCount64();
//#include <synchapi.h>	//for Sleep
#include <windows.h>
#include "winuser.h"
#else
#include <pthread.h>	//pthread_cancel
#endif
#include "gbase_stocker.h"
#include "gmrc_base_def.h"

GMRCStocker::GMRCStocker()
{
	m_nScountTime = 50000;
	memset(m_strCaption,0,sizeof(m_strCaption));
	memset(m_strDevGUID,0,sizeof(m_strDevGUID));
	m_nObjectDetect = EAO_ODS_CLOSE;
	m_bFinishRequested = false;
	m_lRunODTimeout = 90000;
	m_oODTimeStart = 0;// 
	m_oODTimeFinish = 0;// 
	m_hThreadHandle = NULL;
	m_pThreadHandle = NULL;

}
GMRCStocker::~GMRCStocker()
{
	OnUninitialize();
	//if (m_hThreadHandle != NULL)
	//	std::terminate();
}
int GMRCStocker::OnInitialize(char* sCaption,char* sDevGUID,int nScoutTime)
{
	m_nScountTime = nScoutTime;
	if(m_nScountTime<0)
		m_nScountTime=5000;

	GMRCSystemLog::EAOSoftCharCopy(sCaption,m_strCaption,sizeof(m_strCaption));	
	GMRCSystemLog::EAOSoftCharCopy(sDevGUID,m_strDevGUID,sizeof(m_strDevGUID));	

	m_oLog.OnLogText(__FUNCTION__ ,(char*)"[%s:%s]->[%dms]...",m_strDevGUID,m_strCaption,m_nScountTime);
	return 1;
}
void GMRCStocker::OnUninitialize()
{
	RequestFinish();
	//m_oLog.OnLogText(__FUNCTION__,(char*)"[%s:%s]UnInit",m_strDevGUID,m_strCaption);
}
/*
THREAD_PRIORITY_LOWEST（最低优先级）
THREAD_PRIORITY_BELOW_NORMAL
THREAD_PRIORITY_NORMAL（默认优先级）
THREAD_PRIORITY_ABOVE_NORMAL
THREAD_PRIORITY_HIGHEST
THREAD_PRIORITY_TIME_CRITICAL（时间关键的线程优先级，最高）
*/
int GMRCStocker::GetPriority()/* 取得当前线程优先级 */
{
	if (m_pThreadHandle == NULL)return -1;
	#ifdef _WIN32
	HANDLE threadHandle = m_pThreadHandle->native_handle();
	// 设置线程优先级，THREAD_PRIORITY_HIGHEST 是高优先级的一个例子
	return GetThreadPriority(threadHandle);
	#else
	// 获取原生线程句柄
	pthread_t nativeHandle = m_pThreadHandle->native_handle();

	// 用于存储调度策略和参数 在Linux上，优先级数值通常在1-99之间（对于实时调度策略）
	sched_param sch_params;
	int			policy;
	// 获取线程优先级
	if (pthread_getschedparam(nativeHandle, &policy, &sch_params) == 0)
	{
		// 输出线程的调度策略
		switch (policy) 
		{
		case SCHED_FIFO:std::cout << "Scheduling policy: SCHED_FIFO" << std::endl;break;
		case SCHED_RR:std::cout << "Scheduling policy: SCHED_RR" << std::endl;break;
		case SCHED_OTHER:std::cout << "Scheduling policy: SCHED_OTHER" << std::endl;break;
		default:std::cout << "Unknown scheduling policy" << std::endl;break;
		}	
		return sch_params.sched_priority;
}
	return -9999;
	#endif // _WIN32

}
int	GMRCStocker::SetPriority(int nPriority) 
{
	if (m_pThreadHandle == NULL)return -1;
	#ifdef _WIN32
	HANDLE threadHandle = m_pThreadHandle->native_handle();
	// 设置线程优先级，THREAD_PRIORITY_HIGHEST 是高优先级的一个例子
	if (SetThreadPriority(threadHandle, nPriority))
		return nPriority;
	return -2;
	#else
	// 获取原生线程句柄
	pthread_t nativeHandle = m_pThreadHandle->native_handle();

	// 设置线程优先级
	sched_param sch_params;
	sch_params.sched_priority = nPriority; //  sch_params.sched_priority = 20;设置优先级，数值越大优先级越高

	// 设置调度策略和优先级（SCHED_FIFO 或 SCHED_RR，实时调度策略）
	if (pthread_setschedparam(nativeHandle, SCHED_FIFO, &sch_params) == 0)
		return nPriority;
	{
		std::cerr << "Failed to set thread priority" << std::endl;
	}

	return -9999;
	#endif // _WIN32
}
int	GMRCStocker::PriorityIncrease()/* 提高一个等级 */
{
	if (m_pThreadHandle == NULL)return -1;
	#ifdef _WIN32
	HANDLE threadHandle = m_pThreadHandle->native_handle();
	int nPriority = GetThreadPriority(threadHandle); //THREAD_PRIORITY_HIGHEST
	nPriority++;
	if (nPriority >= THREAD_BASE_PRIORITY_MAX)
		nPriority = THREAD_BASE_PRIORITY_MAX;
	// 设置线程优先级，THREAD_PRIORITY_HIGHEST 是高优先级的一个例子
	if (SetThreadPriority(threadHandle, nPriority))
		return nPriority;
	return -2;
	#else
	// 获取原生线程句柄
	pthread_t nativeHandle = m_pThreadHandle->native_handle();

	// 设置线程优先级
	sched_param sch_params;
	int         policy;

	//sch_params.sched_priority = nPriority; //  sch_params.sched_priority = 20;设置优先级，数值越大优先级越高
	if (pthread_getschedparam(nativeHandle, &policy, &sch_params) != 0)
		return -9998;
	sch_params.sched_priority++;
	if (sch_params.sched_priority >= 99)sch_params.sched_priority = 99;
	// 设置调度策略和优先级（SCHED_FIFO 或 SCHED_RR，实时调度策略）
	if (pthread_setschedparam(nativeHandle, policy, &sch_params) == 0)
		return sch_params.sched_priority;
	{
		std::cerr << "Failed to set thread priority" << std::endl;
	}

	return -9999;
	#endif // _WIN32
}
int	GMRCStocker::PriorityDecrease()/* 减少一个等级 */
{
	if (m_pThreadHandle == NULL)return -1;
	#ifdef _WIN32
	HANDLE threadHandle = m_pThreadHandle->native_handle();
	int nPriority = GetThreadPriority(threadHandle); //THREAD_PRIORITY_HIGHEST
	nPriority--;
	if (nPriority >= THREAD_BASE_PRIORITY_MIN)
		nPriority = THREAD_BASE_PRIORITY_MIN;
	// 设置线程优先级，THREAD_PRIORITY_HIGHEST 是高优先级的一个例子
	if (SetThreadPriority(threadHandle, nPriority))
		return nPriority;
	return -2;
	#else
	// 获取原生线程句柄
	pthread_t nativeHandle = m_pThreadHandle->native_handle();

	// 设置线程优先级
	sched_param sch_params;
	int         policy;

	//sch_params.sched_priority = nPriority; //  sch_params.sched_priority = 20;设置优先级，数值越大优先级越高
	if (pthread_getschedparam(nativeHandle, &policy, &sch_params) != 0)
		return -9998;
	sch_params.sched_priority--;
	if (sch_params.sched_priority >= 99)sch_params.sched_priority = 0;
	// 设置调度策略和优先级（SCHED_FIFO 或 SCHED_RR，实时调度策略）
	if (pthread_setschedparam(nativeHandle, policy, &sch_params) == 0)
		return sch_params.sched_priority;
	{
		std::cerr << "Failed to set thread priority" << std::endl;
	}

	return -9999;
	#endif // _WIN32
}
void GMRCStocker::OnLogText(const char* strTitle, char* strText, ...)
{
	
}
bool GMRCStocker::IsODTimeout()
{
	//std::unique_lock<std::mutex> lock(m_oMutexFinish);
	if(m_oODTimeStart<1)
		return false;/* 没有开始 */
	if(m_oODTimeFinish<1)
		return GetObjectDetectTime()>m_lRunODTimeout;	

	return GetObjectDetectTimeFinish()>m_lRunODTimeout;	
}
long GMRCStocker::GetODTimeout()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return (long)m_lRunODTimeout;
}
void GMRCStocker::SetODTimeout(long x)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_lRunODTimeout = x;	
}
void GMRCStocker::SetDevGUID(char* s)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	GMRCSystemLog::EAOSoftCharCopy(s, m_strCaption, sizeof(m_strCaption));
}
void GMRCStocker::SetCaption(char* s)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	GMRCSystemLog::EAOSoftCharCopy(s, m_strDevGUID, sizeof(m_strDevGUID));
}
void GMRCStocker::SetScountTime(int nTime)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_nScountTime = nTime;
}
void GMRCStocker::OnWaitFinish(int nWaitTimeout)
{
	//m_oLog.OnLogText(__FUNCTION__, (char*)"W0:[%s]start[%dms][P:0x%08X,H:0x%08X,ID:%d]...", m_strCaption, m_nScountTime, m_pThreadHandle, m_hThreadHandle, m_nThreadID);
	double dblTime = GMRCSystemLog::OnTickCount() + nWaitTimeout;
	RequestFinish();
	for (int n = 0; n < (nWaitTimeout/100+5); n++)
	{
		if (m_nScountTime <= 0)	m_oConditionVariable.notify_one();

		if (isFinished() || GMRCSystemLog::OnTickCount()>= dblTime)
			break;
		RequestFinish();
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
	try
	{
		//m_oLog.OnLogText(__FUNCTION__, (char*)"W1:[%s]start[%dms][P:0x%08X,H:0x%08X,ID:%d]...", m_strCaption, m_nScountTime, m_pThreadHandle, m_hThreadHandle, m_nThreadID);
		if (m_pThreadHandle != NULL)
		{
			if (m_hThreadHandle != NULL)
			{
				#ifdef _WIN32
				//m_oLog.OnLogText(__FUNCTION__, (char*)"TerminateThread[%s]",m_strCaption);
				::TerminateThread(m_hThreadHandle, 0);
				#else
				pthread_cancel(m_hThreadHandle);
				#endif
			}
			m_pThreadHandle->detach();
			delete m_pThreadHandle;
		}
		m_hThreadHandle = NULL;
		m_pThreadHandle = NULL;
	}
	catch (...) {}
}
std::string GMRCStocker::GetUserThreadID()
{
	std::ostringstream oss;
	if (m_hThreadHandle != NULL)
		oss << m_nThreadID;
	else
	{
		oss << std::this_thread::get_id();
	}
	return oss.str();
}
void GMRCStocker::OnRun()	
{
	m_bFinishRequested = false;
	m_bFinished =false;
	if (m_pThreadHandle != NULL)
	{
		m_hThreadHandle = m_pThreadHandle->native_handle();
		m_nThreadID = m_pThreadHandle->get_id();
	}
	//m_oLog.OnLogText(__FUNCTION__,(char*)"[%s]start[%dms][P:0x%08X,H:0x%08X,ID:%d]...",m_strCaption,m_nScountTime, m_pThreadHandle, m_hThreadHandle, m_nThreadID);
	if (m_nScountTime <= 0)
	{
		while (true)//当巡检时间小于或者等于0的时候采用条件触发执行
		{
			if (CheckFinish() == false)
			{
				std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
				m_oConditionVariable.wait(lock, [this] {return m_nObjectDetect == EAO_ODS_DETECTING; });
			}
			if (CheckFinish())break;
				OnProcesserCenter();
		}
	}
	else if (m_nScountTime < 1000 && m_nScountTime>0)
	{
		std::chrono::milliseconds xWaitTime{ m_nScountTime };//毫秒
		while (!CheckFinish())
		{
			m_oTimeStart = GMRCSystemLog::OnTickCount();// ::GetTickCount64();
			OnProcesserCenter();
			std::this_thread::sleep_for(xWaitTime);
		}
	}
	else
	{
		m_oTimeStart = GMRCSystemLog::OnTickCount();
		m_oTimeFinish = m_oTimeStart + m_nScountTime;
		std::chrono::milliseconds oWaitTime{ 500 };
		while (!CheckFinish())
		{
			if (m_oTimeFinish <= GMRCSystemLog::OnTickCount())
			{
				OnProcesserCenter();
				m_oTimeStart = GMRCSystemLog::OnTickCount();
				m_oTimeFinish = m_oTimeStart + m_nScountTime;
			}
			std::this_thread::sleep_for(oWaitTime);
		}

	}
  //=======================================================================
  SetFinish();  
  m_oLog.OnLogText(__FUNCTION__,(char*)"[%s]finish...",m_strCaption);
  //=======================================================================
  m_hThreadHandle = NULL;
}	
long GMRCStocker::GetRunClock(bool isFinish)
{
	double lClocks = GMRCSystemLog::OnTickCount();
	if (isFinish)
		lClocks = m_oTimeFinish;
	return (long)(lClocks - m_oTimeStart);
}
int GMRCStocker::OnProcesserCenter()
{
	return EAO_ODS_RET_OK;
}
void GMRCStocker::RequestFinish()
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);
    m_bFinishRequested = true;
}

bool GMRCStocker::CheckFinish()
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);
    return m_bFinishRequested;
}

void GMRCStocker::SetFinish()
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);
    m_bFinished = true;
}

bool GMRCStocker::isFinished()
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);
    return m_bFinished;
}
int	GMRCStocker::DevInit(std::string strVideoFileName,std::string strVideoPath)
{
	SetConnecting();

	GBaseIni oCfg(strVideoFileName.data());
	return DevInit(oCfg,(char*) strVideoPath.data());
	return 1;
}
int	GMRCStocker::DevInit(GBaseIni& oCfg,const char* sAppName)
{
	SetConnecting();
	return 1;
}
void GMRCStocker::DevReady()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_hThreadHandle = m_pThreadHandle->native_handle();
	m_nThreadID = m_pThreadHandle->get_id();
	m_nObjectDetect = EAO_ODS_READY;
}
int	GMRCStocker::DevStart()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_bFinishRequested = false;
	m_bFinished = false;
	SetIdle();
	return 1;
}
void GMRCStocker::DevStop()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	m_bFinished = true;
}	
int GMRCStocker::DevIsRunning()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_bFinished==false;
}
void GMRCStocker::SetConnecting()/* 设置进入链接状态 */
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_nObjectDetect = EAO_ODS_INITING;
}
bool GMRCStocker::IsConnecting()/* 设置进入链接状态 */
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return m_nObjectDetect == EAO_ODS_INITING;
}
void GMRCStocker::SetIdle()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_nObjectDetect = EAO_ODS_READY;
	memset(&m_oODTimeStart,0,sizeof(m_oODTimeStart));
}
bool GMRCStocker::CheckObjectDetect()/* 是否有目标需要检测 */ 
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);

	return m_nObjectDetect==EAO_ODS_DETECTING;
}
bool GMRCStocker::IsFinishObjectDetect()/* 是否检测结束 */
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return m_nObjectDetect >= EAO_ODS_RET_OK;// EAO_ODS_DETECTING;
}
void GMRCStocker::SetObjectDetectFinish(int n)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_nObjectDetect = n;
	m_oODTimeFinish = GMRCSystemLog::OnTickCount();
}
int	GMRCStocker::GetObjectDetectStatus()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return m_nObjectDetect;
}
int	GMRCStocker::SetObjectDetectStatus(int nStatus)
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_nObjectDetect = nStatus;
	return m_nObjectDetect;
}
void GMRCStocker::RequestObjectDetect()/* 需要检测目标 */
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	if (m_nScountTime <= 0)
		m_oConditionVariable.notify_one();

	m_nObjectDetect = EAO_ODS_DETECTING;
}
long GMRCStocker::GetObjectDetectTimeFinish()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
  return (long)(m_oODTimeFinish- m_oODTimeStart);
}
long  GMRCStocker::GetObjectDetectTime()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return (long)(GMRCSystemLog::OnTickCount()- m_oODTimeStart);
}
bool GMRCStocker::IsObjectDetectOK()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return (m_nObjectDetect==EAO_ODS_RET_OK);
}	
bool GMRCStocker::IsObjectDetectNG()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return (m_nObjectDetect==EAO_ODS_RET_NG);
}	
bool GMRCStocker::IsIdle()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return (m_nObjectDetect==EAO_ODS_READY);
}	
int GMRCStocker::GetObjectDetectResult()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	return m_nObjectDetect;
}
void GMRCStocker::RequestObjectDetectInit()
{
	std::unique_lock<std::mutex> lock(m_oMutexObjectDetect);
	m_nObjectDetect = EAO_ODS_READY;
	m_oODTimeStart = GMRCSystemLog::OnTickCount();

}
void GMRCStocker::SetErrorText(char* strText, ...)
{
	va_list                            args;
	va_start(args, strText);
	vsprintf(m_strErrorText, strText, args);
	va_end(args);
}