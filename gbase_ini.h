#ifndef __EAOSOFT_JETLEEX_LINUX_CONFIG_20200725_145678_HXX__
#define __EAOSOFT_JETLEEX_LINUX_CONFIG_20200725_145678_HXX__

/* 
很多人经常需要把代码分别在linux、windows上编译。在linux中gcc编译的时候，文件格式为utf-8无bom格式，
可是如果将文件拿到windows上，用vs编译的时候，发现各种报错，且都是不知道原因的错误，
这个时候就要考虑代码中注释部分含有中文汉字，导致的。废话不多说，直接说解决方案。

注释的时候，使用一下方案就可以解决这个问题了。

/ *(空格)注释的内容（空格）* /
Modify By JetLeeX 2021-02-06 14:04
 */
class GBaseIni
{
public:
	GBaseIni(const char *filename=NULL);
	~GBaseIni();


	char gFilename[400];
	char *gBuffer;
	int gBuflen;
	int iniFileLoad(const char *filename);
	/* 释放ini文件所占资源 */
	void iniFileFree();
	int FindSection(const char *section, char **sect1, char **sect2, char **cont1, char **cont2, char **nextsect);
	/* 获取字符串，不带引号 */
	int iniGetString(const char *section, const char *key, char *value, int size, const char *defvalue);


	/* 获取整数值 */
	int iniGetInt(const char *section, const char *key, int defvalue);
	/* 获取浮点数 */
	double iniGetDouble(const char *section, const char *key, double defvalue);
	int iniGetValue(const char *section, const char *key, char *value, int maxlen, const char *defvalue);
	/* 设置字符串：若value为NULL，则删除该key所在行，包括注释 */
	int iniSetString(const char *section, const char *key, const char *value);
	/* 设置整数值：base取值10、16、8，分别表示10、16、8进制，缺省为10进制 */
	int iniSetInt(const char *section, const char *key, int value, int base=10);
//	int iniGetIP(const char *section, const char *key, BasicHashTable *hashtable, int size, const char *defvalue);
public:
	static char *StrStrip(char *s);
	static int StriCmp(const char *s1, const char *s2);
	static void GetKeyValue(char *content, char **key, char **value);
	static int GetLine(char *buf, int buflen, char *content, char **rem1, char **rem2, char **nextline);
};
/* 

GBaseIni *configRead=new GBaseIni("test.ini");
 char *sect="general";
若文件中没有这个配置，则会自动生成
int x= configRead->iniGetInt(sect,"num" ,1);//整型数字的获取
char g_var_departcode[1024]={0};//字符串的获取
configRead->iniGetString(sect, "departcode", g_var_departcode, sizeof(g_var_departcode), "0");
delete configRead;


 */
 
#endif // __EAOSOFT_JETLEEX_LINUX_CONFIG_20200725_145678_HXX__