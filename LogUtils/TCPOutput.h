#pragma once
#include "LogMessage.h"

#include "Client.h"

//log messages to a computer that listens on a tcp port. logging never stops the program: nobody listening, or they hang
//up or are too slow, and the messages are dropped from there on.
//only a program that uses this class has to link NetUtils (after LogUtils). keep it that way: nothing else in LogUtils
//may name TCPOutput (LogRouter's factory doesnt make one), or every program that logs needs NetUtils.
//to use it: router.AddLogger(new TCPOutput("127.0.0.1:9999"), "NOTICE");
class TCPOutput : public LogOutput
{
	NetUtils *conn;
	int socket;
	Client client;//our own connection, when we were given an address
	bool connected = false;
	TCPOutput(const TCPOutput &);//owns a connection: no copies
	TCPOutput & operator=(const TCPOutput &);
public:
	TCPOutput()
	{
		conn = 0;
		socket = -1;
	}
	//connects to "ip:port", like "127.0.0.1:9999"
	TCPOutput(string address);
	~TCPOutput();
	bool IsConnected() { return connected || (conn && socket > -1); }
	TCPOutput(NetUtils *c, int s)
	{
		conn = c;
		socket = s;
	}
	void ChangeSocketIndex(int index)
	{
		if (index > -1)
			socket = index;
	}
	void WriteMessage(int severity, string message);
};