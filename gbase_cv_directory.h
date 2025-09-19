
#ifndef __OPENCV_CONTRIB_HPP__
#define __OPENCV_CONTRIB_HPP__
#include <vector>
#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>

class xcvDirectory
{
    public:
        static std::vector<std::string> GetListFiles  ( const std::string& path, const std::string & exten = "*", bool addPath = true );
        static std::vector<std::string> GetListFilesR ( const std::string& path, const std::string & exten = "*", bool addPath = true );
		static std::vector<std::string> GetListFolders(const std::string& path, const std::string & exten = "*", bool addPath = true);

		static int GetListFilesX (std::vector<std::string>& list,const std::string& path, const std::string & exten = "*", bool addPath = true);
		static int GetListFilesXX(std::vector<std::string>& list, const std::string& path, std::vector<std::string>& extenX, bool addPath=true);
		static int GetFilesCount(const std::string& path, std::vector<std::string>& strExt );
		static int GetFilesCountX(const std::string& path, std::vector<std::string>& strExt);
};
#endif//__OPENCV_CONTRIB_HPP__
