#pragma once

namespace Vortx
{
	class File 
	{
    public:
        
        static std::string SaveFileDialog(const char* defaultExt);

        static std::string OpenFileDialog();
	};
}