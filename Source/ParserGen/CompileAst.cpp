#include "Compiler.h"

namespace vl
{
	namespace glr
	{
		namespace parsergen
		{
			using namespace collections;

/***********************************************************************
CompileAst
***********************************************************************/

			class CreateAstSymbolVisitor :public Object, public virtual GlrType::IVisitor
			{
			protected:
				AstDefFile*				astDefFile;
			public:
				CreateAstSymbolVisitor(AstDefFile* _astDefFile)
					: astDefFile(_astDefFile)
				{
				}

				void Visit(GlrEnum* node) override
				{
					astDefFile->CreateEnum(node->name.value, node->attPublic, node->name.codeRange);
				}

				void Visit(GlrClass* node) override
				{
					auto symbol = astDefFile->CreateClass(node->name.value, node->attPublic, node->name.codeRange);
					symbol->isSealed = node->attSealed;

					if (node->attAmbiguous)
					{
						symbol->CreateDerivedClass_ToResolve(node->name.codeRange);
						if (node->props.Count() > 0)
						{
							symbol->CreateDerivedClass_Common(node->name.codeRange);
						}
					}
				}
			};

			class FillAstSymbolVisitor :public Object, public virtual GlrType::IVisitor
			{
			protected:
				AstDefFile*				astDefFile;
			public:
				FillAstSymbolVisitor(AstDefFile* _astDefFile)
					: astDefFile(_astDefFile)
				{
				}

				void Visit(GlrEnum* node) override
				{
					auto enumSymbol = dynamic_cast<AstEnumSymbol*>(astDefFile->Symbols()[node->name.value]);
					for (auto item : node->items)
					{
						enumSymbol->CreateItem(item->name.value, item->name.codeRange);
					}
				}

				void FillClassSymbolBaseClass(GlrClass* node, AstClassSymbol* classSymbol)
				{
					if (node->baseClass)
					{
						classSymbol->SetBaseClass(node->baseClass.value, node->baseClass.codeRange);
					}
				}

				void FillClassSymbolProps(GlrClass* node, AstClassSymbol* classSymbol)
				{
					for (auto prop : node->props)
					{
						auto propSymbol = classSymbol->CreateProp(prop->name.value, prop->name.codeRange);
						switch (prop->propType)
						{
						case GlrPropType::Token:
							propSymbol->SetPropType(AstPropType::Token);
							propSymbol->isEscaping = prop->attEscaping;
							break;
						case GlrPropType::Type:
							propSymbol->SetPropType(AstPropType::Type, prop->propTypeName.value, prop->propTypeName.codeRange);
							break;
						case GlrPropType::Array:
							propSymbol->SetPropType(AstPropType::Array, prop->propTypeName.value, prop->propTypeName.codeRange);
							break;
						default:;
						}
					}
				}

				void Visit(GlrClass* node) override
				{
					auto classSymbol = dynamic_cast<AstClassSymbol*>(astDefFile->Symbols()[node->name.value]);
					FillClassSymbolBaseClass(node, classSymbol);

					if (node->attAmbiguous && classSymbol->derivedClass_Common)
					{
						classSymbol = classSymbol->derivedClass_Common;
					}
					FillClassSymbolProps(node, classSymbol);
				}
			};

			void ValidateEscapingFields(AstDefFile* file, GlrClass* node)
			{
				auto type = dynamic_cast<AstClassSymbol*>(file->Symbols()[node->name.value]);
				if (type->derivedClass_Common) type = type->derivedClass_Common;

				for (auto current = type; current; current = current->baseClass)
				{
					for (auto prop : current->Props().Values())
					{
						if (!prop->isEscaping) continue;
						auto rawName = prop->AssemblerFieldName();
						auto index = type->PropOrder().IndexOf(rawName);
						if (index == -1)
						{
							// A new raw member must not hide an inherited declaration either.
							if (current != type || !FindPropSymbol(type->baseClass, rawName)) continue;
							index = type->PropOrder().IndexOf(prop->Name());
						}
						file->AddError(ParserErrorType::DuplicatedClassProp, node->props[index]->name.codeRange, file->Name(), node->name.value, rawName);
					}
				}
			}

			void CompileAst(AstSymbolManager& astManager, collections::List<collections::Pair<AstDefFile*, Ptr<GlrAstFile>>>& files)
			{
				for (auto [astDefFile, file] : files)
				{
					CreateAstSymbolVisitor visitor(astDefFile);
					for (auto type : file->types)
					{
						type->Accept(&visitor);
					}
				}
				if (astManager.Global().Errors().Count() == 0)
				{
					for (auto [astDefFile, file] : files)
					{
						FillAstSymbolVisitor visitor(astDefFile);
						for (auto type : file->types)
						{
							type->Accept(&visitor);
						}
					}
				}
				// Forward references may acquire their base classes and fields later in the file group.
				if (astManager.Global().Errors().Count() == 0)
				{
					for (auto [astDefFile, file] : files)
					{
						for (auto type : file->types)
						{
							if (auto node = type.Cast<GlrClass>())
							{
								ValidateEscapingFields(astDefFile, node.Obj());
							}
						}
					}
				}
			}

			void CompileAst(AstSymbolManager& astManager, AstDefFile* astDefFile, Ptr<GlrAstFile> file)
			{
				List<Pair<AstDefFile*, Ptr<GlrAstFile>>> files;
				files.Add({ astDefFile,file });
				CompileAst(astManager, files);
			}
		}
	}
}