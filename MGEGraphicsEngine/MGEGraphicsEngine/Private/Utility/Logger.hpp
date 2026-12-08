#include <MGE\Types.hpp>

namespace MGE
{
	enum LogLevel
	{
		LOG_LEVEL_NONE = 0,
		LOG_LEVEL_INFO,
		LOG_LEVEL_WARNING,
		LOG_LEVEL_ERROR,
	};

	enum LogOutputType
	{
		LOG_OUTPUT_TYPE_DEFAULT = 0,
		LOG_OUTPUT_TYPE_FILE,
		LOG_OUTPUT_TYPE_STDIO,
		LOG_OUTPUT_TYPE_DEBUGCON,
	};

	// Internal function for logging
	// message - a message to print(no newline required)
	// log level - used to describe the severity of the message
	// log output type - used to determine where to print the message
	// logfile - used to specify the file to log the message to, only required when log output type is set to TYPE_FILE
	void LogString(std::string message, LogLevel logLevel = LOG_LEVEL_ERROR, LogOutputType logOutputType = LOG_OUTPUT_TYPE_DEFAULT, FILE* logfile = nullptr);
}