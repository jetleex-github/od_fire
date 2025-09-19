#ifndef __EAOSOFT_JETLEEX_MODBUS_CONCTROL_DEVICE_CLIENT_20201107_081678_HXX__
#define __EAOSOFT_JETLEEX_MODBUS_CONCTROL_DEVICE_CLIENT_20201107_081678_HXX__

#include "modbus.h"  /* modbus动态库文件 */
#include <iostream>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <fcntl.h>
#include <stdarg.h>
#include <stdlib.h>
#include <malloc.h>
#include <time.h>
#ifndef _WINDOWS
#include <sys/time.h>
#endif
#include <thread>
#include <mutex>
#include "gbase_log.h"
#include "gbase_ini.h"

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
#define EAO_DATA_KIND_BIT		0x01
#define EAO_DATA_KIND_REG		0x02
#define EAO_DATA_KIND_NULL		0x00
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
typedef struct _tgaSEAODelayDataWrite
{
	unsigned char	cDataKind;/* 类型2-寄存器，1表示线圈，0-表示已经完成 */
	unsigned char	cDataReserve0;
	unsigned char	cDataReserve1;
	unsigned char	cDataReserve2;
	int				nRegisterAddr;//负值表示已经写完
	int				nRegisterCount;
	int				xValue;//写入数值
	int				xErrorCount;
	unsigned char	sValue[16];//写入的数据
	double			dblTime;
}SEAODelayDataWrite;
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
#define MAX_EAO_REG_COUNT	16384
#define WRITE_DATA_KEEP_REG	0x01/* 寄存器保持 */
#define READ_DATA_CLEAR_REG	0x02/* 寄存器读后清除 */
#define WRITE_DATA_KEEP_BIT	0x04/* 线圈保持 */
#define READ_DATA_CLEAR_BIT	0x08/* 线圈读后清除 */
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

typedef void(*PFEAORegRead)(void* pSender,int nSlaveID, int nAddr, int nCount, uint16_t* pData);/* 寄存器读取回调 */
typedef void(*PFEAOBitRead)(void* pSender,int nSlaveID, int nAddr, int nCount, uint8_t*  pData);/* 线圈读取回调 */
typedef void(*PFEAORegReadInput)(void* pSender,int nSlaveID, int nAddr, int nCount, uint16_t* pData);/* 寄存器读取回调 */
typedef void(*PFEAOBitReadInput)(void* pSender,int nSlaveID, int nAddr, int nCount, uint8_t*  pData);/* 线圈读取回调 */
typedef void(*PFEAORegWriteBefore)(void* pSender,int nSlaveID, int& nStartAddr, int& nRegCount, uint16_t* pData);/* 寄存器读取回调 */
typedef void(*PFEAOBitWriteBefore)(void* pSender,int nSlaveID, int& nStartAddr, int& nBitCount, uint8_t*  pData);/* 线圈读取回调 */
typedef void(*PFEAOErrorProc)(void* pSender, int nSlaveID, int nErrorNum,int nErrorType);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
class GEAOModbusClient
{
public:
	GEAOModbusClient();
	~GEAOModbusClient();

public:
    virtual int			OnInitialize(std::string sDevIPAddr,int nDevPort=502,int nSlaveID=1,int nReadInterval=1000/* 毫秒 */);
    virtual void		OnUninitialize();
    virtual void 		OnRun();
	virtual int			DevInit(std::string strConfigFileName,std::string strAppName);
	virtual int			DevInit(GBaseIni& oUserConfig, std::string strAppName);
    virtual int			OnDevStart();
    virtual void		OnDevStop();
	virtual int			DevDelayDataWriteCreate(int nAddr, int nCount,double dblNextTime, int xValue,int nRegData);/* 延迟写入数据 */
	virtual int			GetErrorCode();
	virtual	char*		GetErrorText();
	virtual int			GetDeviceState(); 
	virtual int			SetDeviceState(int nState);
	virtual	void		OnWaitFinish(int nWaitTimeout = 3000);
	virtual void		DevReady();
public:
	uint16_t*			GetLastDataRegister(int nStart=0);
	uint8_t*			GetLastDataBit(int nStart=0);
protected:
	virtual void		OnBeforeReadData() {};
protected://无线程安全保护
	void				ODRequestWriteRegDataX(int nRegStart, int nRegCount, unsigned char* sData, char* sUserText=NULL);
	void				ODRequestWriteRegValueX(int nRegister, uint16_t nVal,char* sUserText=NULL);
	void				ODRequestWriteBitValueX(int nRegister, uint8_t nVal);
	void				ODRequestWriteBitDataX(int nRegStart, int nRegCount, uint8_t* sData);

