#include "JournalOutput.h"
#include <cstdlib>
#include <iostream>
#include <sys/stat.h>
#include <syslog.h>
#include <unistd.h>

JournalOutput::JournalOutput(string programName)
{
	name = programName;
	stdoutIsJournal = StdoutIsJournal();
	if (!stdoutIsJournal)
		openlog(name.empty() ? NULL : name.c_str(), LOG_PID, LOG_USER);
}
//-------------------------------------------------------------------------------------
JournalOutput::~JournalOutput()
{
	if (!stdoutIsJournal)
		closelog();
}
//-------------------------------------------------------------------------------------
bool JournalOutput::StdoutIsJournal()
{
	//systemd sets JOURNAL_STREAM to the "device:inode" it connected. programs started by the service get it too, and
	//their stdout may go somewhere else by then, so compare
	const char *stream = getenv("JOURNAL_STREAM");
	struct stat st;
	if (!stream || fstat(STDOUT_FILENO, &st) != 0)
		return false;
	return to_string((unsigned long long)st.st_dev) + ":" + to_string((unsigned long long)st.st_ino) == stream;
}
//-------------------------------------------------------------------------------------
int JournalOutput::ConvertSeverityToSyslog(int severity)
{
	switch (severity)
	{
	case LOG_LEVEL_DEBUG:
		return LOG_DEBUG;
	case LOG_LEVEL_INFORMATIONAL:
		return LOG_INFO;
	case LOG_LEVEL_NOTICE:
		return LOG_NOTICE;
	case LOG_LEVEL_WARNING:
		return LOG_WARNING;
	case LOG_LEVEL_ERROR:
		return LOG_ERR;
	case LOG_LEVEL_CRITICAL:
		return LOG_CRIT;
	case LOG_LEVEL_ALERT:
		return LOG_ALERT;
	case LOG_LEVEL_EMERGENCY:
		return LOG_EMERG;
	}
	return LOG_INFO;
}
//-------------------------------------------------------------------------------------
void JournalOutput::WriteMessage(int severity, string message)
{
	string msg = AddPrefixes(severity) + message;
	int level = ConvertSeverityToSyslog(severity);
	if (!stdoutIsJournal)
	{
		syslog(level, "%s", msg.c_str());
		return;
	}
	//the journal makes an entry of every line: each one needs its severity
	string prefix = "<" + to_string(level) + ">", out = prefix;
	for (size_t i = 0; i < msg.size(); i++)
	{
		out += msg[i];
		if (msg[i] == '\n' && i + 1 < msg.size())
			out += prefix;
	}
	if (out[out.size() - 1] != '\n')
		out += '\n';
	cout << out << flush;
}
