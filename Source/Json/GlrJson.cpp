#include "GlrJson.h"
#include "Generated/JsonAst_Copy.h"
#include "Generated/JsonAst_Traverse.h"

namespace vl
{
	namespace glr
	{
		namespace json
		{
			using namespace stream;
			using namespace collections;

/***********************************************************************
JsonUnescapeVisitor
***********************************************************************/

			class JsonUnescapeVisitor : public traverse_visitor::AstVisitor
			{
			protected:
				WString Unescape(const WString& token)
				{
					for (vint i = 1; i < token.Length() - 1; i++)
					{
						if (token[i] < 0x20) throw Exception(L"Unescaped control character in JSON string.");
					}
					MemoryStream stream;
					StreamWriter writer(stream);
					JsonUnescapeString(token.Sub(1, token.Length() - 2), writer);
					Array<wchar_t> buffer(static_cast<vint>(stream.Size() / sizeof(wchar_t)));
					if (!buffer.Count()) return {};
					stream.SeekFromBegin(0);
					stream.Read(&buffer[0], static_cast<vint>(stream.Size()));
					return WString::CopyFrom(&buffer[0], buffer.Count());
				}

				void Traverse(JsonObjectField* node) override
				{
					node->name = node->nameRaw;
					node->name.value = Unescape(node->nameRaw.value);
				}

				void Traverse(JsonString* node) override
				{
					node->content = node->contentRaw;
					node->content.value = Unescape(node->contentRaw.value);
				}
			};

/***********************************************************************
JsonEscapeVisitor
***********************************************************************/

			class JsonEscapeVisitor : public copy_visitor::AstVisitor
			{
			protected:
				WString Escape(const WString& text)
				{
					return stream::GenerateToStream([&](stream::StreamWriter& writer)
					{
						writer.WriteChar(L'\"');
						JsonEscapeString(text, writer);
						writer.WriteChar(L'\"');
					});
				}

				void Visit(JsonObjectField* node) override
				{
					copy_visitor::AstVisitor::Visit(node);
					result.Cast<JsonObjectField>()->nameRaw.value = Escape(node->name.value);
				}

				void Visit(JsonString* node) override
				{
					copy_visitor::AstVisitor::Visit(node);
					result.Cast<JsonString>()->contentRaw.value = Escape(node->content.value);
				}
			};

/***********************************************************************
JsonFormatting
***********************************************************************/

			JsonFormatting::JsonFormatting()
				: indentation(L"  ")
			{
			}

/***********************************************************************
JsonIsCompactVisitor
***********************************************************************/

			class JsonIsCompactVisitorBase : public Object, public JsonNode::IVisitor
			{
			public:
				bool						result = true;

				void Visit(JsonLiteral* node) override
				{
				}

				void Visit(JsonString* node) override
				{
				}

				void Visit(JsonNumber* node) override
				{
				}
			};

			class JsonIsCompactFieldVisitor : public JsonIsCompactVisitorBase
			{
			public:
				void Visit(JsonArray* node) override
				{
					result = node->items.Count() == 0;
				}

				void Visit(JsonObject* node) override
				{
					result = node->fields.Count() == 0;
				}
			};

			class JsonIsCompactVisitor : public JsonIsCompactVisitorBase
			{
			public:
				void Visit(JsonArray* node) override
				{
					for (auto item : node->items)
					{
						JsonIsCompactFieldVisitor visitor;
						item->Accept(&visitor);
						if (!visitor.result)
						{
							result = false;
							break;
						}
					}
				}

				void Visit(JsonObject* node) override
				{
					for (auto field : node->fields)
					{
						JsonIsCompactFieldVisitor visitor;
						field->value->Accept(&visitor);
						if (!visitor.result)
						{
							result = false;
							break;
						}
					}
				}
			};

/***********************************************************************
JsonPrintVisitor
***********************************************************************/

			class JsonPrintVisitor : public Object, public JsonNode::IVisitor
			{
			public:
				JsonFormatting				formatting;
				TextWriter&					writer;
				vint						indent = 0;

				JsonPrintVisitor(JsonFormatting _formatting, TextWriter& _writer)
					: formatting(_formatting)
					, writer(_writer)
				{
				}

				void WriteIndentation()
				{
					for (vint i = 0; i < indent; i++)
					{
						writer.WriteString(formatting.indentation);
					}
				}

				bool IsCompact(JsonNode* node)
				{
					JsonIsCompactVisitor visitor;
					node->Accept(&visitor);
					return visitor.result;
				}