	virtual int			ODDevDelayDataWriteCreate(int nAddr, int nCount, double dblNextTime, int xValue,int nRegData);/* 延迟写入数据 */
public:
    int                 GetDevicePort(){return m_nDevPort;};
    const char*         GetDevIPAddr(){return m_strDevAddr.c_str();};
    void				SetDataReadCallbackBit(void*  p,PFEAOBitRead fn,int nAddr,int nCount);
    void                SetDataReadCallbackReg(void*  p,PFEAORegRead fn,int nAddr,int nCount);
    void				SetDataReadCallbackBitInput(void*  p,PFEAOBitReadInput fn,int nAddr,int nCount);
    void                SetDataReadCallbackRegInput(void*  p,PFEAORegReadInput fn,int nAddr,int nCount);
    void                SetSerialPort(char* sName,int nBand=9600,char cParity='N',int nDataBit=8,int nStopBit=1);
public: /* Create By JetLeeX 2021-05-10直接读写寄存器数据 */
    int                 OnRegisterDataRead(int nRegStart,int nRegCount,uint16_t* nRegData);
    int                 OnRegisterValueRead(int nRegStart,uint16_t& nRegData);
    int                 OnRegisterDataWrite(int nRegStart,int nRegCount,uint16_t* nRegData);
    int                 OnRegisterValueWrite(int nRegStart,uint16_t nRegData);
public:
    void                SetRegister(int nRegStart,int nRegCount,int nRegInputStart=-1,int nRegInputCount=-1);
    void                SetCoil(int nBitStart,int nBitCount,int nBitInputStart=-1,int nBitInputCount=-1);
    int                 GetCoilStart();
    int                 GetCoilCount();
    int                 GetRegStart();
    int                 GetRegCount();
	int					GetBitsData(int nStart, int nCount, uint8_t* oData);
	void				SetCBWrite(PFEAORegWriteBefore fa, PFEAOBitWriteBefore fb, PFEAOErrorProc fc) { m_fnRegWriteBefore = fa; m_fnBitWriteBefore = fb; m_fnErrorProc = fc; };
protected:
    std::mutex 			m_oMutexFinish;
	bool 				CheckFinish();
    void 				SetFinish();
    bool 				m_bFinishRequested;
    bool 				m_bFinished;
protected:
	char				m_strErrorText[4096];
	char				m_strUserInfo[4096];
	int					m_nErrorCode;
	int					m_nUserState;
public:
   	void 						RequestFinish();
    bool 						isFinished();
	bool						isDeviceStateChanged(bool bClear=true);
    void						RequestWriteRegData(int nRegStart,int nRegCount,unsigned char* sData);
    void						RequestWriteRegValue(int nRegister,uint16_t nVal);
    void						RequestWriteRegDataX(int nRegStart,int nRegCount,unsigned char* sData);
    void						RequestWriteRegValueX(int nRegister,uint16_t nVal);
    void						RequestWriteBitData(int nRegStart,int nRegCount,uint8_t* sData);
    void						RequestWriteBitValue(int nRegister,uint8_t nVal);    
    void						RequestWriteBitValueX(int nRegister,uint8_t nVal);    
    void						RequestWriteBitDataX(int nRegStart, int nRegCount, uint8_t* sData);
	int							RequestDevDelayDataWritePause(int n);/* 需要暂停(1)或者恢复(0)延迟数据写入 */
public:
	float						GetXINJIERegData(int nRegStart);
	int							SetXINJIERegData(int nRegStart,float fValue);
protected:
	std::mutex 					m_oMutexWriteData;
	int							m_nDataWriteCount;
	int							m_nDataWriteStart;
    uint16_t                    m_oRegData[MAX_EAO_REG_COUNT]; /* 定义存放数据的数组  */
    uint16_t                    m_oRegDataWrite[MAX_EAO_REG_COUNT];
	uint16_t                    m_oRegDataInput[MAX_EAO_REG_COUNT];
    uint16_t 					m_oUserRegData[MAX_EAO_REG_COUNT];
    uint16_t 					m_oUserRegDataInput[MAX_EAO_REG_COUNT];

