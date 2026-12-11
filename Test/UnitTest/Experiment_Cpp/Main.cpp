#include "../../Source/BuiltIn-Cpp/Generated/CppParser.h"

using namespace vl;
using namespace vl::console;
using namespace vl::filesystem;
using namespace vl::glr;

int wmain(int argc, wchar_t* argv[])
{
	if (argc != 2)
	{
		Console::WriteLine(L"Usage: Experiment_Cpp <file>");
		return 1;
	}

	WString path = argv[1];
	WString input;
	stream::BomEncoder::Encoding encoding;
	bool containsBom;
	if (!File(path).ReadAllTextWithEncodingTesting(input, encoding, containsBom))
	{
		Console::WriteLine(L"Cannot read " + path);
		return 1;
	}

	cpp_parser::Parser parser;
	Nullable<ParsingError> firstError;
	parser.OnError.Add([&](ErrorArgs& args)
	{
		args.throwError = false;
		if (args.error != ErrorType::InputIncomplete)
		{
			auto error = args.ToParsingError();
			if (!firstError || error.codeRange.start < firstError.Value().codeRange.start)
			{
				firstError = error;
			}
		}
	});

	WString message = L"Input is incomplete at end of file.";
	try
	{
		if (parser.Parse_File(input) && !firstError) return 0;
	}
	catch (const Exception& error)
	{
		message = error.Message();
	}
	if (firstError)
	{
		auto& error = firstError.Value();
		auto& pos = error.codeRange.start;
		Console::WriteLine(path + L"(" + itow(pos.row + 1) + L"," + itow(pos.column + 1) + L"): " + error.message);
	}
	else
	{
		Console::WriteLine(path + L": " + message);
	}
	return 1;
}
