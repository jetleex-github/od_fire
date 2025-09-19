#ifndef __EAOSOFT_JETLEEX_OBJECT_STORE_BASE_20210428_193978_HXX__
#define __EAOSOFT_JETLEEX_OBJECT_STORE_BASE_20210428_193978_HXX__
#include <iostream>
#include <cstdlib>
#include <vector>
#include <mutex>
//=============================================================================================================
//缓冲
//typedef void(*EAOSoftCBObjectRetrieve)(void* pSender, int nRetrieve, int nFreeCount, int nUsedCount);
typedef void(*EAOSoftCBObjectDelete)(void* pSender, void* obj);
typedef void(*EAOSoftCBObjectCreate)(void* pSender, void* obj);
typedef int (*EAOSoftCBObjectFinder)(void* pSender, void* obj,void* oUserObj);
//=============================================================================================================
template<class T> class GBaseObjectStore
{
	public:
    GBaseObjectStore(){m_nMaxObjectCount=1024;};
    ~GBaseObjectStore(){OnUnInitialize();};
	public:
    int				OnInitialize(int nObjectCount=0,int nMaxObjectCount=1024,int nSetZero=0){
        int i;
        T*	x;

        m_nMaxObjectCount = nMaxObjectCount;
        for(i=0;i<nObjectCount;i++)
        {
            x = new T;
            if(nSetZero>0)
                memset(x,0,nSetZero);
			if (m_fnCBObjectCreate != NULL)
				(m_fnCBObjectCreate)(m_pUserSender, x);

            m_xObjAllX.insert(m_xObjAllX.begin(),x);
            m_xObjFree.insert(m_xObjFree.begin(),x);
        }
        return 1;
    }
    void			OnUnInitialize()
    {
        try
        {
            int i;
			for (i = 0; i < m_xObjAllX.size(); i++)
			{
				if (m_fnCBObjectDelete != NULL)
					(m_fnCBObjectDelete)(m_pUserSender, m_xObjAllX[i]);
				delete m_xObjAllX[i];
			}
            m_xObjAllX.clear();
            OnClear();
        }
        catch(...)
        {}
    }
    void			OnClear()
    {
        std::unique_lock<std::mutex> 	lock(m_oMutexData);
        m_xObjFree.clear();
        m_xObjUsed.clear();
        m_xObjHome.clear();
        m_xObjWork.clear();
    }
public:
	long                GetAllSize()
	{
		std::unique_lock<std::mutex> 	lock(m_oMutexData);
		return m_xObjAllX.size();
	}
    long                GetFreeSize()
    {
        std::unique_lock<std::mutex> 	lock(m_oMutexData);
        return m_xObjFree.size();
    }
    T*			GetFree(int nNewSetZreo=0,int* pRetrieveCount=NULL)//被没有处理回收的数量 Create BY JetLeex 2023-03-03
    {
        std::unique_lock<std::mutex> 	lock(m_oMutexData);
		if (pRetrieveCount != NULL)
			*pRetrieveCount = 0;
        T* x = NULL;
        if(m_xObjFree.size()<1)
        {
            if(m_xObjAllX.size()>=m_nMaxObjectCount)
            {
				int i = m_xObjUsed.size() / 2;
				if (pRetrieveCount != NULL)
					*pRetrieveCount = i;
				for (;;)
				{
					if (m_xObjUsed.size() < 1)break;
					m_xObjFree.push_back(m_xObjUsed.back());
					m_xObjUsed.pop_back();
					if (i <= 0)break;
					i--;
				}
                m_xObjHome.clear();
                m_xObjWork.clear();
            }
            else
            {
                x = new T;
                if(nNewSetZreo>0)
                    memset(x,0,nNewSetZreo);
                m_xObjAllX.insert(m_xObjAllX.begin(),x);
                return x;
            }
        }
		//m_oLog.OnLogText(__FUNCTION__, "A0->ID:%d", ::GetCurrentThreadId());
        x = m_xObjFree.back();
        m_xObjFree.pop_back();/* 不释放的时候需要的是后进先出,Modify By jetleex 2021-10-04  */
        return x;
    }
        long                    GetUsedSize()
        {
             std::unique_lock<std::mutex> 	lock(m_oMutexData);
             return m_xObjUsed.size();
        }
        T*			GetUsed(int nIndex=-1)
        {
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
            if(m_xObjUsed.size()<1)
                return NULL;
			if (nIndex < 0 || nIndex >= m_xObjUsed.size())
			{
				T* x = m_xObjUsed.back();
				m_xObjUsed.pop_back();
				//m_oLog.OnLogText(__FUNCTION__, "B0->ID:%d",::GetCurrentThreadId());
				return x;
			}
			//m_oLog.OnLogText(__FUNCTION__, "B1->ID:%d", ::GetCurrentThreadId());
			return m_xObjUsed[nIndex];
        }
		long		UsedRemove(int nIndex)
		{
			std::unique_lock<std::mutex> 	lock(m_oMutexData);
			if (m_xObjUsed.size() < 1)
				return 0;
			if (nIndex < 0 || nIndex >= m_xObjUsed.size())/* 删除所有 create by jetleex 2023-02-10 */
			{
				for (;;)
				{
					if (m_xObjUsed.size() < 1)break;
					m_xObjFree.push_back(m_xObjUsed.back());
					m_xObjUsed.pop_back();
				}
				return 1;
			}
			if (nIndex == (m_xObjUsed.size() - 1))/* 最后一个 */
			{
				m_xObjFree.push_back(m_xObjUsed.back());
				m_xObjUsed.pop_back();
				return 1;
			}
			std::swap(*(std::begin(m_xObjUsed)+nIndex),*(std::end(m_xObjUsed)-1));//交换要删除元素和最后一个元素的位置
			m_xObjFree.push_back(m_xObjUsed.back()); 
			m_xObjUsed.pop_back();
			return 1;
		}
        long                    GetHomeSize()
        {
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
            return m_xObjHome.size();
        }
        T*			GetHome()
        {
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
            if(m_xObjHome.size()<1)
                return NULL;
            T* x = m_xObjHome.back();
            m_xObjHome.pop_back();
            return x;
        }
        long                    GetWorkSize()
        {
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
            return m_xObjWork.size();

        }
        T*			GetWork()
        {
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
            if(m_xObjWork.size()<1)
                return NULL;
            T* x = m_xObjWork.back();
            m_xObjWork.pop_back();
            return x;
        }
	public:
        void		SetFree(T* o)
        {
			//static int i = 0;
			//char sInfo[200];
			//snprintf(sInfo, sizeof(sInfo), "\r\n%02d).0x%08X", i, o); i++; OutputDebugString(sInfo);
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
            //if(o!=NULL)m_xObjFree.insert(m_xObjFree.begin(),o);
			//m_oLog.OnLogText(__FUNCTION__, "C0->ID:%d", ::GetCurrentThreadId());
            if(o!=NULL)m_xObjFree.push_back(o);/* 不释放的时候需要的是后进先出,Modify By jetleex 2021-10-04 */
        }
        void		SetUsed(T* o,bool bHead=true)
        {
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
			if (o != NULL)
			{
				if (bHead)
					m_xObjUsed.insert(m_xObjUsed.begin(), o);
				else
					m_xObjUsed.push_back(o);
			}
        }
        void		SetHome(T* o)
        {
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
            if(o!=NULL)m_xObjHome.insert(m_xObjHome.begin(),o);
        }
        void		SetWork(T* o)
        {
            if(o!=NULL)m_xObjWork.insert(m_xObjWork.begin(),o);
        }
		void Reset()
		{
            std::unique_lock<std::mutex> 	lock(m_oMutexData);
			for (;;)
			{
				if (m_xObjUsed.size() < 1)break;
				m_xObjFree.push_back(m_xObjUsed.back()); m_xObjUsed.pop_back();
			}
		}
		//--Create BY jetleex 2024-03-11
		//搜索在使用中的对象，需要用户提供搜索过程中的比较方法
		int OnFindObject(void* oUserObj)
		{
			std::unique_lock<std::mutex> 	lock(m_oMutexData);
			if (m_fnCBObjectFinder == NULL)
				return -9999;
			int i;
			for (i = 0; i < m_xObjUsed.size(); i++)
			{
				if ((m_fnCBObjectFinder)(m_pUserSender, m_xObjUsed[i], oUserObj) > 0)//算是找到
					return i;
			}
			return -1;
		}
		void	SetUserCallback(void* psender, EAOSoftCBObjectCreate fna, EAOSoftCBObjectDelete fnb, EAOSoftCBObjectFinder fnc) { m_pUserSender = psender; m_fnCBObjectCreate = fna; m_fnCBObjectDelete = fnb; m_fnCBObjectFinder = fnc; }
	private:
        std::vector<T*>				m_xObjFree;
        std::vector<T*>				m_xObjUsed;
        std::vector<T*>				m_xObjHome;
        std::vector<T*>				m_xObjWork;
        std::vector<T*>				m_xObjAllX;
        std::mutex 					m_oMutexData;
        long                        m_nMaxObjectCount;
private:
	EAOSoftCBObjectDelete			m_fnCBObjectDelete=NULL;
	EAOSoftCBObjectCreate			m_fnCBObjectCreate=NULL;
	EAOSoftCBObjectFinder			m_fnCBObjectFinder=NULL;
	void*							m_pUserSender=NULL;
};
#endif//__EAOSOFT_JETLEEX_OBJECT_STORE_BASE_20210428_193978_HXX__