	virtual bool 						CheckWriteData();
    virtual void						OnWiteData();
    virtual void						OnReadData();
    virtual void						OnDataReadBitProcesser(int nAddr,int nCount,uint8_t* sData);
    virtual void						OnDataReadRegProcesser(int nAddr,int nCount,uint16_t* sData);
    virtual void						OnDataReadBitProcesserInput(int nAddr,int nCount,uint8_t* sData);
    virtual void						OnDataReadRegProcesserInput(int nAddr,int nCount,uint16_t* sData);

    virtual void						OnBitChangedInput(int nAddr,uint8_t oldValue,uint8_t newValue, unsigned char* sData);
    virtual void						OnBitChanged(int nAddr,uint8_t oldValue,uint8_t newValue, unsigned char* sData);
    virtual void						OnRegChanged(int nAddr,uint16_t oldValue,uint16_t newValue, uint16_t* sData);
    virtual void						OnRegChangedInput(int nAddr,uint16_t oldValue,uint16_t newValue, uint16_t* sData);
    virtual void						OnDataReadError(int nType, int nNum);

	virtual void						OnWiteUserDeplayData();/* 写用户需要延时写入的数据 */
public:
    PFEAORegReadInput			m_pfnRegReaderInput;
    PFEAOBitReadInput			m_pfnBitReaderInput;
	PFEAORegRead				m_pfnRegReader;
	PFEAOBitRead				m_pfnBitReader;
	std::string					m_strDevAddr;
	int							m_nDevPort;
	char						m_nParity;
	int							m_nDataBit;
	int							m_nStopBit;
	int							m_nHeartbeatRegister;
protected:
    modbus_t*                   m_pCTX;
	void*						m_pUserParam;
	int							m_nDeviceStateChanged;/* 状态是否有变化 */
public:
    int							m_nSlaveID;
    int							m_nRegCount;
    int							m_nRegStart;
    int							m_nReadInterval;
    int							m_nRegInputCount;
    int							m_nRegInputStart;

	int							m_nWriteDataKeep;/* 写数据是否保持Createby jetleex 2022-06-19 */
protected://COIL
	uint8_t 					m_oBitData[MAX_EAO_REG_COUNT];/* 存储线圈数据状态 */
	uint8_t 					m_oBitDataInput[MAX_EAO_REG_COUNT];/* 存储线圈数据状态 */
	uint8_t						m_oUserBitDataInput[MAX_EAO_REG_COUNT];
	uint8_t 					m_oUserBitData[MAX_EAO_REG_COUNT];
	int							m_nBitCount;
	int							m_nBitStart;//
	int							m_nBitInputCount;
	int							m_nBitInputStart;//

	uint8_t						m_oBitDataWrite[MAX_EAO_REG_COUNT];
	int							m_nBitDataWriteCount;
	int							m_nBitDataWriteStart;
protected:
	SEAODelayDataWrite		m_oNextUserDataWrite[MAX_EAO_REG_COUNT];
	std::mutex 				m_oMutexDelayWriteData;
	int						m_nDelayDataWriteCount;
	int						m_nDelayDataWritePause;/* 暂停输出到PLC,防止数据太多，CreateBY JetLeeX 2025-08-28 */
public:
	char*					GetTextHex(uint16_t oValue);
	char*					GetTextDec(uint16_t oValue);
	char*					GetTextHex(uint8_t oValue);
	char*					GetTextDec(uint8_t oValue);

public:
	static uint16_t			__CRC16(uint8_t *puchMsg, uint16_t usDataLen, uint8_t* puchCRCHi=NULL, uint8_t* puchCRCLo=NULL);
	static uint8_t			__CaliSum(uint8_t *data, uint32_t len);
private:
	PFEAORegWriteBefore		m_fnRegWriteBefore;
	PFEAOBitWriteBefore		m_fnBitWriteBefore;
	PFEAOErrorProc			m_fnErrorProc;
public:
	std::thread::native_handle_type 	m_hThreadHandle;
	std::thread*						m_pThreadHandle;
	std::thread::id						m_nThreadID;
};

#endif//__EAOSOFT_JETLEEX_MODBUS_CONCTROL_DEVICE_CLIENT_20201107_081678_HXX__


