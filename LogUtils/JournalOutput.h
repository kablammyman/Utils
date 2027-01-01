#pragma once
#include "LogMessage.h"

//log messages to the systemd journal (linux), with their severity: "journalctl -u <service> -p warning" shows only the
//warnings and worse. the journal stamps the time itself, so leave useTimeStamp off.
//two ways in, picked by itself:
// - a service whose output already goes to the journal: a line on stdout with "<4>" in front, which the journal reads as
//   the severity and takes off. the last lines before the program ends are kept under the service's name this way
// - anything else (run by hand, inside apache): syslog(), which the journal collects too: "journalctl -t <name>"
//needs no extra library. in a cfg its TYPE is JOURNAL, and PATH is the name (empty = the program's own name)
class JournalOutput : public LogOutput
{
	string name; //syslog keeps a pointer to it, so it has to stay here
	bool stdoutIsJournal;
	JournalOutput(const JournalOutput &);//syslog points at our name: no copies
	JournalOutput & operator=(const JournalOutput &);
public:
	JournalOutput(string programName = "");
	~JournalOutput();
	//does this program's stdout go to the journal (systemd started it)?
	static bool StdoutIsJournal();
	static int ConvertSeverityToSyslog(int severity);
	void WriteMessage(int severity, string message);
};
