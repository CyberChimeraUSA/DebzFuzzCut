#ifndef ABI_WINDOWS
#define ABI_WINDOWS

#if defined (_WIN32) || defined(_WIN64)

#define API __declspec(dllexport)

#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif
	API uint32_t __cdecl SayHelloWorldExternal();
	API uint32_t __cdecl EchoStringExternal(const char* echo);
#ifdef __cplusplus
}
#endif

#endif

#endif 
