#include "stdafx.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#ifndef _WINDOWS
#include <unistd.h>
#endif
//***********************************************************
#include "gbase_dev_modbus.h"
#include "gbase_log.h"
#include "gbase_ini.h"
extern GMRCSystemLog		m_oLog;

#ifdef _WINDOWS
	#ifdef _DEBUG
	#pragma comment(lib, "GLibModbusD.lib")
	#else
	#pragma comment(lib, "GLibModbus.lib")
	#endif
#endif
//***********************************************************

//`pkg-config --libs --cflags libmodbus`
GEAOModbusClient::GEAOModbusClient()
{
    m_pfnRegReaderInput   =NULL;
    m_pfnRegReader = NULL;
    m_pfnBitReaderInput =NULL;
    m_pfnRegReader = NULL;
    m_nDevPort=502;//Band Port;
    m_nParity='N';
    m_nDataBit=-8;
    m_nStopBit=1;
    m_nRegInputStart=-1;
    m_nRegInputCount=-1;
    m_nBitInputStart=-1;
    m_nBitInputCount=-1;
	m_nWriteDataKeep = 0;
	m_nDelayDataWriteCount = 0;
	m_nErrorCode = 0;
	m_nUserState = 0;
	m_nDeviceStateChanged = 0;
	m_fnRegWriteBefore = NULL;
	m_fnBitWriteBefore = NULL;
	m_fnErrorProc = NULL;
	m_nHeartbeatRegister = 352;
	m_hThreadHandle = NULL;
	m_pThreadHandle = NULL;
	m_nDelayDataWritePause = 0;
}
GEAOModbusClient::~GEAOModbusClient()
{
	OnUninitialize();
}

int GEAOModbusClient::OnInitialize(std::string sDevIPAddr,int nDevPort,int nSlaveID,int nReadInterval)
{
	memset(m_oUserBitData, 0, sizeof(m_oUserBitData));
	memset(m_oUserRegData, 0, sizeof(m_oUserRegData));
	memset(m_oUserBitDataInput, 0, sizeof(m_oUserBitDataInput));
	memset(m_oUserRegDataInput, 0, sizeof(m_oUserRegDataInput));
	memset(m_oRegData,0,sizeof(m_oRegData));
    memset(m_oRegDataWrite,0,sizeof(m_oRegDataWrite));
	m_nDataWriteStart=-1;
	m_nDataWriteCount=-1;

	m_nRegCount = 0;
	m_nRegStart = 0;
	m_pCTX = NULL;
	m_nReadInterval = 1000000;/* 1秒 */
	m_nSlaveID = 1;
	m_nBitCount = 0;
	m_pfnRegReader = NULL;
	m_pfnBitReader = NULL;
	
	m_nBitDataWriteCount = -1;
	m_nBitDataWriteStart = -1;
	m_pUserParam = NULL;
	
	if(nReadInterval<1)
		nReadInterval=100000;/* 100毫秒 */
	m_nReadInterval = nReadInterval;	

	m_strDevAddr = sDevIPAddr;
	m_nDevPort = nDevPort;
	if(nSlaveID>255||nSlaveID<1)
		nSlaveID=1;
	m_nSlaveID = nSlaveID;
	m_nWriteDataKeep = 0;
	m_nDelayDataWriteCount = 0;
	memset(m_oNextUserDataWrite,0,sizeof(m_oNextUserDataWrite));
	m_nErrorCode = 0;
	m_nUserState = 0;
	return 1;
}
void GEAOModbusClient::OnUninitialize()
{
    OnDevStop();
}
void GEAOModbusClient::SetSerialPort(char* sName,int nBand,char cParity,int nDataBit,int nStopBit)
{
    if(sName==NULL)
        m_strDevAddr="";
    else
        m_strDevAddr = sName;
    m_nDevPort=nBand;
    m_nParity=cParity;
    m_nDataBit=nDataBit;
    m_nStopBit=nStopBit;
}
void GEAOModbusClient::SetRegister(int nRegStart,int nRegCount,int nRegInputStart,int nRegInputCount)
{
    memset(m_oRegData,0,sizeof(m_oRegData));
    memset(m_oRegDataWrite,0,sizeof(m_oRegDataWrite));
    memset(m_oRegDataInput,0,sizeof(m_oRegDataInput));
    memset(m_oUserRegDataInput,0,sizeof(m_oUserRegDataInput));
    if(nRegCount>=MAX_EAO_REG_COUNT)
        nRegCount=8;
    if(nRegStart>=65535)
        nRegStart = 0;
    if(nRegInputStart>=65535)
        nRegInputStart=0;
    if(nRegInputCount>=MAX_EAO_REG_COUNT)
        nRegInputCount=8;
    m_nRegInputStart= nRegInputStart;
    m_nRegInputCount= nRegInputCount;
    m_nRegStart = nRegStart;
    m_nRegCount = nRegCount;

	m_oLog.OnLogText(__FUNCTION__, (char*)"m_nRegStart:%d/%d,m_nRegInputStart:%d/%d", m_nRegStart, m_nRegCount, m_nRegInputStart, m_nRegInputCount);
}
void GEAOModbusClient::SetCoil(int nBitStart,int nBitCount,int nBitInputStart,int nBitInputCount)
{
    memset(m_oBitData,0,sizeof(m_oBitData));
    memset(m_oUserBitData,0,sizeof(m_oUserBitData));
    memset(m_oBitDataInput,0,sizeof(m_oBitDataInput));
    memset(m_oUserBitDataInput,0,sizeof(m_oUserBitDataInput));
    if(nBitCount>=MAX_EAO_REG_COUNT)
        nBitCount=24;
    if(nBitStart>=65535) nBitStart = 0;
    if(nBitInputStart>=65535)  nBitInputStart=0;
    if(nBitInputCount>=MAX_EAO_REG_COUNT)
        nBitInputCount=8;

    m_nBitInputStart = nBitInputStart;
    m_nBitInputCount = nBitInputCount;

    m_nBitStart = nBitStart;
    m_nBitCount = nBitCount;
	m_oLog.OnLogText(__FUNCTION__, (char*)"BitInput:%d/%d,BitOutput:%d/%d", m_nBitInputStart, m_nBitInputCount, m_nBitStart, m_nBitCount);
}
int GEAOModbusClient::GetCoilStart()
{
    return m_nBitStart;
}
int GEAOModbusClient::GetCoilCount()
{
    return m_nBitCount;
}
int GEAOModbusClient::GetRegStart()
{
    return m_nRegStart;
}
int GEAOModbusClient::GetRegCount()
{
    return m_nRegCount;
}
void GEAOModbusClient::OnRun()
{
	m_bFinishRequested = false;
	m_bFinished        = false;
#ifdef _WINDOWS
	m_oLog.OnLogText(__FUNCTION__,"GEAOModbusClient--->>>start....");
#endif
  OnDevStart();
  OnWiteData();
  while(1)
  {
      //uint16_t oRegData[8];
      //memset(oRegData,0,sizeof(oRegData));
      //OnRegisterDataRead(41088,4,oRegData);
      //std::cout<<"Reg:"<<oRegData[0]<<","<<oRegData[1]<<","<<oRegData[2]<<","<<oRegData[3]<<std::endl;
      if(CheckFinish())
          break;
      
      if(m_pCTX != NULL)
      {    
        OnReadData();
        OnWiteData();
      }
      //else
      //     OnDevStart();
	#ifdef _WINDOWS
	  Sleep(m_nReadInterval);
	#else
    usleep(m_nReadInterval*1000);/* 单位是微秒（百万分之一秒）；    */
	#endif
  }
  memset(m_oRegDataWrite,0,sizeof(m_oRegDataWrite));
  memset(m_oBitDataWrite,0,sizeof(m_oBitDataWrite));
  OnWiteData();
  SetFinish();

  m_oLog.OnLogText(__FUNCTION__,"GEAOModbusClient--->>>finish....");
}

