#include "../../Source/BuiltIn-Cpp/Generated/CppParser.h"

using namespace vl;
using namespace vl::collections;
using namespace vl::stream;
using namespace vl::regex;
using namespace cpp_parser;

#define CPP_KEYWORD_TOKENS(F)							\
	F(ALIGNAS,					alignas)				\
	F(__PTR32,					__ptr32)				\
	F(__PTR64,					__ptr64)				\
	F(OPERATOR,					operator)				\
	F(NEW,						new)					\
	F(DELETE,					delete)					\
	F(CONSTEXPR,				constexpr)				\
	F(CONCEPT,					concept)				\
	F(REQUIRES,					requires)				\
	F(CONSTEVAL,				consteval)				\
	F(_MSVC_UNALIGNED,			__unaligned)			\
	F(_MSVC_TYPE_TRAIT,			__is_convertible_to)	\
	F(CONST,					const)					\
	F(VOLATILE,					volatile)				\
	F(OVERRIDE,					override)				\
	F(NOEXCEPT,					noexcept)				\
	F(THROW,					throw)					\
	F(DECLTYPE,					decltype)				\
	F(__CDECL,					__cdecl)				\
	F(__CLRCALL,				__clrcall)				\
	F(__STDCALL,				__stdcall)				\
	F(__FASTCALL,				__fastcall)				\
	F(__THISCALL,				__thiscall)				\
	F(__VECTORCALL,				__vectorcall)			\
	F(TYPE_AUTO,				auto)					\
	F(TYPE_VOID,				void)					\
	F(TYPE_BOOL,				bool)					\
	F(TYPE_CHAR,				char)					\
	F(TYPE_WCHAR_T,				wchar_t)				\
	F(TYPE_CHAR8_T,				char8_t)				\
	F(TYPE_CHAR16_T,			char16_t)				\
	F(TYPE_CHAR32_T,			char32_t)				\
	F(TYPE_SHORT,				short)					\
	F(TYPE_INT,					int)					\
	F(TYPE___INT8,				__int8)					\
	F(TYPE___INT16,				__int16)				\
	F(TYPE___INT32,				__int32)				\
	F(TYPE___INT64,				__int64)				\
	F(TYPE_LONG,				long)					\
	F(TYPE_FLOAT,				float)					\
	F(TYPE_DOUBLE,				double)					\
	F(SIGNED,					signed)					\
	F(UNSIGNED,					unsigned)				\
	F(STATIC,					static)					\
	F(VIRTUAL,					virtual)				\
	F(EXPLICIT,					explicit)				\
	F(INLINE,					inline)					\
	F(__INLINE,					__inline)				\
	F(__FORCEINLINE,			__forceinline)			\
	F(REGISTER,					register)				\
	F(MUTABLE,					mutable)				\
	F(THREAD_LOCAL,				thread_local)			\
	F(DECL_ABSTRACT,			abstract)				\
	F(DECL_FINAL,				final)					\
	F(DECL_CLASS,				class)					\
	F(DECL_STRUCT,				struct)					\
	F(DECL_ENUM,				enum)					\
	F(DECL_UNION,				union)					\
	F(DECL_NAMESPACE,			namespace)				\
	F(DECL_TYPEDEF,				typedef)				\
	F(DECL_USING,				using)					\
	F(DECL_FRIEND,				friend)					\
	F(DECL_EXTERN,				extern)					\
	F(DECL_TEMPLATE,			template)				\
	F(STAT_ASM,					__asm)					\
	F(STAT_RETURN,				return)					\
	F(STAT_CO_RETURN,			co_return)				\
	F(STAT_BREAK,				break)					\
	F(STAT_CONTINUE,			continue)				\
	F(STAT_GOTO,				goto)					\
	F(STAT_IF,					if)						\
	F(STAT_ELSE,				else)					\
	F(STAT_WHILE,				while)					\
	F(STAT_DO,					do)						\
	F(STAT_FOR,					for)					\
	F(STAT_SWITCH,				switch)					\
	F(STAT_CASE,				case)					\
	F(STAT_DEFAULT,				default)				\
	F(STAT_TRY,					try)					\
	F(STAT_CATCH,				catch)					\
	F(STAT___TRY,				__try)					\
	F(STAT___EXCEPT,			__except)				\
	F(STAT___FINALLY,			__finally)				\
	F(STAT___LEAVE,				__leave)				\
	F(STAT___IF_EXISTS,			__if_exists)			\
	F(STAT___IF_NOT_EXISTS,		__if_not_exists)		\
	F(EXPR_CO_AWAIT,			co_await)				\
	F(EXPR_CO_YIELD,			co_yield)				\
	F(EXPR_TRUE,				true)					\
	F(EXPR_FALSE,				false)					\
	F(EXPR_THIS,				this)					\
	F(EXPR_NULLPTR,				nullptr)				\
	F(EXPR___NULLPTR,			__nullptr)				\
	F(EXPR_TYPEID,				typeid)					\
	F(EXPR_ALIGNOF,				alignof)				\
	F(EXPR___ALIGNOF,			__alignof)				\
	F(EXPR___UUIDOF,			__uuidof)				\
	F(EXPR_SIZEOF,				sizeof)					\
	F(EXPR_DYNAMIC_CAST,		dynamic_cast)			\
	F(EXPR_STATIC_CAST,			static_cast)			\
	F(EXPR_CONST_CAST,			const_cast)				\
	F(EXPR_REINTERPRET_CAST,	reinterpret_cast)		\
	F(EXPR_SAFE_CAST,			safe_cast)				\
	F(TYPENAME,					typename)				\
	F(PUBLIC,					public)					\
	F(PROTECTED,				protected)				\
	F(PRIVATE,					private)				\
	F(__PRAGMA,					__pragma)				\
	F(__DECLSPEC,				__declspec)				\
	F(STATIC_ASSERT,			static_assert)			\

