#ifndef BASE_ENGINE
#define BASE_ENGINE

#include "../Interfaces/IEngine.h"
#include "../Interfaces/IOperatingSystem.h"
#include "../Common/Data/ConstantsData.h"
#include "../Common/Data/MessageData.h"
#include "../Common/MessageQueues/MessageQueue.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <thread>
#include <functional>
#include <barrier>
#include <variant>
#include <future>
#include <memory>
#include <string>

class BaseEngine : public IEngine
{
protected:
	std::string m_strTimeCreated; //Timestamp created
	std::string m_strEngineType;  //Engine Type

	std::jthread m_jtEngineManager; //Entry point m_jtEngineManagerThread, used in conjunction with m_syncPoint
	std::shared_ptr<MessageQueue<std::unique_ptr<MessageData>>> m_spMessageQueue; //Ingestion queue
	std::shared_ptr<spdlog::logger> m_spLogger; //Logger

public:
	virtual ~BaseEngine() = default;
	virtual std::string GetCreatedTime() override { return m_strTimeCreated;}
	virtual std::string GetType() override { return m_strEngineType; }

#if defined (_WIN32) || defined(_WIN64)

#endif


};

#endif // !BASE_ENGINE