int GEAOModbusClient::OnDevStart()
{
	if (m_pCTX != NULL)
		return 1;
    if(m_nDataBit>0)
        m_pCTX = modbus_new_rtu(m_strDevAddr.c_str(),m_nDevPort,m_nParity,m_nDataBit,m_nStopBit);
    else
        m_pCTX = modbus_new_tcp(m_strDevAddr.c_str(),m_nDevPort);
	if (m_pCTX == NULL)                /* 使用UART1,对应的设备描述符为ttyS1 */
	{
    	fprintf(stderr, "Unable to allocate libmodbus contex\n");
    	m_oLog.OnLogText(__FUNCTION__,"Unable to allocate libmodbus contex[%s:%d]",m_strDevAddr.c_str(),m_nDevPort);
        modbus_free(m_pCTX);
        m_pCTX  =NULL;
		OnDataReadError(-1, errno);
    	return -1;
	}
	//https://blog.csdn.net/yoyo18520/article/details/79113700
#ifdef _DEBUG
	modbus_set_debug(m_pCTX, 1);      /* 设置1可看到调试信息 */
#else
	modbus_set_debug(m_pCTX, 0);      /* 设置1可看到调试信息 */
#endif
	modbus_set_slave(m_pCTX, m_nSlaveID);      /* 设置slave ID */
	
	if (modbus_connect(m_pCTX) == -1) /* 等待连接设备 */
	{
		m_oLog.OnLogText(__FUNCTION__,"Connection[%s:%d] failed,%s",m_strDevAddr.c_str(),m_nDevPort,modbus_strerror(errno));
        modbus_free(m_pCTX);
        m_pCTX  =NULL;
		OnDataReadError(-2, errno);
        return -2;
	}
	//设置超时时间为200ms
	modbus_set_byte_timeout(m_pCTX, 3, 200000);
	modbus_set_response_timeout(m_pCTX, 3, 200000);
	m_oLog.OnLogText(__FUNCTION__,"Connection[%s:%d] success",m_strDevAddr.c_str(),m_nDevPort);
	OnDataReadError(9999, m_nDevPort);
	return 1;
}
void GEAOModbusClient::OnDevStop()
{
    if(m_pCTX != NULL)
    {
        modbus_close(m_pCTX); /* 关闭modbus连接 */
        modbus_free(m_pCTX);   /* 释放modbus资源，使用完libmodbus需要释放掉 */
        m_pCTX = NULL;
    }
}
void GEAOModbusClient::SetDataReadCallbackReg(void* pUserParam,PFEAORegRead fn,int nAddr,int nCount)
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);

    m_pUserParam = pUserParam;
	memset(m_oRegData,0,sizeof(m_oRegData));
    memset(m_oRegDataInput,0,sizeof(m_oRegDataInput));
    m_pfnRegReader = fn;
	if(nAddr>=0)m_nRegStart = nAddr;
	if(nCount>=0)m_nRegCount = nCount;
}
void GEAOModbusClient::SetDataReadCallbackBit(void* pUserParam,PFEAOBitRead  fn,int nAddr,int nCount)
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);

    m_pUserParam = pUserParam;
	memset(m_oBitData,0,sizeof(m_oBitData));
    memset(m_oBitDataInput,0,sizeof(m_oBitDataInput));
    m_pfnBitReader = fn;
	m_nBitStart = nAddr;
	m_nBitCount = nCount;
}
void GEAOModbusClient::SetDataReadCallbackRegInput(void* pUserParam,PFEAORegReadInput fn,int nAddr,int nCount)
{
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);

    m_pUserParam = pUserParam;
    memset(m_oRegData,0,sizeof(m_oRegData));
    memset(m_oRegDataInput,0,sizeof(m_oRegDataInput));
    m_pfnRegReaderInput = fn;
    m_nRegStart = nAddr;
    m_nRegCount = nCount;
}
void GEAOModbusClient::SetDataReadCallbackBitInput(void* pUserParam,PFEAOBitReadInput  fn,int nAddr,int nCount)
{
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);

    m_pUserParam = pUserParam;
    memset(m_oBitData,0,sizeof(m_oBitData));
    memset(m_oBitDataInput,0,sizeof(m_oBitDataInput));
    m_pfnBitReaderInput = fn;
    m_nBitStart = nAddr;
    m_nBitCount = nCount;
}
int GEAOModbusClient::OnRegisterDataRead(int nRegStart,int nRegCount,uint16_t* nRegData)
{
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);
    int                          nRet;
    if(m_pCTX==NULL)
        return -1;
    nRet = modbus_read_registers(m_pCTX, nRegStart, nRegCount, nRegData);
    if (nRet == -1)                   /* 读取保持寄存器的值，可读取多个连续输入保持寄存器 */
    {
        //--m_oLog.OnLogText(__FUNCTION__,"[%s:%d]Read Register[%d->%d]failed,%s.\n",m_strDevAddr.c_str(),m_nDevPort,nRegStart, nRegCount, modbus_strerror(errno));
        OnDataReadError(0, errno);
        return -2;
    }
    return nRegCount*2;
}
int GEAOModbusClient::OnRegisterValueRead(int nRegStart,uint16_t& nRegData)
{
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);
    int                          nRet,nRegCount;
    if(m_pCTX==NULL)
        return -1;
    nRegCount  =1;
    nRet = modbus_read_registers(m_pCTX, nRegStart, nRegCount,&nRegData);
    if (nRet == -1)                   /* 读取保持寄存器的值，可读取多个连续输入保持寄存器 */
    {
        //--m_oLog.OnLogText(__FUNCTION__,"[%s:%d]Read Register[%d->%d]failed,%s.\n",m_strDevAddr.c_str(),m_nDevPort,nRegStart, nRegCount, modbus_strerror(errno));
        OnDataReadError(0, errno);
        return -2;
    }
    return nRegCount*2;
}
int GEAOModbusClient::OnRegisterDataWrite(int nRegStart,int nRegCount,uint16_t* nRegData)
{
     std::unique_lock<std::mutex> lock(m_oMutexWriteData);
     if(nRegCount > 0 && nRegStart>=0)
        return modbus_write_registers(m_pCTX,nRegStart,nRegCount,nRegData);
    return 0;
}
int GEAOModbusClient::OnRegisterValueWrite(int nRegStart,uint16_t nRegData)
{
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);
    int                          nRegCount=1,nRet;

	if (nRegCount > 0 && nRegStart >= 0)
	{
		return  modbus_write_registers(m_pCTX, nRegStart, nRegCount, &nRegData);
		
	}
   return 0;
}
int	GEAOModbusClient::GetBitsData(int nStart, int nCount, uint8_t* oData)
{
    //std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	memcpy(oData,&m_oBitData[nStart], nCount);
	return nCount;
}
float GEAOModbusClient::GetXINJIERegData(int nRegStart)
{
	float fValue=0.0;
	unsigned char* sValue = (unsigned char*)&fValue;
	if (nRegStart >= 41088)
		nRegStart -= 41088;
	if (nRegStart < 0 || (nRegStart* 2) >= MAX_EAO_REG_COUNT)
		return fValue;

	sValue[0] = m_oRegData[nRegStart*2-1] & 0x00FF;
	sValue[1] = (m_oRegData[nRegStart*2-1] & 0xFF00)>>8;
	sValue[2] = m_oRegData[nRegStart*2+0] & 0x00FF;
	sValue[3] = (m_oRegData[nRegStart*2+0] & 0xFF00)>>8;
	return fValue;
}
int	GEAOModbusClient::SetXINJIERegData(int nRegStart, float fValue)
{
	unsigned char* sValue = (unsigned char*)&fValue;
	if (nRegStart < 0 || (nRegStart * 2) >= MAX_EAO_REG_COUNT)
		return -1;

	return modbus_write_registers(m_pCTX, 41088+nRegStart*2-1, 2, (uint16_t*)sValue);
}
uint16_t* GEAOModbusClient::GetLastDataRegister(int nStart)
{
	if(nStart<0 || nStart>MAX_EAO_REG_COUNT)
		nStart=0;
	return &m_oUserRegData[nStart];
}
uint8_t* GEAOModbusClient::GetLastDataBit(int nStart)
{
	if (nStart<0 || nStart>MAX_EAO_REG_COUNT)
		nStart = 0;
	return &m_oUserBitData[nStart];
}
void GEAOModbusClient::OnReadData()
{
    int nRet,i,iDataCount,iRegStart;
	//=============================================
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	m_strErrorText[0] = 0;
	m_nErrorCode = 0;
	//m_oLog.OnLogText(__FUNCTION__, "[%s:%d]Bit[%d->%d]Reg[%d->%d]", m_strDevAddr.c_str(), m_nDevPort, m_nBitStart, m_nBitCount ,m_nRegStart,m_nRegCount);
	OnBeforeReadData();
	//=============================================
	if(m_nRegCount>0)
	{
		/*

		  读取输入寄存器的值，可读取多个连续输入输入寄存器
		  modbus_t *ctx：Modbus实例
		  int addr：输入地址
		  int nb：读取输入寄存器的个数
		  uint8_t *dest：传出的寄存器值

		*/
		iDataCount = 0;
		if(m_nRegCount<=120)
			nRet = modbus_read_registers(m_pCTX, m_nRegStart, m_nRegCount, m_oRegData);
		else
		{
			iRegStart = m_nRegStart; nRet = 0;
			for (i = 0; i < m_nRegCount; i += 120)
			{
				iDataCount = m_nRegCount - i;
				if (iDataCount > 120)iDataCount = 120;
				nRet += modbus_read_registers(m_pCTX, iRegStart, iDataCount, &m_oRegData[i]);
				iRegStart += iDataCount;
			}
			
		}
		iDataCount = 0;
        if (nRet>=0)                   /* 读取保持寄存器的值，可读取多个连续输入保持寄存器 */
        {
			OnDataReadRegProcesser(m_nRegStart,m_nRegCount,(uint16_t*)m_oRegData);
			if(m_pfnRegReader!=NULL)
				(m_pfnRegReader)(m_pUserParam,m_nSlaveID,m_nRegStart,m_nRegCount,m_oRegData);
			for(i=0;i<m_nRegCount;i++)
			{
				if(m_oUserRegData[i]!=m_oRegData[i])
				{
					OnRegChanged(m_nRegStart+i,m_oUserRegData[i],m_oRegData[i],&m_oRegData[i]);
					m_oUserRegData[i] = m_oRegData[i];
					iDataCount++;
				}
			}  
			if ((READ_DATA_CLEAR_REG & m_nWriteDataKeep)>0 && iDataCount>0)
			{
				memset(m_oRegData, 0, sizeof(m_oRegData));
				modbus_write_registers(m_pCTX, m_nRegStart, m_nRegCount, m_oRegData);
			}
		}
		else OnDataReadError(0, errno);
		if (nRet < 0)
		{
			m_oLog.OnLogText(__FUNCTION__, (char*)"modbus_read_registers failed.[%d->%d][errno:%d]%s", m_nRegStart, m_nRegCount, errno, modbus_strerror(errno));
		}
    }
	
    if(m_nRegInputStart >= 0 && m_nRegInputCount>0)
    {
        nRet = modbus_read_input_registers(m_pCTX, m_nRegInputStart, m_nRegInputCount, m_oRegDataInput);
		//m_oLog.OnLogText(__FUNCTION__, "[%s:%d]ReadBit[%d->%d][%02X %02X %02X %02X]\n", m_strDevAddr.c_str(), m_nDevPort, m_nRegInputStart, m_nRegInputCount, m_oRegDataInput[0], m_oRegDataInput[1], m_oRegDataInput[2], m_oRegDataInput[3]);
        if (nRet == -1)                   /* 读取保持寄存器的值，可读取多个连续输入保持寄存器 */
        {
			OnDataReadRegProcesserInput(m_nRegInputStart,m_nRegInputCount,(uint16_t*)m_oRegDataInput);
			if(m_pfnRegReaderInput!=NULL)
				(m_pfnRegReaderInput)(m_pUserParam,m_nSlaveID,m_nRegInputStart,m_nRegInputCount,m_oRegDataInput);
			for(i=0;i<m_nRegInputCount;i++)
			{
				if(m_oUserRegDataInput[i]!=m_oRegDataInput[i])
				{
					OnRegChangedInput(m_nRegInputStart+i,m_oUserRegDataInput[i],m_oRegDataInput[i], &m_oRegDataInput[i]);
					m_oUserRegDataInput[i] = m_oRegDataInput[i];
				}
			}
        }
        else
			OnDataReadError(1, errno);
    }
	if(m_nBitCount>0)
	{
        /* 
          读取线圈状态，可读取多个连续线圈的状态
          modbus_t *ctx：Modbus实例
          int addr: 线圈地址
          int nb：读取线圈的个数
          uint8_t *dest: 传出的状态值
         
		 */
        //modbus_read_bits
		iDataCount = 0;
        nRet = modbus_read_bits(m_pCTX ,m_nBitStart,m_nBitCount,m_oBitData);
		//m_oLog.OnLogText(__FUNCTION__, "[%s:%d]ReadBit[%d->%d][%d][%02X %02X %02X %02X]", m_strDevAddr.c_str(), m_nDevPort, m_nBitStart, m_nBitCount, nRet, m_oBitData[0], m_oBitData[1], m_oBitData[2], m_oBitData[3]);
		if (nRet >= 0)
		{
            OnDataReadBitProcesser(m_nBitStart,m_nBitCount,(uint8_t*)m_oBitData);
            if(m_pfnBitReader!=NULL)
                (m_pfnBitReader)(m_pUserParam,m_nSlaveID,m_nBitStart,m_nBitCount,m_oBitData);
            for(i= 0;i<m_nBitCount;i++)
            {
                if(m_oUserBitData[i]!=m_oBitData[i])
                {
                    OnBitChanged(m_nBitStart+i,m_oUserBitData[i],m_oBitData[i],&m_oBitData[i]);
                    m_oUserBitData[i] = m_oBitData[i];
					iDataCount++;
                }
            }
			if ((READ_DATA_CLEAR_BIT & m_nWriteDataKeep)>0 && iDataCount>0)
			{
				memset(m_oBitData,0,sizeof(m_oBitData));
				modbus_write_bits(m_pCTX, m_nBitStart, m_nBitCount, m_oBitData);

				//--@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
				//--@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
				//单独南京调试2023-03-28
				//m_oBitData[0] = 1;
				//m_oBitData[2] = 1;
				//modbus_write_bits(m_pCTX, m_nBitStart, 2, m_oBitData);
				//--@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
				//--@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
			}
		}
		else
		{
			m_oLog.OnLogText(__FUNCTION__, "[%s:%d]ReadBit[%d->%d][nRet:%d]%d,%s", m_strDevAddr.c_str(), m_nDevPort, m_nBitStart, m_nBitCount,nRet, errno, modbus_strerror(errno));
			OnDataReadError(2, errno);
		}
	}
    if(m_nBitInputStart>=0 && m_nBitInputCount>0)
    {
        nRet = modbus_read_input_bits(m_pCTX ,m_nBitInputStart,m_nBitInputCount,m_oBitDataInput);
		//m_oLog.OnLogText(__FUNCTION__, "[%s:%d]InputBit[%d->%d][%d][%02X %02X %02X %02X]", m_strDevAddr.c_str(), m_nDevPort, m_nBitInputStart, m_nBitInputCount, nRet, m_oBitDataInput[0], m_oBitDataInput[1], m_oBitDataInput[2], m_oBitDataInput[3]);
		if (nRet >= 0) 
		{ 
            OnDataReadBitProcesserInput(m_nBitInputStart,m_nBitInputCount,(uint8_t*)m_oBitDataInput);
            if(m_pfnBitReaderInput!=NULL)
                (m_pfnBitReaderInput)(m_pUserParam,m_nSlaveID,m_nBitInputStart,m_nBitInputCount,m_oBitDataInput);
            for(i=0;i<m_nBitInputCount;i++)
            {
                if(m_oUserBitDataInput[i]!=m_oBitDataInput[i])
                {
                    OnBitChangedInput(m_nBitInputStart+i,m_oUserBitDataInput[i],m_oBitDataInput[i],&m_oBitDataInput[i]);
                    m_oUserBitDataInput[i] = m_oBitDataInput[i];
                }
            }
		}
		else	OnDataReadError(3, errno);
    }
	OnWiteUserDeplayData();/* Create by jetleex 2023-07-29看看是否有延迟要写的 */
}
void GEAOModbusClient::OnWiteData()
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	/*
	static DWORD dwUserTime = 0;
	static DWORD iHeartbeat = 0;
	if ((GetTickCount() - dwUserTime) >= 1000)
	{
		m_oRegDataWrite[0] = iHeartbeat;
		modbus_write_registers(m_pCTX, 350, 1, &m_oRegDataWrite[0]);
		dwUserTime = GetTickCount(); if (iHeartbeat == 0)iHeartbeat = 1; else iHeartbeat = 0;
	}
	*/
	if (m_fnRegWriteBefore != NULL)
		(m_fnRegWriteBefore)(m_pUserParam, m_nSlaveID, m_nDataWriteStart, m_nDataWriteCount, m_oRegDataWrite);

	if ((m_nWriteDataKeep & WRITE_DATA_KEEP_REG)==0)
	{
		if (m_nDataWriteStart >= 0 && m_nDataWriteCount > 0 && m_nDataWriteCount < MAX_EAO_REG_COUNT)
		{
			m_oLog.OnLogText(__FUNCTION__, "[%s:%d]Register[%d->%d][%d,%d,%d,%d]", m_strDevAddr.c_str(), m_nDevPort, m_nDataWriteStart, m_nDataWriteCount,m_oRegDataWrite[m_nDataWriteStart+0], m_oRegDataWrite[m_nDataWriteStart + 1], m_oRegDataWrite[m_nDataWriteStart + 2], m_oRegDataWrite[m_nDataWriteStart + 3]);
			modbus_write_registers(m_pCTX, m_nDataWriteStart, m_nDataWriteCount, &m_oRegDataWrite[m_nDataWriteStart]);
			m_nDataWriteCount = -1;
		}
	}
	else
	{
		if (m_nDataWriteStart >= 0 && m_nDataWriteCount > 0 && m_nDataWriteCount < MAX_EAO_REG_COUNT)
		{
			m_oLog.OnLogText(__FUNCTION__, "[%s:%d]Register[%d->%d][%d,%d,%d,%d]", m_strDevAddr.c_str(), m_nDevPort, m_nDataWriteStart, m_nDataWriteCount, m_oRegDataWrite[m_nDataWriteStart + 0], m_oRegDataWrite[m_nDataWriteStart + 1], m_oRegDataWrite[m_nDataWriteStart + 2], m_oRegDataWrite[m_nDataWriteStart + 3]);
			modbus_write_registers(m_pCTX, m_nRegStart, m_nRegCount,&m_oRegDataWrite[m_nDataWriteStart]);
		}
	}
	if (m_fnBitWriteBefore != NULL)
		(m_fnBitWriteBefore)(m_pUserParam, m_nSlaveID, m_nBitDataWriteStart, m_nBitDataWriteCount, m_oBitDataWrite);

	if ((m_nWriteDataKeep & WRITE_DATA_KEEP_BIT)==0)
	{
		if (m_nBitDataWriteStart >= 0 && m_nBitDataWriteCount > 0 && m_nBitDataWriteCount < MAX_EAO_REG_COUNT)
		{
			m_oLog.OnLogText(__FUNCTION__, "[%s:%d]Bits[%d->%d][%d,%d,%d,%d]", m_strDevAddr.c_str(), m_nDevPort, m_nBitDataWriteStart, m_nBitDataWriteCount, m_oBitDataWrite[m_nBitDataWriteStart + 0], m_oBitDataWrite[m_nBitDataWriteStart + 1], m_oBitDataWrite[m_nBitDataWriteStart + 2], m_oBitDataWrite[m_nBitDataWriteStart+3]);
			modbus_write_bits(m_pCTX, m_nBitDataWriteStart, m_nBitDataWriteCount, (uint8_t*)&m_oBitDataWrite[m_nBitDataWriteStart]);
			m_nBitDataWriteCount = -1;
		}
	}
	else
	{
		if (m_nBitDataWriteStart >= 0 && m_nBitDataWriteCount > 0 && m_nBitDataWriteCount < MAX_EAO_REG_COUNT)
		{
			m_oLog.OnLogText(__FUNCTION__, "[%s:%d]Bits[%d->%d][%d,%d,%d,%d]", m_strDevAddr.c_str(), m_nDevPort, m_nBitDataWriteStart, m_nBitDataWriteCount, m_oBitDataWrite[m_nBitDataWriteStart + 0], m_oBitDataWrite[m_nBitDataWriteStart + 1], m_oBitDataWrite[m_nBitDataWriteStart + 2], m_oBitDataWrite[m_nBitDataWriteStart + 3]);
			modbus_write_bits(m_pCTX, m_nBitDataWriteStart, m_nBitDataWriteCount, (uint8_t*)&m_oBitDataWrite[m_nBitDataWriteStart]);
		}
	}
}
bool GEAOModbusClient::CheckWriteData()
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	return (bool)(m_nDataWriteCount >  0) ||((bool)m_nBitDataWriteCount>0);	
}
void GEAOModbusClient::RequestWriteRegValue(int nRegister,uint16_t nVal)
{
	 std::unique_lock<std::mutex> lock(m_oMutexWriteData);
     if(nRegister<0 || nRegister>=MAX_EAO_REG_COUNT)
         return;
    m_nDataWriteStart = nRegister;
    m_nDataWriteCount = 1;
    memcpy(&m_oRegDataWrite[nRegister],&nVal,sizeof(uint16_t));
	m_oLog.OnLogText(__FUNCTION__, (char*)"nRegister:%d,nVal:%d", nRegister, nVal);

//std::cout << "RequestWriteRegValue, start:"<< m_nDataWriteStart <<",Count:"<<m_nDataWriteCount<<",val:"<<m_oRegDataWrite[m_nDataWriteStart]<< std::endl;
}
void GEAOModbusClient::RequestWriteRegData(int nRegStart,int nRegCount,unsigned char* sData)
{
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);
    
    if(nRegStart<0 || nRegStart>MAX_EAO_REG_COUNT)return;
    if(nRegCount>=MAX_EAO_REG_COUNT || nRegCount<=0)return;	
    if((nRegStart+nRegCount)>=MAX_EAO_REG_COUNT)
        return;

    m_nDataWriteStart = nRegStart;	
    m_nDataWriteCount = nRegCount;
    memcpy(&m_oRegDataWrite[nRegStart],sData,nRegCount*sizeof(uint16_t));
}
void GEAOModbusClient::RequestWriteRegValueX(int nRegister, uint16_t nVal)
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	ODRequestWriteRegValueX(nRegister, nVal);
}
void GEAOModbusClient::ODRequestWriteRegValueX(int nRegister, uint16_t nVal, char* sUserText)
{
	if (nRegister < 0 || nRegister >= MAX_EAO_REG_COUNT)return;
	if (m_pCTX != NULL)
	{
		int		 nRet;

		nRet = modbus_write_registers(m_pCTX, nRegister, 1, &nVal);
		if(sUserText==NULL)
			m_oLog.OnLogText(__FUNCTION__, (char*)"Write[0x%04X],Ret:%d,nRegister:%d", nVal, nRet, nRegister);
		else
			m_oLog.OnLogText(sUserText, (char*)"Write[0x%04X],Ret:%d,nRegister:%d", nVal, nRet, nRegister);

	}
	return ;
}
void GEAOModbusClient::RequestWriteBitValueX(int nRegister, uint8_t nVal)
{
	 std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	 ODRequestWriteBitValueX(nRegister, nVal);
}
void GEAOModbusClient::ODRequestWriteBitValueX(int nRegister, uint8_t nVal)
{
     //if(nRegister<0 || nRegister>=MAX_EAO_REG_COUNT)return;
	 if (m_pCTX != NULL)
	 {
		 int nRet;
		 nRet = modbus_write_bits(m_pCTX, nRegister, 1, &nVal);
		 m_oLog.OnLogText(__FUNCTION__, (char*)"[Ret:%d]Start:%d,nVal:%d", nRet, nRegister, nVal);
	 }
}
void GEAOModbusClient::RequestWriteRegDataX(int nBitStart, int nBitCount, unsigned char* sData)
{
	 std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	 ODRequestWriteRegDataX(nBitStart, nBitCount, sData);
}
void GEAOModbusClient::ODRequestWriteRegDataX(int nBitStart, int nBitCount, unsigned char* sData, char* sUserText)
{
     //if(nBitStart <0 || nBitStart >=MAX_EAO_REG_COUNT)return;
	 if (m_pCTX != NULL)
	 {
		 char	sInfo[80];
		 int	nRet,n;

		 nRet = modbus_write_registers(m_pCTX, nBitStart, nBitCount, (uint16_t*)sData);
		 
		 memset(sInfo,0,sizeof(sInfo));
		 for (n = 0; n < nBitCount ; n++)
		 {
			 if (n >= 8)break;
			 sprintf(&sInfo[n*3],"%02X ",sData[n]);
		 }
		 if(sUserText==NULL)
		 m_oLog.OnLogText(__FUNCTION__, (char*)"[Ret:%d]Start:%d,Count:%d,Val:%s", nRet, nBitStart, nBitCount, sInfo);
		 else
		 m_oLog.OnLogText(sUserText, (char*)"[Ret:%d]Start:%d,Count:%d,Val:%s", nRet, nBitStart, nBitCount, sInfo);
	 }
}
void GEAOModbusClient::RequestWriteBitValue(int nBitStart, uint8_t nVal)
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	if (nBitStart < 0 || nBitStart >= MAX_EAO_REG_COUNT)return;
	
	m_nBitDataWriteStart = nBitStart;
	m_nBitDataWriteCount = 1;
	memcpy(&m_oBitDataWrite[nBitStart], &nVal, 1);
	
}
void GEAOModbusClient::RequestWriteBitDataX(int nBitStart, int nBitCount, uint8_t* sData)
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	ODRequestWriteBitDataX(nBitStart, nBitCount, sData);
}
void GEAOModbusClient::ODRequestWriteBitDataX(int nBitStart, int nBitCount, uint8_t* sData)
{
	if (nBitStart < 0 || nBitStart >= MAX_EAO_REG_COUNT)return;
	if (m_pCTX != NULL)
	{
		char	sInfo[80];
		int	nRet, n;

		nRet = modbus_write_bits(m_pCTX, nBitStart, nBitCount, sData);

		memset(sInfo, 0, sizeof(sInfo));
		for (n = 0; n < nBitCount; n++)
		{
			if (n >= 8)break;
			sprintf(&sInfo[n * 3], "%02X ", sData[n]);
		}
		m_oLog.OnLogText(__FUNCTION__, (char*)"[Ret:%d]Start:%d,Count:%d,Val:%s", nRet, nBitStart, nBitCount, sInfo);
	}
}
void GEAOModbusClient::RequestWriteBitData(int nBitStart,int nBitCount,uint8_t* sData)
{
    std::unique_lock<std::mutex> lock(m_oMutexWriteData);
    
    if(nBitStart<0 || nBitStart>=MAX_EAO_REG_COUNT)return;
    if(nBitCount>=MAX_EAO_REG_COUNT || nBitCount<=0)return;	
    if((nBitStart+nBitCount)>=MAX_EAO_REG_COUNT )return;
    m_nBitDataWriteStart = nBitStart;	
    m_nBitDataWriteCount = nBitCount;
    memcpy(&m_oBitDataWrite[nBitStart],sData,nBitCount);
}
void GEAOModbusClient::RequestFinish()
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);
    m_bFinishRequested = true;
}