vint CheckTokens(List<RegexToken>& tokens)
{
	for (auto&& token : tokens)
	{
		switch ((CppTokens)token.token)
		{
		case CppTokens::LBRACE:
		case CppTokens::RBRACE:
		case CppTokens::LBRACKET:
		case CppTokens::RBRACKET:
		case CppTokens::LPARENTHESIS:
		case CppTokens::RPARENTHESIS:
		case CppTokens::COMPARE:
		case CppTokens::LT:
		case CppTokens::GT:
		case CppTokens::LE:
		case CppTokens::GE:
		case CppTokens::EQ:
		case CppTokens::NE:
		case CppTokens::ASSIGN:
		case CppTokens::NOT:
		case CppTokens::MOD_ASSIGN:
		case CppTokens::MOD:
		case CppTokens::COLON:
		case CppTokens::SEMICOLON:
		case CppTokens::MEMBER_DEREF:
		case CppTokens::MEMBER:
		case CppTokens::QUESTIONMARK:
		case CppTokens::COMMA:
		case CppTokens::MUL_ASSIGN:
		case CppTokens::MUL:
		case CppTokens::INCREASE:
		case CppTokens::PLUS_ASSIGN:
		case CppTokens::PLUS:
		case CppTokens::POINTER_DEREF:
		case CppTokens::POINTER:
		case CppTokens::DECREASE:
		case CppTokens::MINUS_ASSIGN:
		case CppTokens::MINUS:
		case CppTokens::DIV_ASSIGN:
		case CppTokens::DIV:
		case CppTokens::XOR_ASSIGN:
		case CppTokens::XOR:
		case CppTokens::AND_ASSIGN:
		case CppTokens::AND_AND:
		case CppTokens::AND:
		case CppTokens::OR_ASSIGN:
		case CppTokens::OR_OR:
		case CppTokens::OR:
		case CppTokens::REVERT_ASSIGN:
		case CppTokens::REVERT:
		case CppTokens::SHARP:
			// skip operators which will be tested during compiling syntax
			break;
		case CppTokens::INT:
		case CppTokens::HEX:
		case CppTokens::BIN:
		case CppTokens::FLOAT:
		case CppTokens::FLOATHEX:
			{
				auto kind = (CppTokens)token.token;
				auto reading = token.reading;
				auto end = reading + token.length;
				bool hex = kind == CppTokens::HEX || kind == CppTokens::FLOATHEX;
				bool binary = kind == CppTokens::BIN;
				if (hex || binary)
				{
					TEST_ASSERT(token.length > 2 && *reading++ == L'0');
					TEST_ASSERT(hex ? (*reading == L'x' || *reading == L'X') : (*reading == L'b' || *reading == L'B'));
					reading++;
				}

				auto digits = [&](vint radix)
				{
					auto begin = reading;
					while (reading < end)
					{
						auto c = *reading;
						if (c == L'\'')
						{
							TEST_ASSERT(reading > begin && reading[-1] != L'\'');
						}
						else if (!(L'0' <= c && c <= (radix == 2 ? L'1' : L'9')) && !(radix == 16 && ((L'a' <= c && c <= L'f') || (L'A' <= c && c <= L'F'))))
						{
							break;
						}
						reading++;
					}
					TEST_ASSERT(reading == begin || reading[-1] != L'\'');
					return reading - begin;
				};

				auto count = digits(hex ? 16 : binary ? 2 : 10);
				if (kind == CppTokens::FLOAT || kind == CppTokens::FLOATHEX)
				{
					if (reading < end && *reading == L'.')
					{
						reading++;
						count += digits(hex ? 16 : 10);
					}
					if (hex || (reading < end && (*reading == L'e' || *reading == L'E')))
					{
						TEST_ASSERT(reading < end && (!hex || *reading == L'p' || *reading == L'P'));
						reading++;
						if (reading < end && (*reading == L'+' || *reading == L'-')) reading++;
						TEST_ASSERT(digits(10) > 0);
					}
					if (reading < end && wcschr(L"fFlL", *reading)) reading++;
				}
				else
				{
					TEST_ASSERT(end - reading <= 3);
					while (reading < end && wcschr(L"uUlL", *reading)) reading++;
				}
				TEST_ASSERT(count > 0 && reading == end);
			}
			break;

#define ASSERT_KEYWORD(NAME, KEYWORD)\
		case CppTokens::NAME:\
			TEST_ASSERT(token.length == wcslen(L#KEYWORD) && wcsncmp(token.reading, L#KEYWORD, wcslen(L#KEYWORD)) == 0);\
			break;\

		CPP_KEYWORD_TOKENS(ASSERT_KEYWORD)

#undef ASSERT_KEYWORD
		case CppTokens::ID:
			{
				auto reading = token.reading;
				for (vint i = 0; i < token.length; i++)
				{
					if (reading[i] == L'\\')
					{
						TEST_ASSERT(i + 5 < token.length && reading[i + 1] == L'u');
						for (vint j = 2; j <= 5; j++) TEST_ASSERT(wcschr(L"0123456789ABCDEFabcdef", reading[i + j]));
						i += 5;
					}
					else
					{
						auto c = reading[i];
						TEST_ASSERT((i > 0 && L'0' <= c && c <= L'9') || (L'a' <= c && c <= L'z') || (L'A' <= c && c <= L'Z') || c == L'_');
					}
				}
			}
			break;
		case CppTokens::STRING:
			{
				auto reading = token.reading;
				if (wcsncmp(reading, L"L\"", 2) == 0) reading += 2;
				else if (wcsncmp(reading, L"u\"", 2) == 0) reading += 2;
				else if (wcsncmp(reading, L"U\"", 2) == 0) reading += 2;
				else if (wcsncmp(reading, L"u8\"", 3) == 0) reading += 3;
				else if (wcsncmp(reading, L"\"", 1) == 0) reading += 1;
				else TEST_ASSERT(false);

				while (*reading != L'\"')
				{
					TEST_ASSERT(*reading != 0);
					reading += (*reading == L'\\' ? 2 : 1);
				}
				TEST_ASSERT(token.length == (vint)(reading - token.reading + 1));
			}
			break;
		case CppTokens::RAWSTRING:
			TEST_ASSERT(token.completeToken);
			break;
		case CppTokens::CHAR:
			{
				auto reading = token.reading;
				if (wcsncmp(reading, L"L'", 2) == 0) reading += 2;
				else if (wcsncmp(reading, L"u'", 2) == 0) reading += 2;
				else if (wcsncmp(reading, L"U'", 2) == 0) reading += 2;
				else if (wcsncmp(reading, L"u8'", 3) == 0) reading += 3;
				else if (wcsncmp(reading, L"'", 1) == 0) reading += 1;
				else TEST_ASSERT(false);

				while (*reading != L'\'')
				{
					TEST_ASSERT(*reading != 0);
					reading += (*reading == L'\\' ? 2 : 1);
				}
				TEST_ASSERT(token.length == (vint)(reading - token.reading + 1));
			}
			break;
		case CppTokens::SPACE:
			{
				for (vint i = 0; i < token.length; i++)
				{
					auto c = token.reading[i];
					TEST_ASSERT(c == L' ' || c == L'\t' || c == L'\r' || c == L'\n' || c == L'\v' || c == L'\f');
				}
			}
			break;
		case CppTokens::DOCUMENT:
			{
				TEST_ASSERT(token.length >= 3);
				TEST_ASSERT(token.reading[0] == L'/');
				TEST_ASSERT(token.reading[1] == L'/');
				TEST_ASSERT(token.reading[2] == L'/');
				TEST_ASSERT(token.reading[token.length] == L'\r' || token.reading[token.length] == L'\n' || token.reading[token.length] == 0);
			}
			break;
		case CppTokens::COMMENT1:
			{
				TEST_ASSERT(token.length >= 2);
				TEST_ASSERT(token.reading[0] == L'/');
				TEST_ASSERT(token.reading[1] == L'/');
				TEST_ASSERT(token.reading[2] != L'/');
				TEST_ASSERT(token.reading[token.length] == L'\r' || token.reading[token.length] == L'\n' || token.reading[token.length] == 0);
			}
			break;
		case CppTokens::COMMENT2:
			{
				TEST_ASSERT(token.length >= 4);
				TEST_ASSERT(token.reading[0] == L'/');
				TEST_ASSERT(token.reading[1] == L'*');
				TEST_ASSERT(token.reading[token.length - 2] == L'*');
				TEST_ASSERT(token.reading[token.length - 1] == L'/');
				TEST_ASSERT(wcsstr(token.reading, L"*/") == token.reading + token.length - 2);
			}
			break;
		default:
			TEST_ASSERT(false);
		}
	}
	return tokens.Count();
}

TEST_FILE
{
	Ptr<RegexLexer> cppLexer;
	{
		MemoryStream data;
		CppLexerData(data);
		data.SeekFromBegin(0);
		cppLexer = Ptr(new regex::RegexLexer(data));
	}

	TEST_CASE(L"Comparison tokens, shifts and closing template angles")
	{
		auto check = [&](const WString& input, std::initializer_list<CppTokens> expected)
		{
			List<RegexToken> tokens;
			cppLexer->Parse(input).ReadToEnd(tokens);
			TEST_ASSERT(CheckTokens(tokens) == (vint)expected.size());
			vint i = 0;
			for (auto kind : expected)
			{
				TEST_ASSERT(tokens[i].token == (vint)kind);
				i++;
			}
		};
		check(L"<=", { CppTokens::LE });
		check(L">=", { CppTokens::GE });
		check(L"<=>", { CppTokens::COMPARE });
		check(L"<<", { CppTokens::LT, CppTokens::LT });
		check(L">>", { CppTokens::GT, CppTokens::GT });
		check(L"<<=", { CppTokens::LT, CppTokens::LE });
		check(L">>=", { CppTokens::GT, CppTokens::GE });
		check(L">>>=", { CppTokens::GT, CppTokens::GT, CppTokens::GE });
		check(L"< =", { CppTokens::LT, CppTokens::SPACE, CppTokens::ASSIGN });
		check(L"> =", { CppTokens::GT, CppTokens::SPACE, CppTokens::ASSIGN });
		check(L">> =", { CppTokens::GT, CppTokens::GT, CppTokens::SPACE, CppTokens::ASSIGN });
	});

	TEST_CASE(L"Form feed is part of a whitespace run")
	{
		WString input = L"int a;\n\f\nint b;\n";
		List<RegexToken> tokens;
		cppLexer->Parse(input).ReadToEnd(tokens);
		TEST_ASSERT(CheckTokens(tokens) == 10);
		TEST_ASSERT(tokens[4].token == (vint)CppTokens::SPACE && tokens[4].length == 3);
		TEST_ASSERT(tokens[5].rowStart == 2 && tokens[5].columnStart == 0);
	});

	TEST_CASE(L"Punctuators")
	{
		WString input = LR"({}[]()=<>!%:;.?,*+-/^&|~#)";
		List<RegexToken> tokens;
		cppLexer->Parse(input).ReadToEnd(tokens);
		TEST_ASSERT(CheckTokens(tokens) == 25);
	});

	TEST_CASE(L"Keywords and separated numbers keep a single token")
	{
		auto check = [&](CppTokens kind, const WString& input)
		{
			List<RegexToken> tokens;
			cppLexer->Parse(input).ReadToEnd(tokens);
			TEST_ASSERT(CheckTokens(tokens) == 1);
			TEST_ASSERT(tokens[0].token == (vint)kind && tokens[0].length == input.Length());
		};
#define CHECK_KEYWORD(NAME, KEYWORD) check(CppTokens::NAME, L#KEYWORD);
		CPP_KEYWORD_TOKENS(CHECK_KEYWORD)
#undef CHECK_KEYWORD
		check(CppTokens::ID, L"co_await_ready");
		check(CppTokens::ID, L"co_yield_value");
		check(CppTokens::ID, L"co_return_code");
		check(CppTokens::ID, L"requires_more");
		check(CppTokens::ID, L"\\u0061");
		check(CppTokens::ID, L"prefix\\u0061_2");
		check(CppTokens::HEX, L"0xFFFF'FFFF");
		check(CppTokens::HEX, L"0xDEAD'BEEF");
		check(CppTokens::BIN, L"0b1010'0101");
		check(CppTokens::FLOAT, L"1'234.5'67e8'9");
		check(CppTokens::FLOATHEX, L"0x1'2.3'4p5'6");
		check(CppTokens::FLOATHEX, L"0Xf'FP-1'0F");
	});

	TEST_CASE(L"Numbers")
	{
		WString input = LR"(
123
123'123'123u
123l
123'123'123UL
0x12345678
0xDEADBEEFu
0X12345678l
0XDEADBEEFUL
0b00001111
0b11110000u
0B00001111l
0B11110000UL
123.456
123.f
.456l
123.456e10
123.e+10F
.456e-10L
)";
		List<RegexToken> tokens;
		cppLexer->Parse(input).ReadToEnd(tokens);
		TEST_ASSERT(CheckTokens(tokens) == 37);
	});

	TEST_CASE(L"Strings")
	{
		WString input = LR"(
"abc"
L"\"\"xxxx\"\""
u"xxxx\"\"xxxx"
U"\"\"xxxx\"\""
u8"xxxx\"\"xxxx"
'a'
L'\''
u'\''
U'\''
u8'\''
)";
		List<RegexToken> tokens;
		cppLexer->Parse(input).ReadToEnd(tokens);
		TEST_ASSERT(CheckTokens(tokens) == 21);
	});

	TEST_CASE(L"Multiline raw string followed by punctuation")
	{
		WString input = LR"cpp(R"tag(first )other"
/*second*/)tag",)cpp";
		List<RegexToken> tokens;
		cppLexer->Parse(input).ReadToEnd(tokens);
		TEST_ASSERT(CheckTokens(tokens) == 2);
		TEST_ASSERT(tokens[0].token == (vint)CppTokens::RAWSTRING);
		TEST_ASSERT(tokens[0].length == input.Length() - 1);
		TEST_ASSERT(tokens[1].token == (vint)CppTokens::COMMA);
	});

	TEST_CASE(L"Invalid raw string delimiters")
	{
		for (WString delimiter : { L"0123456789abcdefg", L" ", L"\t", L")", L"\\", L"\u00E9" })
		{
			auto input = L"R\"" + delimiter + L"(x)" + delimiter + L"\"";
			List<RegexToken> tokens;
			cppLexer->Parse(input).ReadToEnd(tokens);
			TEST_ASSERT(tokens.Count() > 0);
			TEST_ASSERT(tokens[0].token != (vint)CppTokens::RAWSTRING);
		}
	});

	TEST_CASE(L"Comments")
	{
		WString input = LR"(
//
//xxxxx
///
///xxxxx
/**/
/********/
/* xxxxx */
/* xx*xx */
/* xx**x */
/* x***x */
)";
		List<RegexToken> tokens;
		cppLexer->Parse(input).ReadToEnd(tokens);
		TEST_ASSERT(CheckTokens(tokens) == 21);
	});

	TEST_CASE(L"Hello, world!")
	{
		WString input = LR"(
using namespace std;

int main()
{
	cout << "Hello, world!" << endl;
}
)";
		List<RegexToken> tokens;
		cppLexer->Parse(input).ReadToEnd(tokens);
		TEST_ASSERT(CheckTokens(tokens) == 31);
	});
}