#ifndef IENGINE
#define IENGINE

#include <string>

class IEngine
{
public:
	virtual ~IEngine() = default;
	virtual std::string GetCreatedTime() = 0;
	virtual std::string GetType() = 0;

#if defined (_WIN32) || defined(_WIN64)

#elif defined(__linux__)

#endif
};

#endif // !IENGINE


