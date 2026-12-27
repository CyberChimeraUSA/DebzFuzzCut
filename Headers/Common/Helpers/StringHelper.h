#ifndef STRING_HELPERS
#define STRING_HELPERS

#include <string>
#include <sstream>
#include <vector>

//-------------------------------------------
/// <summary>
/// Header-Only string helper
/// </summary>
//-------------------------------------------
class StringHelpers
{
public:

	//-------------------------------------------
	/// <summary>
	/// Convert string to wstring
	/// </summary>
	/// <param name="str"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::wstring ConvertStringToWideString(const std::string& str)
	{
#if defined (_WIN32) || defined(_WIN64)
		size_t len = 0;
		mbstowcs_s(&len, nullptr, 0, str.c_str(), _TRUNCATE);  // Get required length
		if (len == 0) return L"";

		std::wstring wstr(len, 0);
		mbstowcs_s(&len, &wstr[0], len, str.c_str(), _TRUNCATE);
		wstr.pop_back();  // Remove the null terminator
		return wstr;
#elif defined(__linux__)
		if (str.empty()) return L"";

		// Get required length
		size_t len = mbstowcs(nullptr, str.c_str(), 0);
		if (len == static_cast<size_t>(-1)) return L"";  // conversion error

		std::wstring wstr(len, 0);
		mbstowcs(&wstr[0], str.c_str(), len);
		return wstr;
#endif
	}

	//-------------------------------------------
	/// <summary>
	/// Convert wstring to string
	/// </summary>
	/// <param name="stringToConvert"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::string ConvertWideStringToString(std::wstring stringToConvert)
	{
#if defined (_WIN32) || defined(_WIN64)
		size_t size_needed = 0;
		wcstombs_s(&size_needed, nullptr, 0, stringToConvert.c_str(), _TRUNCATE);

		std::string str(size_needed - 1, 0);  // No need for null terminator in std::string
		size_t convertedChars = 0;
		wcstombs_s(&convertedChars, &str[0], size_needed, stringToConvert.c_str(), size_needed);

		return str;
#elif defined(__linux__)
		if (stringToConvert.empty()) return "";

		// Get required length
		size_t size_needed = wcstombs(nullptr, stringToConvert.c_str(), 0);
		if (size_needed == static_cast<size_t>(-1)) return "";  // conversion error

		std::string str(size_needed, 0);
		wcstombs(&str[0], stringToConvert.c_str(), size_needed);
		return str;
#endif

	}

	//-------------------------------------------
	/// <summary>
	/// Combines strings
	/// </summary>
	/// <param name="str1"></param>
	/// <param name="str2"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::string BuildStringNoSpace(std::string str1, std::string str2)
	{
		return str1 + str2;
	}

	//-------------------------------------------
	/// <summary>
	/// Combines strings with a space
	/// </summary>
	/// <param name="str1"></param>
	/// <param name="str2"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::string BuildStringWithSpace(std::string str1, std::string str2)
	{
		return str1 + " " + str2;
	}

	//-------------------------------------------
	/// <summary>
	/// Combines strings with a new line
	/// </summary>
	/// <param name="str1"></param>
	/// <param name="str2"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::string BuildStringNewLine(std::string str1, std::string str2)
	{
		return str1 + "\n" + str2;
	}

	//-------------------------------------------
	/// <summary>
	/// Strips null
	/// </summary>
	/// <param name="s"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::string StripAtNull(const std::string& s)
	{
		return std::string(s.c_str());   // c_str() stops at the first '\0'
	}

	//-------------------------------------------
	/// <summary>
	/// Parse csv formatted strings
	/// </summary>
	/// <param name="str"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::vector<uint32_t> ParseCsv32bitUnsignedNumerics(const std::string& str)
	{
		std::vector<uint32_t> values;
		std::stringstream ss(str);
		std::string token;

		while (std::getline(ss,token,','))
		{
			values.push_back(static_cast<uint32_t>(std::stoul(token)));
		}

		return values;
	}

	//-------------------------------------------
	/// <summary>
	/// Parse csv formatted strings
	/// </summary>
	/// <param name="str"></param>
	/// <returns></returns>
	//-------------------------------------------
	static std::vector<std::string> ParseCsvIndividualStrings(const std::string& str)
	{
		std::vector<std::string> values;
		std::stringstream ss(str);
		std::string token;

		while (std::getline(ss, token, ','))
		{
			values.push_back(token);
		}

		return values;
	}
};

#endif 