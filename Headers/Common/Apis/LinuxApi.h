#include "../../Interfaces/IOperatingSystem.h"


class LinuxApi: public IOperatingSystem {
public:
	~LinuxApi() = default;
	std::string GetOperatingSystem() override;
};