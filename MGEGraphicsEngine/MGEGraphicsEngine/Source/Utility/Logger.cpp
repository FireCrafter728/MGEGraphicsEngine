#include <Private\Utility\Logger.hpp>

void MGE::LogString(std::string message, LogLevel logLevel, LogOutputType logOutputType, FILE* logfile)
{
	// Format the message
	std::string formattedMsg = "[MGE Graphics Engine] ";
	switch (logLevel)
	{
	case LOG_LEVEL_NONE: return;
	case LOG_LEVEL_INFO: formattedMsg += "[INFO]: "; break;
	case LOG_LEVEL_WARNING: formattedMsg += "[WARNING]: "; break;
	case LOG_LEVEL_ERROR: formattedMsg += "[ERROR]: "; break;
	default: return;
	};

	formattedMsg += message;

	switch (logOutputType)
	{
	case LOG_OUTPUT_TYPE_DEFAULT: // Default logging location: stdio
	case LOG_OUTPUT_TYPE_STDIO:
	{
		if (logLevel == LOG_LEVEL_INFO) std::println("{}", formattedMsg);
		else
		{
			formattedMsg += "\r\n";
			fputs(formattedMsg.c_str(), stderr);
		}
		return;
	}
	case LOG_OUTPUT_TYPE_FILE:
	{
		if (!logfile) return;
		fputs(formattedMsg.c_str(), logfile);
		return;
	}
	case LOG_OUTPUT_TYPE_DEBUGCON:
	{
		formattedMsg += "\r\n";
		OutputDebugStringA(formattedMsg.c_str());
		return;
	}
	default: break;
	}
}