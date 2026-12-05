#include "Compiler.h"

namespace vl
{
	namespace glr
	{
		namespace parsergen
		{
			using namespace collections;
			using namespace stream;
			using namespace regex;

/***********************************************************************
UnescapeLiteral
***********************************************************************/

			WString UnescapeLiteral(const WString& literal, wchar_t quot)
			{
				Array<wchar_t> buffer(literal.Length());
				wchar_t* writing = &buffer[0];

				for (vint i = 1; i < literal.Length() - 1; i++)
				{
					wchar_t c = literal[i];
					*writing++ = c;
					if (c == quot)
					{
						i++;
					}
				}
				*writing = 0;

				return &buffer[0];
			}

/***********************************************************************
CompileLexer
***********************************************************************/

			struct LexerTokenDeclaration
			{
				WString					name;
				WString					regex;
				WString					replacer;
				ParsingTextRange		declarationRange;
				ParsingTextRange		regexRange;
				ParsingTextRange		replacerRange;
				List<vint>				regexSourceOffsets;
				bool					discarded = false;
				bool					extended = false;
				bool					duplicate = false;

				bool HasOpener() const { return !regexRange.start.IsInvalid(); }
				bool HasEnding() const { return !replacerRange.start.IsInvalid(); }
			};

			void CompileLexer(LexerSymbolManager& lexerManager, const WString& input)
			{
				Regex regexToken(L"^(/s*|(<discard>discard/s)?/s*(((<begin>begin)|(<end>end))/s+)?(<name>/$?[a-zA-Z_]/w*)/s*:/.*)$");
				Regex regexFragment(L"/{(<fragment>/$[a-zA-Z_]/w*)/}");
				vint _discard = regexToken.CaptureNames().IndexOf(L"discard");
				vint _begin = regexToken.CaptureNames().IndexOf(L"begin");
				vint _end = regexToken.CaptureNames().IndexOf(L"end");
				vint _name = regexToken.CaptureNames().IndexOf(L"name");
				vint _fragment = regexFragment.CaptureNames().IndexOf(L"fragment");

				Dictionary<WString, WString> fragments;
				List<Ptr<LexerTokenDeclaration>> declarations;
				Dictionary<Pair<WString, bool>, LexerTokenDeclaration*> extended;
				List<LexerTokenDeclaration*> tokenOrder;

				auto expandFragments = [&](const WString& code, ParsingTextRange range, List<vint>& sourceOffsets)
				{
					WString resolved;
					List<Ptr<RegexMatch>> matches;
					regexFragment.Cut(code, false, matches);
					if (matches.Count() == 1 && !matches[0]->Success()) return code;
					for (auto&& fragment : matches)
					{
						if (fragment->Success())
						{
							auto name = fragment->Groups()[_fragment][0].Value();
							vint index = fragments.Keys().IndexOf(name);
							if (index == -1)
							{
								lexerManager.AddError(ParserErrorType::TokenFragmentNotExists, range, name);
							}
							else
							{
								auto&& replacement = fragments.Values()[index];
								resolved += replacement;
								for (vint i = 0; i < replacement.Length(); i++) sourceOffsets.Add(fragment->Result().Start());
							}
						}
						else
						{
							auto&& literal = fragment->Result();
							resolved += literal.Value();
							for (vint i = 0; i < literal.Length(); i++) sourceOffsets.Add(literal.Start() + i);
						}
					}
					sourceOffsets.Add(code.Length());
					return resolved;
				};

				StringReader reader(input);
				for (vint row = 0; !reader.IsEnd(); row++)
				{
					auto line = reader.ReadLine();
					ParsingTextRange lineRange = { {row,0}, {row,0} };
					auto match = regexToken.MatchHead(line);
					if (!match)
					{
						if (line.Length() < 2 || line.Left(2) != L"//")
						{
							lexerManager.AddError(ParserErrorType::InvalidTokenDefinition, lineRange, line);
						}
						continue;
					}
					auto&& groups = match->Groups();
					if (!groups.Keys().Contains(_name)) continue;

					auto name = groups[_name][0].Value();
					bool discarded = groups.Keys().Contains(_discard);
					bool begin = groups.Keys().Contains(_begin);
					bool end = groups.Keys().Contains(_end);
					vint column = line.IndexOf(L':') + 1;
					auto code = line.Sub(column, line.Length() - column);
					ParsingTextRange expressionRange = { {row,column}, {row,column} };
					if ((!end && code.Length() == 0) || (name[0] == L'$' && (discarded || begin || end)))
					{
						lexerManager.AddError(ParserErrorType::InvalidTokenDefinition, lineRange, line);
						continue;
					}
					if (name[0] == L'$')
					{
						if (fragments.Keys().Contains(name))
						{
							lexerManager.AddError(ParserErrorType::DuplicatedTokenFragment, lineRange, name);
						}
						else
						{
							fragments.Add(name, code);
						}
						continue;
					}

					Pair<WString, bool> key{ name,discarded };
					bool isExtended = begin || end;
					vint index = isExtended ? extended.Keys().IndexOf(key) : -1;
					LexerTokenDeclaration* rule;
					if (index == -1)
					{
						auto declaration = Ptr(new LexerTokenDeclaration);
						rule = declaration.Obj();
						rule->name = name;
						rule->discarded = discarded;
						rule->extended = isExtended;
						rule->declarationRange = lineRange;
						declarations.Add(declaration);
						if (isExtended) extended.Add(key, rule);
					}
					else
					{
						rule = extended.Values()[index];
					}

					auto& range = end ? rule->replacerRange : rule->regexRange;
					if (!range.start.IsInvalid())
					{
						lexerManager.AddError(ParserErrorType::DuplicatedToken, lineRange, name);
						continue;
					}
					range = expressionRange;
					if (end)
					{
						rule->replacer = code;
					}
					else
					{
						rule->regex = expandFragments(code, lineRange, rule->regexSourceOffsets);
						tokenOrder.Add(rule);
					}
				}

				Dictionary<WString, LexerTokenDeclaration*> names;
				for (auto rule : declarations)
				{
					vint index = names.Keys().IndexOf(rule->name);
					if (index == -1)
					{
						names.Add(rule->name, rule.Obj());
					}
					else
					{
						auto previous = names.Values()[index];
						// Opposite discard flags on complementary halves leave two missing partners.
						if (!rule->extended || !previous->extended ||
							(rule->HasOpener() && previous->HasOpener()) ||
							(rule->HasEnding() && previous->HasEnding()))
						{
							rule->duplicate = true;
							lexerManager.AddError(ParserErrorType::DuplicatedToken, rule->declarationRange, rule->name);
						}
					}
					if (rule->extended && !rule->HasOpener())
					{
						lexerManager.AddError(ParserErrorType::MissingTokenBegin, rule->declarationRange, rule->name);
					}
					if (rule->extended && !rule->HasEnding())
					{
						lexerManager.AddError(ParserErrorType::MissingTokenEnd, rule->declarationRange, rule->name);
					}
				}

				for (auto rule : tokenOrder)
				{
					if (rule->duplicate || (rule->extended && !rule->HasEnding())) continue;
					lexerManager.CreateTokenInternal(
						rule->name, rule->regex, rule->extended ? &rule->replacer : nullptr, rule->discarded,
						rule->regexRange, rule->replacerRange, rule->regexSourceOffsets
						);
				}
			}
		}
	}
}