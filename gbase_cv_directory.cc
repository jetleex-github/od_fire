#include "stdafx.h"
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cstdio>

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <algorithm>

#include "gbase_cv_directory.h"

#if defined(WIN32) || defined(_WIN32)
	#ifndef _WINDOWS_
	#define WIN32_LEAN_AND_MEAN
	#include <windows.h>
	#undef WIN32_LEAN_AND_MEAN
	#endif
    #include <tchar.h>
#else
    #include <dirent.h>
#endif
int xcvDirectory::GetFilesCount(const std::string& path, std::vector<std::string>& strExt)
{
	return 0;
}
int xcvDirectory::GetFilesCountX(const std::string& path, std::vector<std::string>& strExt)
{
	return 1;
}
std::vector<std::string> xcvDirectory::GetListFiles( const std::string& path, const std::string & exten, bool addPath )
{
    std::vector<std::string> list;
    list.clear();
#if defined(WIN32) || defined(_WIN32)
	std::string path_f = path + "\\" + exten;
#else
	std::string path_f = path + "/" + exten;
#endif
    #ifdef WIN32
    	#ifdef HAVE_WINRT
        WIN32_FIND_DATAW FindFileData;
    	#else
        WIN32_FIND_DATAA FindFileData;
    	#endif
    HANDLE hFind;

    	#ifdef HAVE_WINRT
        wchar_t wpath[MAX_PATH];
        size_t copied = mbstowcs(wpath, path_f.c_str(), MAX_PATH);
        CV_Assert((copied != MAX_PATH) && (copied != (size_t)-1));
        hFind = FindFirstFileExW(wpath, FindExInfoStandard, &FindFileData, FindExSearchNameMatch, NULL, 0);
    	#else
        hFind = FindFirstFileA((LPCSTR)path_f.c_str(), &FindFileData);
    	#endif
        if (hFind == INVALID_HANDLE_VALUE)
        {
            return list;
        }
        else
        {
            do
            {
				/*
                if (FindFileData.dwFileAttributes == FILE_ATTRIBUTE_NORMAL  ||
                    FindFileData.dwFileAttributes == FILE_ATTRIBUTE_ARCHIVE ||
                    FindFileData.dwFileAttributes == FILE_ATTRIBUTE_HIDDEN  ||
                    FindFileData.dwFileAttributes == FILE_ATTRIBUTE_SYSTEM  ||
                    FindFileData.dwFileAttributes == FILE_ATTRIBUTE_READONLY)
					*/
                if (FindFileData.dwFileAttributes & FILE_ATTRIBUTE_NORMAL  ||
                    FindFileData.dwFileAttributes & FILE_ATTRIBUTE_ARCHIVE ||
                    FindFileData.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN  ||
                    FindFileData.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM  ||
                    FindFileData.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
                {
                    char* fname;
                		#ifdef HAVE_WINRT
                    char fname_tmp[MAX_PATH] = {0};
                    size_t copied = wcstombs(fname_tmp, FindFileData.cFileName, MAX_PATH);
                    CV_Assert((copied != MAX_PATH) && (copied != (size_t)-1));
                    fname = fname_tmp;
                		#else
                    fname = FindFileData.cFileName;
               			#endif
                    if (addPath)
											#if defined(WIN32) || defined(_WIN32)
											list.push_back(path + "\\" + std::string(fname));
											#else
											list.push_back(path + "/" + std::string(fname));
											#endif
								else
                        list.push_back(std::string(fname));
                }
            }
        		#ifdef HAVE_WINRT
            while(FindNextFileW(hFind, &FindFileData));
        		#else
            while(FindNextFileA(hFind, &FindFileData));
        		#endif
            FindClose(hFind);
        }
    #else
        //(void)addPath;
        DIR *dp;
        struct dirent *dirp;
        if((dp = opendir(path.c_str())) == NULL)
        {
						std::cout << "path:" << path <<", opendir failed "<< std::endl;
            return list;
        }
				//std::cout << "path:" << path <<",DIR:"<<dp<<",opendir success "<< std::endl;
        while ((dirp = readdir(dp)) != NULL)
        {
        		//std::cout << "dirp->type:" << dirp->d_type <<",name:"<<dirp->d_name<< std::endl;
            if (dirp->d_type == DT_REG)
            {
            	std::string sxFileName  = static_cast<std::string>(dirp->d_name);
            	//std::cout << "sxFileName:" << sxFileName<<",exten:"<<exten<< std::endl;	
              if (exten.compare("*") == 0)
              {
              	if (addPath)
									#if defined(WIN32) || defined(_WIN32)
									list.push_back(path + "\\" + sxFileName);
									#else
									list.push_back(path + "/" + sxFileName);
									#endif
								else
              	    list.push_back(sxFileName);
              	std::cout << "*:" << sxFileName<<",exten:"<<exten<< std::endl;	    
              }	    
              else
              {
          	    if (std::string(dirp->d_name).find(exten) != std::string::npos)
                {
                	
            			if (addPath)
										#if defined(WIN32) || defined(_WIN32)
										list.push_back(path + "\\" + sxFileName);
										#else
										list.push_back(path + "/" + sxFileName);
										#endif
								 else
                  list.push_back(sxFileName);
                 //std::cout << "YOU:" << sxFileName<<",exten:"<<exten<<",size:"<<list.size()<< std::endl;	 
                }
              }
            }
        }
        closedir(dp);
    #endif

    return list;
}

std::vector<std::string> xcvDirectory::GetListFolders( const std::string& path, const std::string & exten, bool addPath )
{
    std::vector<std::string> list;
#if defined(WIN32) || defined(_WIN32)
	std::string path_f = path + "\\" + exten;
#else
	std::string path_f = path + "/" + exten;
#endif
	list.clear();
    #ifdef WIN32
		#ifdef HAVE_WINRT
			WIN32_FIND_DATAW FindFileData;
		#else
			WIN32_FIND_DATAA FindFileData;
		#endif
			HANDLE hFind;

    #ifdef HAVE_WINRT
        wchar_t wpath [MAX_PATH];
        size_t copied = mbstowcs(wpath, path_f.c_str(), path_f.size());
        CV_Assert((copied != MAX_PATH) && (copied != (size_t)-1));

        hFind = FindFirstFileExW(wpath, FindExInfoStandard, &FindFileData, FindExSearchNameMatch, NULL, 0);
    #else
        hFind = FindFirstFileA((LPCSTR)path_f.c_str(), &FindFileData);
    #endif
        if (hFind == INVALID_HANDLE_VALUE)
        {
            return list;
        }
        else
        {
            do
            {
#ifdef HAVE_WINRT
                if (FindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY &&
                    wcscmp(FindFileData.cFileName, L".") != 0 &&
                    wcscmp(FindFileData.cFileName, L"..") != 0)
#else
                if (FindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY &&
                    strcmp(FindFileData.cFileName, ".") != 0 &&
                    strcmp(FindFileData.cFileName, "..") != 0)
#endif
                {
                    char* fname;
                #ifdef HAVE_WINRT
                    char fname_tmp[MAX_PATH];
                    size_t copied = wcstombs(fname_tmp, FindFileData.cFileName, MAX_PATH);
                    CV_Assert((copied != MAX_PATH) && (copied != (size_t)-1));
                    fname = fname_tmp;
                #else
                    fname = FindFileData.cFileName;
                #endif

                    if (addPath)
#if defined(WIN32) || defined(_WIN32)
						list.push_back(path + "\\" + std::string(fname));
#else
						list.push_back(path + "/" + std::string(fname));
#endif
					else
                        list.push_back(std::string(fname));
                }
            }
        #ifdef HAVE_WINRT
            while(FindNextFileW(hFind, &FindFileData));
        #else
            while(FindNextFileA(hFind, &FindFileData));
        #endif
            FindClose(hFind);
        }

    #else
        (void)addPath;
        DIR *dp;
        struct dirent *dirp;
        if((dp = opendir(path.c_str())) == NULL)
        {
        	std::cout << "path:" << path <<", opendir failed "<< std::endl;
            return list;
        }

        while ((dirp = readdir(dp)) != NULL)
        {
        	//std::cout<<"d_type:"<<dirp->d_type+100<<std::endl;
        		//std::cout<<"d_name:"<<dirp->d_name<<std::endl;
            if (dirp->d_type == DT_DIR && strcmp(dirp->d_name, ".") != 0 && strcmp(dirp->d_name, "..") != 0 )
            {
            	
            	std::string strXName = static_cast<std::string>(dirp->d_name);
            		//std::cout<<"strXName:"<<strXName<<std::endl;
                	if (addPath)
						#if defined(WIN32) || defined(_WIN32)
						list.push_back(path + "\\" + strXName);
						#else
						list.push_back(path + "/" + strXName);
						#endif
                    else
                	    list.push_back(strXName);
            }
        }
        closedir(dp);
    #endif

    return list;
}

std::vector<std::string> xcvDirectory::GetListFilesR ( const std::string& path, const std::string & exten, bool addPath )
{
    std::vector<std::string> list = xcvDirectory::GetListFiles(path, exten, addPath);
    std::vector<std::string> dirs = xcvDirectory::GetListFolders(path, "*.*", addPath);


    std::vector<std::string>::const_iterator it;
    for (it = dirs.begin(); it != dirs.end(); ++it)
    {
        std::vector<std::string> cl = xcvDirectory::GetListFiles(*it, exten, addPath);
        list.insert(list.end(), cl.begin(), cl.end());
    }

    return list;
}
int xcvDirectory::GetListFilesX(std::vector<std::string>& list,const std::string& path, const std::string & exten, bool addPath)
{
	std::vector<std::string> files = xcvDirectory::GetListFiles(path, exten, addPath);
		
	std::vector<std::string> dirs = xcvDirectory::GetListFolders(path, "*.*", addPath);

	std::cout<<"dirs:"<<dirs.size()<<","<<path.data()<<std::endl;
	list.insert(list.end(), files.begin(), files.end());

	std::vector<std::string>::const_iterator it;
	for (it = dirs.begin(); it != dirs.end(); ++it)
		xcvDirectory::GetListFilesX(list,*it, exten, addPath);
		
	return list.size();
}
int xcvDirectory::GetListFilesXX(std::vector<std::string>& list, const std::string& path, std::vector<std::string>& extenX, bool addPath)
{
	std::vector<std::string> files;

	std::vector<std::string> dirs = xcvDirectory::GetListFolders(path, "*.*", addPath);

	//std::cout << "dirs:" << dirs.size() << "," << path.data() << std::endl;
	std::vector<std::string>::const_iterator it;
	for (it = extenX.begin(); it != extenX.end(); ++it)
	{
		files = xcvDirectory::GetListFiles(path, *it, addPath);
		list.insert(list.end(), files.begin(), files.end());
		files.clear();
	}
	std::vector<std::string>::const_iterator extX;
	for (it = dirs.begin(); it != dirs.end(); ++it)
	{
		for (extX = extenX.begin(); extX != extenX.end(); ++extX)
			xcvDirectory::GetListFilesX(list, *it,*extX, addPath);
	}
	return list.size();
}
/**
//dlib::array2d is an image already, you can use it for any dlib's image functions  
	//load image:  
dlib::array2d<dlib::rgb_pixel> img_rgb;//使用dlib载入彩色的RGB图像  
dlib::load_image(img_rgb, "test_image.jpg");


//convert to greyscale:  
dlib::array2d<unsigned char> img_gray;//使用dlib载入灰度图像  
dlib::load_image(img_gray, "test_image.jpg");
//或者  
dlib::assign_image(img_gray, img_rgb);


//converto to OpenCV Image (cv::Mat):  
#include <dlib/opencv.h>  
#include <opencv2/opencv.hpp>  
cv::Mat img = dlib::toMat(img_rgb);//RGB图像  
cv::Mat img = dlib::toMat(img_gray);//灰度图像  


//get image from OpenCV:  
#include <dlib/opencv.h>  
#include <opencv2/opencv.hpp>  
cv::Mat img = cv::imread("test_image.jpg")
dlib::cv_image<rgb_pixel> dlib_img(img); // only stores pointer, no deep copy  
*/
