#ifndef IMANAGER
#define IMANAGER

#include <string>

class IManager
{
public:
	virtual ~IManager() = default;
	virtual std::string GetCreatedTime() = 0;
	virtual void Start() = 0;
	virtual void Stop() = 0;
#if defined (_WIN32) || defined(_WIN64)

#elif defined(__linux__)

#endif
};

#endif // !IMANAGER


