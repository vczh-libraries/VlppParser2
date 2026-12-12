#include "TestCppHelper.h"

using TExecutor = void(*)(void);
extern void SetRunBeforeTests(TExecutor value);
extern void SetRunAfterTests(TExecutor value);

CppTestParser* cppParser = nullptr;

CppTestParser& GetCppParser()
{
	return *cppParser;
}

struct CppParserRegister
{
	CppParserRegister()
	{
		SetRunBeforeTests([]()
		{
			cppParser = new CppTestParser;
		});
		
		SetRunAfterTests([]()
		{
			delete cppParser;
			cppParser = nullptr;
		});
	}
} cppParserRegister;