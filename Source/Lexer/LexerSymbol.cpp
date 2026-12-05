#include "LexerSymbol.h"

namespace vl
{
	namespace glr
	{
		namespace parsergen
		{
			using namespace collections;

/***********************************************************************
TokenSymbol
***********************************************************************/

			TokenSymbol::TokenSymbol(LexerSymbolManager* _ownerManager, const WString& _name)
				: ownerManager(_ownerManager)
				, name(_name)
			{
			}

/***********************************************************************
LexerSymbolManager
***********************************************************************/

			LexerSymbolManager::LexerSymbolManager(ParserSymbolManager& _global)
				: global(_global)
			{
			}

			static ParsingTextRange LexerExpressionErrorRange(ParsingTextRange range, vint offset)
			{
				if (offset > 0)
				{
					if (range.start.index >= 0) range.start.index += offset;
					if (range.start.column >= 0) range.start.column += offset;
				}
				range.end = range.start;
				return range;
			}

			static WString GetLexerDisplayText(regex_internal::Expression* expression, vint maxLength)
			{
				Array<char32_t> buffer(maxLength + 1);
				vint writing = 0;
				List<regex_internal::Expression*> expanding;
				expanding.Add(expression);
				while (expanding.Count() > 0)
				{
					auto current = expanding[expanding.Count() - 1];
					expanding.RemoveAt(expanding.Count() - 1);
					if (auto charset = dynamic_cast<regex_internal::CharSetExpression*>(current))
					{
						if (charset->reverse || charset->ranges.Count() != 1) return {};
						auto range = charset->ranges[0];
						if (range.begin != range.end) return {};
						buffer[writing++] = range.begin;
					}
					else if (auto sequence = dynamic_cast<regex_internal::SequenceExpression*>(current))
					{
						expanding.Add(sequence->right.Obj());
						expanding.Add(sequence->left.Obj());
					}
					else
					{
						return {};
					}
				}
				buffer[writing] = 0;
				return u32tow(&buffer[0]);
			}

			TokenSymbol* LexerSymbolManager::CreateTokenInternal(
				const WString& name, const WString& regex, const WString* replacer, bool discarded,
				ParsingTextRange regexRange, ParsingTextRange replacerRange, const List<vint>& regexSourceOffsets
				)
			{
				auto token = new TokenSymbol(this, name);
				token->regex = regex;
				token->discarded = discarded;
				if (!tokens.Add(name, token))
				{
					AddError(ParserErrorType::DuplicatedToken, regexRange, name);
				}

				try
				{
					auto expr = regex_internal::ParseRegexExpression(wtou32(regex))->expression;
					if (!(replacer ? expr->CanTreatAsPure() : expr->HasNoExtension()))
					{
						AddError(ParserErrorType::TokenRegexNotPure, regexRange, name);
					}
					else if (!replacer)
					{
						token->displayText = GetLexerDisplayText(expr.Obj(), regex.Length());
						if (token->displayText.Length() > 0)
						{
							if (tokensByDisplayText.Keys().Contains(token->displayText))
							{
								AddError(ParserErrorType::DuplicatedTokenByDisplayText, regexRange, name);
							}
							else
							{
								tokensByDisplayText.Add(token->displayText, token);
							}
						}
					}
				}
				catch (const regex_internal::RegexException& e)
				{
					auto offset = e.position > 0 ? u32tow(e.code.Left(e.position)).Length() : 0;
					if (regexSourceOffsets.Count() > 0) offset = regexSourceOffsets[offset];
					AddError(ParserErrorType::InvalidTokenRegex, LexerExpressionErrorRange(regexRange, offset), name, e.Message() + L" : " + itow(e.position) + L" : " + regex);
				}

				if (replacer)
				{
					token->replacer = *replacer;
					if (replacer->Length() == 0)
					{
						AddError(ParserErrorType::InvalidTokenReplacer, replacerRange, name, L"An extended token requires a nonempty ending expression.");
					}
					else
					{
						try
						{
							regex::regex_replacer::ParseReplacerExpression(*replacer);
						}
						catch (const regex::regex_replacer::RegexReplacerException<wchar_t>& e)
						{
							AddError(ParserErrorType::InvalidTokenReplacer, LexerExpressionErrorRange(replacerRange, e.GetPosition()), name, e.Message());
						}
					}
				}
				return token;
			}

			TokenSymbol* LexerSymbolManager::CreateToken(const WString& _name, const WString& _regex, ParsingTextRange codeRange)
			{
				return CreateTokenInternal(_name, _regex, nullptr, false, codeRange, {});
			}

			TokenSymbol* LexerSymbolManager::CreateDiscardedToken(const WString& _name, const WString& _regex, ParsingTextRange codeRange)
			{
				return CreateTokenInternal(_name, _regex, nullptr, true, codeRange, {});
			}

			TokenSymbol* LexerSymbolManager::CreateExtendedToken(const WString& _name, const WString& _regex, const WString& _replacer, ParsingTextRange codeRange)
			{
				return CreateTokenInternal(_name, _regex, &_replacer, false, codeRange, codeRange);
			}

			TokenSymbol* LexerSymbolManager::CreateDiscardedExtendedToken(const WString& _name, const WString& _regex, const WString& _replacer, ParsingTextRange codeRange)
			{
				return CreateTokenInternal(_name, _regex, &_replacer, true, codeRange, codeRange);
			}

			LazyList<regex::RegexTokenDefinition> LexerSymbolManager::TokenDefinitions() const
			{
				return From(TokenOrder()).Select([this](const WString& name)
				{
					auto token = Tokens()[name];
					return regex::RegexTokenDefinition{ token->regex,token->replacer };
				});
			}
		}
	}
}