bool GEAOModbusClient::CheckFinish()
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);
    return m_bFinishRequested;
}

void GEAOModbusClient::SetFinish()
{
    std::unique_lock<std::mutex> lock(m_oMutexFinish);
    m_bFinished = true;
}

bool GEAOModbusClient::isFinished()
{
   std:: unique_lock<std::mutex> lock(m_oMutexFinish);
   return m_bFinished;
}	
void GEAOModbusClient::OnWaitFinish(int nWaitTimeout)
{
	double dblTime = GMRCSystemLog::OnTickCount() + nWaitTimeout;
	RequestFinish();
	for (int n = 0; n < (nWaitTimeout / 100 + 5); n++)
	{
		if (isFinished() || GMRCSystemLog::OnTickCount() >= dblTime)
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
void GEAOModbusClient::DevReady()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	if (m_pThreadHandle != NULL)
	{
		m_hThreadHandle = m_pThreadHandle->native_handle();
		m_nThreadID = m_pThreadHandle->get_id();
	}
}
void GEAOModbusClient::OnWiteUserDeplayData()
{
	std::unique_lock<std::mutex>	lock(m_oMutexDelayWriteData);
	uint16_t						oValue;
	uint8_t							xCoil;
	double							dblTime = GMRCSystemLog::OnTickCount();
	int								nRet,iCount = 0;

	if (m_pCTX == NULL || m_nDelayDataWritePause>0)return;
	for (int i = 0; i < MAX_EAO_REG_COUNT; i++)
	{
		if (m_oNextUserDataWrite[i].dblTime > dblTime || m_oNextUserDataWrite[i].dblTime < 1000)
			continue;
		switch (m_oNextUserDataWrite[i].cDataKind)
		{
		case EAO_DATA_KIND_BIT:
		{
			xCoil = 0;
			if (m_oNextUserDataWrite[i].xValue)	xCoil = 1;
			
			nRet = modbus_write_bits(m_pCTX, m_oNextUserDataWrite[i].nRegisterAddr, 1, &xCoil);
			m_oNextUserDataWrite[i].cDataKind = 0;//不要再写了
			m_oNextUserDataWrite[i].dblTime = 0;
			iCount++;
			//m_oLog.OnLogText(__FUNCTION__, (char*)"[Ret:%d]Coil Start:%d,nVal:0x%04X", nRet, m_oNextUserDataWrite[i].nRegisterAddr, xCoil);
		}break;
		case EAO_DATA_KIND_REG:
		{
			oValue = (uint16_t)m_oNextUserDataWrite[i].xValue;

			nRet = modbus_write_registers(m_pCTX, m_oNextUserDataWrite[i].nRegisterAddr, m_oNextUserDataWrite[i].nRegisterCount, (uint16_t*)&m_oNextUserDataWrite[i].xValue);
			m_oNextUserDataWrite[i].cDataKind = 0;//不要再写了
			m_oNextUserDataWrite[i].dblTime = 0;
			iCount++;
			if(m_oNextUserDataWrite[i].nRegisterAddr!= m_nHeartbeatRegister)//不记录心跳
				m_oLog.OnLogText(__FUNCTION__, (char*)"[Ret:%d]Regi Start:%d,nVal:0x%04X", nRet, m_oNextUserDataWrite[i].nRegisterAddr, m_oNextUserDataWrite[i].xValue);
		}break;
		default:continue;
		}
	}
	m_nDelayDataWriteCount -= iCount;
}
int GEAOModbusClient::DevInit(GBaseIni& oUserConfig, std::string strAppName)
{
	char																strMBNetAddr[200];
	char																strMBNetPort[40];
	char																strMBNetTime[40];
	char																strMBNetSlaveID[40];

	
	if (strAppName.size() < 1)
		strAppName = "System";
	memset(strMBNetAddr, 0, sizeof(strMBNetAddr));
	memset(strMBNetPort, 0, sizeof(strMBNetPort));
	memset(strMBNetTime, 0, sizeof(strMBNetTime));
	memset(strMBNetSlaveID, 0, sizeof(strMBNetSlaveID));

	oUserConfig.iniGetString(strAppName.data(), "MBNetAddr", strMBNetAddr, sizeof(strMBNetAddr), "192.168.1.103");
	oUserConfig.iniGetString(strAppName.data(), "MBNetPort", strMBNetPort, sizeof(strMBNetPort), "502");
	oUserConfig.iniGetString(strAppName.data(), "MBNetReadInterval", strMBNetTime, sizeof(strMBNetTime), "200");
	oUserConfig.iniGetString(strAppName.data(), "MBNetSlaveID", strMBNetSlaveID, sizeof(strMBNetSlaveID), "1");

	m_nReadInterval = atoi(strMBNetTime);
	m_nSlaveID = atoi(strMBNetSlaveID);
	m_strDevAddr = strMBNetAddr;
	m_nDevPort = atoi(strMBNetPort);
	//====================================================================================================
	m_nParity = oUserConfig.iniGetInt(strAppName.data(), "MBRtuParity", (int)'N');
	m_nDataBit = oUserConfig.iniGetInt(strAppName.data(), "MBRtuDataBit", -8);
	m_nStopBit = oUserConfig.iniGetInt(strAppName.data(), "MBRtuStopBit", 1);


	m_nWriteDataKeep = oUserConfig.iniGetInt(strAppName.data(), "MBWriteDataKeep", 0);
	m_nHeartbeatRegister = oUserConfig.iniGetInt(strAppName.data(), "HeartbeatRegister", 352);

	SetCoil(oUserConfig.iniGetInt(strAppName.data(), "MBBitStart", 0), oUserConfig.iniGetInt(strAppName.data(), "MBBitCount", 8),
		oUserConfig.iniGetInt(strAppName.data(), "MBBitInputStart", -1), oUserConfig.iniGetInt(strAppName.data(), "MBBitInputCount", -1));
	SetRegister(oUserConfig.iniGetInt(strAppName.data(), "MBRegStart", 0), oUserConfig.iniGetInt(strAppName.data(), "MBRegCount", 4),
		oUserConfig.iniGetInt(strAppName.data(), "MBRegInputStart", -1), oUserConfig.iniGetInt(strAppName.data(), "MBRegInputCount", -1));
	memset(m_strErrorText, 0, sizeof(m_strErrorText));
	memset(m_strUserInfo, 0, sizeof(m_strUserInfo));
	return 1;
}
int GEAOModbusClient::DevInit(std::string strConfigFileName, std::string strAppName)
{
	GBaseIni oUserConfig(strConfigFileName.c_str());
	return DevInit(oUserConfig, strAppName);
}
int	GEAOModbusClient::RequestDevDelayDataWritePause(int n)
{
	std::unique_lock<std::mutex> lock(m_oMutexDelayWriteData);
	m_nDelayDataWritePause = n;
	return m_nDelayDataWritePause;
}
int	GEAOModbusClient::DevDelayDataWriteCreate(int nAddr, int nCount, double dblNextTime, int xValue, int nRegData)
{
	std::unique_lock<std::mutex> lock(m_oMutexDelayWriteData);
	return ODDevDelayDataWriteCreate(nAddr, nCount, dblNextTime, xValue, nRegData);
}
int	GEAOModbusClient::ODDevDelayDataWriteCreate(int nAddr, int nCount, double dblNextTime, int xValue, int nRegData)
{

	if (m_nDelayDataWriteCount < 0 || m_nDelayDataWriteCount >= MAX_EAO_REG_COUNT)
		m_nDelayDataWriteCount = 0;
	for (int i = 0; i < MAX_EAO_REG_COUNT; i++)
	{
		if (m_oNextUserDataWrite[i].cDataKind <= 0)
		{
			m_oNextUserDataWrite[i].nRegisterAddr = nAddr;
			m_oNextUserDataWrite[i].nRegisterCount = nCount;
			m_oNextUserDataWrite[i].dblTime = GMRCSystemLog::OnTickCount() + dblNextTime;
			m_oNextUserDataWrite[i].xValue = xValue;
			m_oNextUserDataWrite[i].xErrorCount = 0;
			m_oNextUserDataWrite[i].cDataKind = (unsigned char)nRegData;
			m_nDelayDataWriteCount++;
			return i;
		}
	}
	return -1;
}
char* GEAOModbusClient::GetTextHex(uint16_t oValue)
{
	static char sInfo[40];
	snprintf(sInfo, sizeof(sInfo), "%04X", oValue);
	return sInfo;
}
char* GEAOModbusClient::GetTextDec(uint16_t oValue)
{
	static char sInfo[40];
	snprintf(sInfo, sizeof(sInfo), "%d", oValue);
	return sInfo;
}
char* GEAOModbusClient::GetTextHex(uint8_t oValue)
{
	static char sInfo[40];
	snprintf(sInfo, sizeof(sInfo), "%02X", oValue);
	return sInfo;
}
char* GEAOModbusClient::GetTextDec(uint8_t oValue)
{
	static char sInfo[40];
	snprintf(sInfo, sizeof(sInfo), "% 2d", oValue);
	return sInfo;
}
int GEAOModbusClient::GetErrorCode()
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	return m_nErrorCode;
}
char* GEAOModbusClient::GetErrorText()
{
	std::unique_lock<std::mutex> lock(m_oMutexWriteData);
	return m_strErrorText;
}
bool GEAOModbusClient::isDeviceStateChanged(bool bClear)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	if (m_nDeviceStateChanged > 0)
	{
		if(bClear)
			m_nDeviceStateChanged = 0;
		return true;
	}
	return false;
}
int	GEAOModbusClient::GetDeviceState()
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	return m_nUserState;
}
int GEAOModbusClient::SetDeviceState(int nState)
{
	std::unique_lock<std::mutex> lock(m_oMutexFinish);
	if (m_nUserState == nState)
		m_nDeviceStateChanged = 0;
	else
		m_nDeviceStateChanged = 1;
	m_nUserState = nState;
	return m_nUserState;
}

