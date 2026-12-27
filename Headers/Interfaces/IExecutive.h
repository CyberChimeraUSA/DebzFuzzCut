#ifndef IEXECUTIVE
#define IEXECUTIVE

#include <string>

class IExecutive
{
public:
	virtual ~IExecutive() = default;
	virtual std::string GetCreatedTime() = 0;
	virtual void Start() = 0;
	virtual void Stop() = 0;
#if defined (_WIN32) || defined(_WIN64)

#elif defined(__linux__)

#endif
};

#endif // !IEXECUTIVE