				void Visit(JsonLiteral* node) override
				{
					switch(node->value)
					{
					case JsonLiteralValue::True:
						writer.WriteString(L"true");
						break;
					case JsonLiteralValue::False:
						writer.WriteString(L"false");
						break;
					case JsonLiteralValue::Null:
						writer.WriteString(L"null");
						break;
					default:;
					}
				}

				void Visit(JsonString* node) override
				{
					writer.WriteString(node->contentRaw.value);
				}

				void Visit(JsonNumber* node) override
				{
					writer.WriteString(node->content.value);
				}

				void AfterOpeningObject(bool insertCrlf)
				{
					if (insertCrlf)
					{
						writer.WriteString(L"\r\n");
						indent++;
					}
				}

				void BeforeClosingObject(bool insertCrlf)
				{
					if (insertCrlf)
					{
						indent--;
						WriteIndentation();
					}
				}

				void BeforeChildNode(bool insertCrlf)
				{
					if (insertCrlf) WriteIndentation();
				}

				void AfterChildNode(bool insertCrlf, bool lastNode)
				{
					if (!lastNode)
					{
						if ((!insertCrlf || !formatting.crlf) && formatting.spaceAfterComma)
						{
							writer.WriteString(L", ");
						}
						else
						{
							writer.WriteChar(L',');
						}
					}
					if (insertCrlf) writer.WriteString(L"\r\n");
				}

				void Visit(JsonArray* node) override
				{
					writer.WriteChar(L'[');
					if (node->items.Count() > 0)
					{
						bool insertCrlf = formatting.crlf && !(formatting.compact && IsCompact(node));
						AfterOpeningObject(insertCrlf);
						for (auto [item, i] : indexed(node->items))
						{
							BeforeChildNode(insertCrlf);
							item->Accept(this);
							AfterChildNode(insertCrlf, i == node->items.Count() - 1);
						}
						BeforeClosingObject(insertCrlf);
					}
					writer.WriteChar(L']');
				}

				void Visit(JsonObject* node) override
				{
					writer.WriteChar(L'{');
					if (node->fields.Count() > 0)
					{
						bool insertCrlf = formatting.crlf && !(formatting.compact && IsCompact(node));
						AfterOpeningObject(insertCrlf);
						for (auto [field, i] : indexed(node->fields))
						{
							BeforeChildNode(insertCrlf);
							writer.WriteString(field->nameRaw.value);
							writer.WriteString(formatting.spaceAfterColon ? L": " : L":");
							field->value->Accept(this);
							AfterChildNode(insertCrlf, i == node->fields.Count() - 1);
						}
						BeforeClosingObject(insertCrlf);
					}
					writer.WriteChar(L'}');
				}
			};

/***********************************************************************
API
***********************************************************************/

			Ptr<JsonNode> JsonParse(const WString& input, const Parser& parser)
			{
				auto ast = parser.ParseJRoot(input);
				JsonUnescapeVisitor().InspectInto(ast.Obj());
				return ast;
			}

			void JsonPrint(Ptr<JsonNode> node, stream::TextWriter& writer, JsonFormatting formatting)
			{
				auto prepared = JsonEscapeVisitor().CopyNode(node.Obj());
				JsonPrintVisitor visitor(formatting, writer);
				prepared->Accept(&visitor);
			}

			WString JsonToString(Ptr<JsonNode> node, JsonFormatting formatting)
			{
				return GenerateToStream([&](StreamWriter& writer)
				{
					JsonPrint(node, writer, formatting);
				});
			}

			void JsonNodeListSerializer::Serialize(Ptr<Parser> parser, const SourceType& source, DestType& dest)
			{
				auto array = Ptr(new JsonArray);
				for (auto&& package : source)
				{
					array->items.Add(package);
				}
				dest = JsonToString(array);
			}

			void JsonNodeListSerializer::Deserialize(Ptr<Parser> parser, const DestType& source, SourceType& dest)
			{
#define ERROR_MESSAGE_PREFIX L"vl::glr::json::JsonNodeListSerializer::Deserialize(Ptr<Parser>, const WString&, SourceType&)#"
				auto value = JsonParse(source, *parser.Obj());
				auto array = value.Cast<JsonArray>();
				CHECK_ERROR(array, ERROR_MESSAGE_PREFIX L"The serialized channel package should be a JsonArray.");

				dest.Clear();
				for (auto&& package : array->items)
				{
					dest.Add(package);
				}
#undef ERROR_MESSAGE_PREFIX
			}
		}
	}
}
