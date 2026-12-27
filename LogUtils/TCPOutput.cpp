#include "TCPOutput.h"

static const int kSendTimeoutMs = 1000;//a listener slower than this is given up on

TCPOutput::TCPOutput(string address)
{
	conn = 0;
	socket = -1;
	size_t colon = address.rfind(':');
	if (colon == string::npos)
	{
		cerr << "TCPOutput: \"" << address << "\" is not ip:port, no log messages go there" << endl;
		return;
	}
	//the client tells every step it takes: not in between a program's own output
	bool verbose = NetUtils::verboseOutput;
	NetUtils::verboseOutput = false;
	connected = client.ConnectToServer(address.substr(0, colon).c_str(), address.substr(colon + 1).c_str(), NetUtils::STREAM_SOCKET, kSendTimeoutMs) == NETWORK_OK;
	NetUtils::verboseOutput = verbose;
	if (!connected)
		cerr << "TCPOutput: nobody listens at " << address << ", no log messages go there" << endl;
}
//-------------------------------------------------------------------------------------
TCPOutput::~TCPOutput()
{
	if (connected)
		client.DisconnectFromServer();
}
//-------------------------------------------------------------------------------------
void TCPOutput::WriteMessage(int severity, string message)
{
	if (!IsConnected())
		return;
	string msg = (AddPrefixes(severity) + message + "\n");
	int sent = connected ? client.SendDataTCP(msg.c_str()) : conn->SendDataTCP(socket, msg.c_str());
	if (sent == (int)msg.size())
		return;
	//they hung up or are too slow: no more to them
	cerr << "TCPOutput: the listener is gone, no more log messages go there" << endl;
	if (connected)
		client.DisconnectFromServer();
	connected = false;
	socket = -1;
}
