#include "SyntaxSymbolWriter.h"
#include "../../Source/Ast/AstSymbol.h"
#include "../../Source/ParserGen_Generated/ParserGen_Assembler.h"
#include "../../Source/ParserGen_Generated/ParserGen_Lexer.h"

namespace vl
{
	namespace glr
	{
		namespace parsergen
		{
			using namespace collections;
			using namespace syntax_writer;

			extern syntax_writer::Token		tok(ParserGenTokens id);
			extern syntax_writer::Token		tok(ParserGenTokens id, ParserGenFields field);

/***********************************************************************
CreateParserGenTypeSyntax
***********************************************************************/

			void CreateParserGenTypeSyntax(AstSymbolManager& ast, SyntaxSymbolManager& manager)
			{
				auto createRule = [&](const wchar_t* ruleName)
				{
					return manager.CreateRule(WString::Unmanaged(ruleName), -1, false, false);
				};

				manager.name = L"TypeParser";

				auto _enumItem = createRule(L"EnumItem");
				auto _enum = createRule(L"Enum");
				auto _classProp = createRule(L"classProp");
				auto _class = createRule(L"Class");
				auto _type = createRule(L"Type");
				auto _file = createRule(L"File");

				_file->isParser = true;
				_file->ruleType = dynamic_cast<AstClassSymbol*>(ast.Symbols()[L"AstFile"][0]);

				using T = ParserGenTokens;
				using C = ParserGenClasses;
				using F = ParserGenFields;

				// ID:name "," as EnumItem
				Clause{ _enumItem } = create(tok(T::ID, F::EnumItem_name) + tok(T::COMMA), C::EnumItem);

				// ["@public"] "enum" ID:name "{" {EnumItem} "}" as Enum
				Clause{ _enum } = create(opt(tok(T::ATT_PUBLIC, F::Type_attPublic)) + tok(T::ENUM) + tok(T::ID, F::Type_name) + tok(T::OPEN_CURLY) + loop(rule(_enumItem, F::Enum_items)) + tok(T::CLOSE_CURLY), C::Enum);

				// "token" as partial ClassProp {propType = "Token"}
				// ID:propTypeName as partial ClassProp {propType = "Type"}
				// ID:propTypeName "[" "]" as partial ClassProp {propType = "Array"}
				auto _classPropType_Token = tok(T::TOKEN) && with(F::ClassProp_propType, GlrPropType::Token);
				auto _classPropType_Type = (tok(T::ID, F::ClassProp_propTypeName)) && with(F::ClassProp_propType, GlrPropType::Type);
				auto _classPropType_Array = (tok(T::ID, F::ClassProp_propTypeName) + tok(T::OPEN_SQUARE) + tok(T::CLOSE_SQUARE)) && with(F::ClassProp_propType, GlrPropType::Array);
				auto _classPropType = _classPropType_Token | _classPropType_Type | _classPropType_Array;

				// "var" ID:name ":" ClassPropType ";" as ClassProp
				// "@escaping" "var" ID:name ":" "token" ";" as ClassProp
				auto _classPropName = tok(T::VAR) + tok(T::ID, F::ClassProp_name) + tok(T::COLON);
				Clause{ _classProp } = create(_classPropName + _classPropType + tok(T::SEMICOLON), C::ClassProp);
				Clause{ _classProp } = create(tok(T::ATT_ESCAPING, F::ClassProp_attEscaping) + _classPropName + _classPropType_Token + tok(T::SEMICOLON), C::ClassProp);

				// ID:name [":" ID:baseClass] "{" {ClassProp} "}" as partial Class
				auto _classBody = (tok(T::ID, F::Type_name) + opt(tok(T::COLON) + tok(T::ID, F::Class_baseClass)) + tok(T::OPEN_CURLY) + loop(rule(_classProp, F::Class_props)) + tok(T::CLOSE_CURLY));

				// ["@public" ["@sealed"]] ["@ambiguous"] "class" ClassBody as Class
				auto _classVisibility = opt(tok(T::ATT_PUBLIC, F::Type_attPublic) + opt(tok(T::ATT_SEALED, F::Class_attSealed)));
				Clause{ _class } = create(_classVisibility + opt(tok(T::ATT_AMBIGUOUS, F::Class_attAmbiguous)) + tok(T::CLASS) + _classBody, C::Class);

				// !Class | !Enum
				Clause{ _type } = use(_enum) | use(_class);

				// type:types {type:types} as AstFile
				Clause{ _file } = create(rule(_type, F::AstFile_types) + loop(rule(_type, F::AstFile_types)), C::AstFile);
			}
		}
	}
}