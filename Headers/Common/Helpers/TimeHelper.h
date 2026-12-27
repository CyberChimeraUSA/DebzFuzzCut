#ifndef TIME_HELPERS
#define TIME_HELPERS

#include <random> //std::random_device, std::mt19937, std::uniform_int_distribution
#include <chrono> //std::chrono

//-------------------------------------------
/// <summary>
/// Header-Only time helper
/// </summary>
//-------------------------------------------
class TimeHelper
{
public:

	//-------------------------------------------
	/// <summary>
	/// Get system clock 
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static std::chrono::system_clock::time_point GetCurrentTimeSystemClock()
	{
		return std::chrono::system_clock::now();
	}

	//-------------------------------------------
	/// <summary>
	/// Get system clock as time_t
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static std::time_t GetCurrentTimeSystemClockAsTimeT()
	{
		auto now = std::chrono::system_clock::now();
		return std::chrono::system_clock::to_time_t(now);
	}

	//-------------------------------------------
	/// <summary>
	/// Get system clock as time_t
	/// </summary>
	/// <param name="now"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::time_t GetCurrentTimeSystemClockAsTimeT(std::chrono::system_clock::time_point now)
	{
		return std::chrono::system_clock::to_time_t(now);
	}

	//-------------------------------------------
	/// <summary>
	/// Get current time as tm (local)
	/// </summary>
	/// <param name="now"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::tm GetCurrentTimeSystemClockAsTm(std::time_t* now)
	{
		std::tm localTime;
#ifdef _WIN32
		localtime_s(&localTime, now); // Windows
#else
		localtime_r(now, &localTime); // Linux/UNIX
#endif
		return localTime;
	}

	//-------------------------------------------
	/// <summary>
	/// Get current time as tm (utc)
	/// </summary>
	/// <param name="now"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::tm GetCurrentTimeSystemClockAsTmUtc(std::time_t* now)
	{
		std::tm localTime;
#ifdef _WIN32
		gmtime_s(&localTime, now); // Windows
#else
		gmtime_r(now, &localTime); // Linux/UNIX
#endif
		return localTime;
	}

	//-------------------------------------------
	/// <summary>
	/// Format current time
	/// </summary>
	/// <param name="localTime"></param>
	/// <param name="ms"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::string FormatLocalTime_YMD_HMS(std::tm localTime, std::chrono::milliseconds ms)
	{
		std::ostringstream oss;
		oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S") << '.' << std::setfill('0') << std::setw(3) << ms.count();
		return oss.str();
	}

	//-------------------------------------------
	/// <summary>
	/// Get current timestamp (local and formatted)
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static std::string GetCurrentTimestamp()
	{
		// Get the current time
		auto now = GetCurrentTimeSystemClock();

		auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

		// Convert to time_t (seconds since epoch)
		std::time_t timeNow = GetCurrentTimeSystemClockAsTimeT(now);

		// Convert to a tm structure
		std::tm localTime = GetCurrentTimeSystemClockAsTm(&timeNow);

		return FormatLocalTime_YMD_HMS(localTime, ms);
	}

	//-------------------------------------------
	/// <summary>
	/// Get current timestamp (utc and formatted)
	/// </summary>
	/// <returns></returns>
	//-------------------------------------------
	static std::string GetCurrentTimestampUtc()
	{
		// Get the current time
		auto now = GetCurrentTimeSystemClock();

		auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

		// Convert to time_t (seconds since epoch)
		std::time_t timeNow = GetCurrentTimeSystemClockAsTimeT(now);

		// Convert to a tm structure
		std::tm utcTime = GetCurrentTimeSystemClockAsTmUtc(&timeNow);

		return FormatLocalTime_YMD_HMS(utcTime, ms);
	}
};

#endif 