void GEAOModbusClient::OnDataReadBitProcesser(int nAddr,int nCount,uint8_t* sData){}
void GEAOModbusClient::OnDataReadRegProcesser(int nAddr,int nCount,uint16_t* sData){}
void GEAOModbusClient::OnDataReadBitProcesserInput(int nAddr,int nCount,uint8_t* sData){}
void GEAOModbusClient::OnDataReadRegProcesserInput(int nAddr,int nCount,uint16_t* sData){}

void GEAOModbusClient::OnBitChangedInput(int nAddr,uint8_t oldValue,uint8_t newValue, unsigned char* sData){}
void GEAOModbusClient::OnBitChanged(int nAddr,uint8_t oldValue,uint8_t newValue, unsigned char* sData){}
void GEAOModbusClient::OnRegChanged(int nAddr,uint16_t oldValue,uint16_t newValue, uint16_t* sData){}
void GEAOModbusClient::OnRegChangedInput(int nAddr,uint16_t oldValue,uint16_t newValue, uint16_t* sData){}
void GEAOModbusClient::OnDataReadError(int nType,int nNum)
{
	if (m_fnErrorProc != NULL)
		(m_fnErrorProc)(m_pUserParam, m_nSlaveID,nType, nNum);
}
	
static const uint8_t EAOSoftJetLeeX__auchCRCHi[256] = {
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01,
	0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01,
	0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
	0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01,
	0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
	0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
	0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01,
	0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
	0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
	0x40
};
static const uint8_t EAOSoftJetLeeX__auchCRCLo[256] = 
{
	0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06, 0x07, 0xC7, 0x05, 0xC5, 0xC4,
	0x04, 0xCC, 0x0C, 0x0D, 0xCD, 0x0F, 0xCF, 0xCE, 0x0E, 0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09,
	0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9, 0x1B, 0xDB, 0xDA, 0x1A, 0x1E, 0xDE, 0xDF, 0x1F, 0xDD,
	0x1D, 0x1C, 0xDC, 0x14, 0xD4, 0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
	0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3, 0xF2, 0x32, 0x36, 0xF6, 0xF7,
	0x37, 0xF5, 0x35, 0x34, 0xF4, 0x3C, 0xFC, 0xFD, 0x3D, 0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A,
	0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 0x28, 0xE8, 0xE9, 0x29, 0xEB, 0x2B, 0x2A, 0xEA, 0xEE,
	0x2E, 0x2F, 0xEF, 0x2D, 0xED, 0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
	0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60, 0x61, 0xA1, 0x63, 0xA3, 0xA2,
	0x62, 0x66, 0xA6, 0xA7, 0x67, 0xA5, 0x65, 0x64, 0xA4, 0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F,
	0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 0x69, 0xA9, 0xA8, 0x68, 0x78, 0xB8, 0xB9, 0x79, 0xBB,
	0x7B, 0x7A, 0xBA, 0xBE, 0x7E, 0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
	0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71, 0x70, 0xB0, 0x50, 0x90, 0x91,
	0x51, 0x93, 0x53, 0x52, 0x92, 0x96, 0x56, 0x57, 0x97, 0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C,
	0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E, 0x5A, 0x9A, 0x9B, 0x5B, 0x99, 0x59, 0x58, 0x98, 0x88,
	0x48, 0x49, 0x89, 0x4B, 0x8B, 0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
	0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42, 0x43, 0x83, 0x41, 0x81, 0x80,
	0x40
};
uint16_t GEAOModbusClient::__CRC16(uint8_t *puchMsg, uint16_t usDataLen, uint8_t* puchCRCHi, uint8_t* puchCRCLo )
{
	uint8_t uchCRCHi = 0xFF;
	uint8_t uchCRCLo = 0xFF;
	uint8_t uIndex;
	int i = 0;
	uchCRCHi = 0xFF;
	uchCRCLo = 0xFF;
	for (; i < usDataLen; i++)
	{
		uIndex = uchCRCHi ^ puchMsg[i];
		uchCRCHi = uchCRCLo ^ EAOSoftJetLeeX__auchCRCHi[uIndex];
		uchCRCLo = EAOSoftJetLeeX__auchCRCLo[uIndex];
	}
	if (puchCRCHi != NULL)
		*puchCRCHi = uchCRCHi;
	if (puchCRCLo != NULL)
		*puchCRCLo = uchCRCLo;
	return (uint16_t)(((uint16_t)uchCRCHi << 8) | (uint16_t)uchCRCLo);
}
uint8_t GEAOModbusClient::__CaliSum(uint8_t *data, uint32_t len)
{
	uint32_t i;
	uint8_t ucCheck = 0;
	for (i = 0; i < len; i++) 
		ucCheck += *(data + i);
	return ucCheck;
}
