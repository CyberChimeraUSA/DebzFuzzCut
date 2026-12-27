#ifndef SQL_ERROR
#define SQL_ERROR

#include <stdexcept>
class SqlError : public std::runtime_error
{
public:
	using std::runtime_error::runtime_error;
};

#endif