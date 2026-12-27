#ifndef CONFIG_REGISTRY
#define CONFIG_REGISTRY

#include <cstdint>
#include <memory>
#include <mutex>
#include <map>
#include <optional>
#include <vector>

#include "../Common/Data/LogConfigData.h"
#include "../Common/Data/DatabaseConfigData.h"
#include "../Common/Data/ExecutiveOperatorConfig.h"

//---------------------------------
/// <summary>
/// Header-Only registry for app configurations
/// TODO: convenient for access but annoying for testing. Look into better ways
/// </summary>
//---------------------------------
class ConfigRegistry
{
public:

	static void RegisterSystemDatabaseSettings(DatabaseConfigData config) {
		SystemDatabaseSettingsStorage() = std::move(config);
	}

	static void RegisterSystemLogSettings(LogConfigData config) {
		SystemLogSettingsStorage() = std::move(config);
	}

	static void RegisterExecutiveOperatorSettings(ExecutiveOperatorConfig config) {
		ExecutiveOperatorSettingsStorage().push_back(std::move(config));
	}

	static const DatabaseConfigData& GetSystemDatabaseSettings() {
		if (!SystemDatabaseSettingsStorage()) {
			throw std::runtime_error("Settings do not exist");
		}
		return *SystemDatabaseSettingsStorage();
	}

	static void DeleteSystemDatabaseSettings(){
		if (SystemDatabaseSettingsStorage())
			SystemDatabaseSettingsStorage() = {};
	}

	static const LogConfigData& GetSystemLogSettings() {
		if (!SystemLogSettingsStorage()) {
			throw std::runtime_error("Settings do not exist");
		}
		return *SystemLogSettingsStorage();
	}

	static void DeleteSystemLogSettings() {
		if (SystemLogSettingsStorage())
			SystemLogSettingsStorage() = {};
	}

	static const std::vector<ExecutiveOperatorConfig>& GetExecutiveOperatorSettings() {
		return ExecutiveOperatorSettingsStorage();
	}

	static void DeleteExecutiveOperatorSettings() {
		ExecutiveOperatorSettingsStorage().clear();
	}

private:
	static std::optional<LogConfigData>& SystemLogSettingsStorage() {
		static std::optional<LogConfigData> s;
		return s;
	}

	static std::optional<DatabaseConfigData>& SystemDatabaseSettingsStorage() {
		static std::optional<DatabaseConfigData> s;
		return s;
	}

	static std::vector<ExecutiveOperatorConfig>& ExecutiveOperatorSettingsStorage() {
		static  std::vector<ExecutiveOperatorConfig> s;
		return s;
	}
};

#endif