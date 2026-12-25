#include "ArgParser.h"
#include <string>
#include <iostream>
#ifndef _WIN32
#include <unistd.h> //for linux to get current wroking dir
#include <linux/limits.h>
#endif
using namespace std;

void ArgParser::AddArg(string name, Action action,  string shortFlag, string longFlag ,string helpText )
{
	Args newArg;
	newArg.name = name;
	newArg.action = action;
	newArg.shortFlag = shortFlag;
	newArg.longFlag = longFlag;
	newArg.helpText = helpText;
	newArg.enabled = false;
	args.push_back(newArg);
}
void ArgParser::StoreFilePath(Args &curArg, string path)
{
	if (!path.empty() && path[0] == '\"')
		path.erase(0, 1);
	if (!path.empty() && path[path.size() - 1] == '\"')
		path.pop_back();
	curArg.enabled = true;
	if (path.empty())//nothing to resolve (used to read past the end of an empty string)
	{
		curArg.returnValue = path;
		return;
	}
	
	size_t found = path.find_last_of("/\\");
	bool inSubdir = (path[0] == '.' && path.find_first_of("/\\") == 1);
	//untested
	bool inCurDir = (path.size() == 0 || (path[0] == '.' && path.find_first_of("/\\") != 1));

	if (found == string::npos || inCurDir)
	{
		if (inSubdir)
		{
			path.erase(0, 2);
		}
#ifdef _WIN32
		curArg.returnValue = basePath.substr(0, basePath.find_last_of("/\\") + 1) + path;
#else
		//basePath is the current dir here (not the exe's dir like on windows): a bare file name is in it,
		//not in its parent (taskorg --export list.csv used to land one folder up)
		curArg.returnValue = basePath + "/" + path;
#endif
	}
	else
		curArg.returnValue = path;
	
}
bool ArgParser::IsArgEnabled(std::string name)
{
	for (size_t i = 0; i < args.size(); i++)
		if(args[i].name == name && args[i].enabled)
			return true;
	return false;
}
bool ArgParser::NoValidArgs()
{
	for (size_t i = 0; i < args.size(); i++)
		if (args[i].enabled)
			return false;
	return true;
}

void ArgParser::StoreStringValue(Args& curArg, string value)
{
	curArg.enabled = true;
	curArg.returnValue = value;
}


void ArgParser::StoreFlagValue(Args& curArg)
{
	curArg.enabled = true;
}

int ArgParser::GetArgFromFlag(string flag)
{
	for (size_t i = 0; i < args.size(); i++)
	{
		if ((!args[i].shortFlag.empty() && flag == args[i].shortFlag) || (!args[i].longFlag.empty() && flag == args[i].longFlag))
			return i;
	}
	return -1;
}

bool ArgParser::ParseArgs(int argc, const char* argv[])
{
	int start = 0;
#ifdef _WIN32
	string temp = argv[0];
	std::size_t found = temp.find_last_of("/\\");
	basePath = temp.substr(0, found);
	exeName = temp.substr(found + 1);
	start = 1;
	
#else
	char cwd[PATH_MAX];
	if (getcwd(cwd, sizeof(cwd)) != NULL) 
		basePath = cwd;
	if (argc > 0)//argv[0] is the program, not an option (it used to print "unrecognized param: ./prog")
	{
		string temp = argv[0];
		exeName = temp.substr(temp.find_last_of("/") + 1);
		start = 1;
	}
#endif
	int argsCounted = 0;
	for (int i = start; i < argc; i++)
	{
		string curArg = argv[i];
		int index = GetArgFromFlag(curArg);

		if (index == -1)
		{
			cout << "unrecognized param: " << curArg <<endl;
			continue;
			//return false;
		}
		if (args[index].action == Action::PATH)//store file path
		{
			//size_t numArgs = sizeof(argv) / sizeof(argv[0]);
			if (argc > i + 1 && GetArgFromFlag(argv[i + 1]) < 0)
			{
				StoreFilePath(args[index], argv[i + 1]);
				i++;
				argsCounted++;
			}
			else
			{
				//a missing value is a broken command line: stop (it used to go on with the option unset)
				cout << "path arg: " << curArg << " doesnt have a path or file to go with it!\n";
				return false;
			}
		}
		else if (args[index].action == Action::STORE)//store a value
		{
			if (argc > i + 1 && GetArgFromFlag(argv[i + 1]) < 0)//the value has to be there, and not be the next option (--out --json took "--json" as the folder)
			{
				StoreStringValue(args[index], argv[i + 1]);
				i++;
				argsCounted++;
			}
			else
			{
				cout << "arg: " << curArg << " doesnt have a value to go with it!\n";
				return false;
			}
		}
		else if (args[index].action == Action::FLAG)//store file path
		{
			StoreFlagValue(args[index]);
			argsCounted++;
		}
	}//end for loop
	if(argsCounted)
		return true;
	return false;
}

string ArgParser::GetArgValue(string argName)
{
	for (size_t i = 0; i < args.size(); i++)
		if (args[i].name == argName && args[i].enabled)
			return args[i].returnValue;
	return "";
}

string ArgParser::HelpText()
{
	string ret = "";
	for (size_t i = 0; i < args.size(); i++)
	{
		ret += args[i].name + " " + args[i].shortFlag + " " + args[i].longFlag + " " + args[i].helpText + "\n";
	}
	return ret;
}