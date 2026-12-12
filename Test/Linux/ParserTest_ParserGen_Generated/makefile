.PHONY: all clean pre-build
.DEFAULT_GOAL := all

CPP_TARGET=./Bin/UnitTest
CPP_OBJECTS=./Obj/Vlpp.o ./Obj/Vlpp.Linux.o ./Obj/VlppOS.o ./Obj/VlppOS.Linux.o ./Obj/VlppReflection.o ./Obj/VlppRegex.o ./Obj/AstBase.o ./Obj/AstPrint.o ./Obj/Executable.o ./Obj/SyntaxBase.o ./Obj/TmPtr_AllocateExecutionData.o ./Obj/TmPtr_BuildAmbiguityStructures.o ./Obj/TmPtr_PartialExecuteTraces.o ./Obj/TmPtr_PartialExecuteTraces_SummarizeInstructionRange.o ./Obj/TmPtr_PartialExecuteTraces_EnsureInsExecContextCompatible.o ./Obj/TmPtr_PartialExecuteTraces_MergeInsExecContext.o ./Obj/TmPtr_PartialExecuteTraces_PartialExecuteOrdinaryTrace.o ./Obj/TmRa.o ./Obj/TmRa_BuildExecutionOrder.o ./Obj/TmRa_CheckMergeTraces.o ./Obj/TraceManager.o ./Obj/TraceManager_Common.o ./Obj/TraceManager_ExecuteTrace.o ./Obj/TmInput.o ./Obj/TmInput_Ambiguity.o ./Obj/TmInput_Competition.o ./Obj/TmInput_ReturnStack.o ./Obj/TmInput_Walk.o ./Obj/TmPtr.o ./Obj/JsonAst.o ./Obj/JsonAst_Builder.o ./Obj/JsonAst_Copy.o ./Obj/JsonAst_Empty.o ./Obj/JsonAst_Json.o ./Obj/JsonAst_Traverse.o ./Obj/JsonParser.o ./Obj/Json_Assembler.o ./Obj/Json_Lexer.o ./Obj/GlrJson.o ./Obj/BinaryOpExprAst.o ./Obj/BinaryOpExprAst_Builder.o ./Obj/BinaryOpExprAst_Copy.o ./Obj/BinaryOpExprAst_Empty.o ./Obj/BinaryOpExprAst_Json.o ./Obj/BinaryOpExprAst_Traverse.o ./Obj/BinaryOpModuleParser.o ./Obj/BinaryOp_Assembler.o ./Obj/BinaryOp_Lexer.o ./Obj/CalculatorExprAst.o ./Obj/CalculatorExprAst_Builder.o ./Obj/CalculatorExprAst_Copy.o ./Obj/CalculatorExprAst_Empty.o ./Obj/CalculatorExprAst_Json.o ./Obj/CalculatorExprAst_Traverse.o ./Obj/CalculatorModuleParser.o ./Obj/Calculator_Assembler.o ./Obj/Calculator_Lexer.o ./Obj/Feature_BOFeatureAst.o ./Obj/Feature_BOFeatureAst_Builder.o ./Obj/Feature_BOFeatureAst_Copy.o ./Obj/Feature_BOFeatureAst_Empty.o ./Obj/Feature_BOFeatureAst_Json.o ./Obj/Feature_BOFeatureAst_Traverse.o ./Obj/Feature_BOModuleParser.o ./Obj/Feature_BO_Assembler.o ./Obj/Feature_BO_Lexer.o ./Obj/Feature_CLFeatureAst.o ./Obj/Feature_CLFeatureAst_Builder.o ./Obj/Feature_CLFeatureAst_Copy.o ./Obj/Feature_CLFeatureAst_Empty.o ./Obj/Feature_CLFeatureAst_Json.o ./Obj/Feature_CLFeatureAst_Traverse.o ./Obj/Feature_CLModuleParser.o ./Obj/Feature_CL_Assembler.o ./Obj/Feature_CL_Lexer.o ./Obj/Feature_EROFeatureAst.o ./Obj/Feature_EROFeatureAst_Builder.o ./Obj/Feature_EROFeatureAst_Copy.o ./Obj/Feature_EROFeatureAst_Empty.o ./Obj/Feature_EROFeatureAst_Json.o ./Obj/Feature_EROFeatureAst_Traverse.o ./Obj/Feature_EROModuleParser.o ./Obj/Feature_ERO_Assembler.o ./Obj/Feature_ERO_Lexer.o ./Obj/Feature_FAFeatureAst.o ./Obj/Feature_FAFeatureAst_Builder.o ./Obj/Feature_FAFeatureAst_Copy.o ./Obj/Feature_FAFeatureAst_Empty.o ./Obj/Feature_FAFeatureAst_Json.o ./Obj/Feature_FAFeatureAst_Traverse.o ./Obj/Feature_FAModuleParser.o ./Obj/Feature_FA_Assembler.o ./Obj/Feature_FA_Lexer.o ./Obj/Feature_NOMinusFeatureAst.o ./Obj/Feature_NOMinusFeatureAst_Builder.o ./Obj/Feature_NOMinusFeatureAst_Copy.o ./Obj/Feature_NOMinusFeatureAst_Empty.o ./Obj/Feature_NOMinusFeatureAst_Json.o ./Obj/Feature_NOMinusFeatureAst_Traverse.o ./Obj/Feature_NOMinusModuleParser.o ./Obj/Feature_NOMinus_Assembler.o ./Obj/Feature_NOMinus_Lexer.o ./Obj/Feature_NOPlusFeatureAst.o ./Obj/Feature_NOPlusFeatureAst_Builder.o ./Obj/Feature_NOPlusFeatureAst_Copy.o ./Obj/Feature_NOPlusFeatureAst_Empty.o ./Obj/Feature_NOPlusFeatureAst_Json.o ./Obj/Feature_NOPlusFeatureAst_Traverse.o ./Obj/Feature_NOPlusModuleParser.o ./Obj/Feature_NOPlus_Assembler.o ./Obj/Feature_NOPlus_Lexer.o ./Obj/Feature_NOFeatureAst.o ./Obj/Feature_NOFeatureAst_Builder.o ./Obj/Feature_NOFeatureAst_Copy.o ./Obj/Feature_NOFeatureAst_Empty.o ./Obj/Feature_NOFeatureAst_Json.o ./Obj/Feature_NOFeatureAst_Traverse.o ./Obj/Feature_NOModuleParser.o ./Obj/Feature_NO_Assembler.o ./Obj/Feature_NO_Lexer.o ./Obj/Feature_OptMinusFeatureAst.o ./Obj/Feature_OptMinusFeatureAst_Builder.o ./Obj/Feature_OptMinusFeatureAst_Copy.o ./Obj/Feature_OptMinusFeatureAst_Empty.o ./Obj/Feature_OptMinusFeatureAst_Json.o ./Obj/Feature_OptMinusFeatureAst_Traverse.o ./Obj/Feature_OptMinusModuleParser.o ./Obj/Feature_OptMinus_Assembler.o ./Obj/Feature_OptMinus_Lexer.o ./Obj/Feature_OptPlusFeatureAst.o ./Obj/Feature_OptPlusFeatureAst_Builder.o ./Obj/Feature_OptPlusFeatureAst_Copy.o ./Obj/Feature_OptPlusFeatureAst_Empty.o ./Obj/Feature_OptPlusFeatureAst_Json.o ./Obj/Feature_OptPlusFeatureAst_Traverse.o ./Obj/Feature_OptPlusModuleParser.o ./Obj/Feature_OptPlus_Assembler.o ./Obj/Feature_OptPlus_Lexer.o ./Obj/Feature_OptFeatureAst.o ./Obj/Feature_OptFeatureAst_Builder.o ./Obj/Feature_OptFeatureAst_Copy.o ./Obj/Feature_OptFeatureAst_Empty.o ./Obj/Feature_OptFeatureAst_Json.o ./Obj/Feature_OptFeatureAst_Traverse.o ./Obj/Feature_OptModuleParser.o ./Obj/Feature_Opt_Assembler.o ./Obj/Feature_Opt_Lexer.o ./Obj/Feature_PbaFeatureAst.o ./Obj/Feature_PbaFeatureAst_Builder.o ./Obj/Feature_PbaFeatureAst_Copy.o ./Obj/Feature_PbaFeatureAst_Empty.o ./Obj/Feature_PbaFeatureAst_Json.o ./Obj/Feature_PbaFeatureAst_Traverse.o ./Obj/Feature_PbaModuleParser.o ./Obj/Feature_Pba_Assembler.o ./Obj/Feature_Pba_Lexer.o ./Obj/Feature_PwaFeatureAst.o ./Obj/Feature_PwaFeatureAst_Builder.o ./Obj/Feature_PwaFeatureAst_Copy.o ./Obj/Feature_PwaFeatureAst_Empty.o ./Obj/Feature_PwaFeatureAst_Json.o ./Obj/Feature_PwaFeatureAst_Traverse.o ./Obj/Feature_PwaModuleParser.o ./Obj/Feature_Pwa_Assembler.o ./Obj/Feature_Pwa_Lexer.o ./Obj/Feature_PwlFeatureAst.o ./Obj/Feature_PwlFeatureAst_Builder.o ./Obj/Feature_PwlFeatureAst_Copy.o ./Obj/Feature_PwlFeatureAst_Empty.o ./Obj/Feature_PwlFeatureAst_Json.o ./Obj/Feature_PwlFeatureAst_Traverse.o ./Obj/Feature_PwlModuleParser.o ./Obj/Feature_Pwl_Assembler.o ./Obj/Feature_Pwl_Lexer.o ./Obj/GenericAmbiguityExprAst.o ./Obj/GenericAmbiguityExprAst_Builder.o ./Obj/GenericAmbiguityExprAst_Copy.o ./Obj/GenericAmbiguityExprAst_Empty.o ./Obj/GenericAmbiguityExprAst_Json.o ./Obj/GenericAmbiguityExprAst_Traverse.o ./Obj/GenericAmbiguityModuleParser.o ./Obj/GenericAmbiguity_Assembler.o ./Obj/GenericAmbiguity_Lexer.o ./Obj/IfElseAmbiguity2ModuleParser.o ./Obj/IfElseAmbiguity2StatAst.o ./Obj/IfElseAmbiguity2StatAst_Builder.o ./Obj/IfElseAmbiguity2StatAst_Copy.o ./Obj/IfElseAmbiguity2StatAst_Empty.o ./Obj/IfElseAmbiguity2StatAst_Json.o ./Obj/IfElseAmbiguity2StatAst_Traverse.o ./Obj/IfElseAmbiguity2_Assembler.o ./Obj/IfElseAmbiguity2_Lexer.o ./Obj/IfElseAmbiguityOnStat2ModuleParser.o ./Obj/IfElseAmbiguityOnStat2StatAst.o ./Obj/IfElseAmbiguityOnStat2StatAst_Builder.o ./Obj/IfElseAmbiguityOnStat2StatAst_Copy.o ./Obj/IfElseAmbiguityOnStat2StatAst_Empty.o ./Obj/IfElseAmbiguityOnStat2StatAst_Json.o ./Obj/IfElseAmbiguityOnStat2StatAst_Traverse.o ./Obj/IfElseAmbiguityOnStat2_Assembler.o ./Obj/IfElseAmbiguityOnStat2_Lexer.o ./Obj/IfElseAmbiguityOnStatModuleParser.o ./Obj/IfElseAmbiguityOnStatStatAst.o ./Obj/IfElseAmbiguityOnStatStatAst_Builder.o ./Obj/IfElseAmbiguityOnStatStatAst_Copy.o ./Obj/IfElseAmbiguityOnStatStatAst_Empty.o ./Obj/IfElseAmbiguityOnStatStatAst_Json.o ./Obj/IfElseAmbiguityOnStatStatAst_Traverse.o ./Obj/IfElseAmbiguityOnStat_Assembler.o ./Obj/IfElseAmbiguityOnStat_Lexer.o ./Obj/IfElseAmbiguityModuleParser.o ./Obj/IfElseAmbiguityStatAst.o ./Obj/IfElseAmbiguityStatAst_Builder.o ./Obj/IfElseAmbiguityStatAst_Copy.o ./Obj/IfElseAmbiguityStatAst_Empty.o ./Obj/IfElseAmbiguityStatAst_Json.o ./Obj/IfElseAmbiguityStatAst_Traverse.o ./Obj/IfElseAmbiguity_Assembler.o ./Obj/IfElseAmbiguity_Lexer.o ./Obj/IfElseManualModuleParser.o ./Obj/IfElseManualStatAst.o ./Obj/IfElseManualStatAst_Builder.o ./Obj/IfElseManualStatAst_Copy.o ./Obj/IfElseManualStatAst_Empty.o ./Obj/IfElseManualStatAst_Json.o ./Obj/IfElseManualStatAst_Traverse.o ./Obj/IfElseManual_Assembler.o ./Obj/IfElseManual_Lexer.o ./Obj/IfElsePriorityModuleParser.o ./Obj/IfElsePriorityStatAst.o ./Obj/IfElsePriorityStatAst_Builder.o ./Obj/IfElsePriorityStatAst_Copy.o ./Obj/IfElsePriorityStatAst_Empty.o ./Obj/IfElsePriorityStatAst_Json.o ./Obj/IfElsePriorityStatAst_Traverse.o ./Obj/IfElsePriority_Assembler.o ./Obj/IfElsePriority_Lexer.o ./Obj/IfElseSwitchModuleParser.o ./Obj/IfElseSwitchStatAst.o ./Obj/IfElseSwitchStatAst_Builder.o ./Obj/IfElseSwitchStatAst_Copy.o ./Obj/IfElseSwitchStatAst_Empty.o ./Obj/IfElseSwitchStatAst_Json.o ./Obj/IfElseSwitchStatAst_Traverse.o ./Obj/IfElseSwitch_Assembler.o ./Obj/IfElseSwitch_Lexer.o ./Obj/LogAutomaton.o ./Obj/LogTrace.o ./Obj/PrefixMerge5_PmModuleParser.o ./Obj/PrefixMerge5_PmTypeOrExpr.o ./Obj/PrefixMerge5_PmTypeOrExpr_Builder.o ./Obj/PrefixMerge5_PmTypeOrExpr_Copy.o ./Obj/PrefixMerge5_PmTypeOrExpr_Empty.o ./Obj/PrefixMerge5_PmTypeOrExpr_Json.o ./Obj/PrefixMerge5_PmTypeOrExpr_Traverse.o ./Obj/PrefixMerge5_Pm_Assembler.o ./Obj/PrefixMerge5_Pm_Lexer.o ./Obj/PrefixMerge6_Pm2ModuleParser.o ./Obj/PrefixMerge6_Pm2TypeOrExpr.o ./Obj/PrefixMerge6_Pm2TypeOrExpr_Builder.o ./Obj/PrefixMerge6_Pm2TypeOrExpr_Copy.o ./Obj/PrefixMerge6_Pm2TypeOrExpr_Empty.o ./Obj/PrefixMerge6_Pm2TypeOrExpr_Json.o ./Obj/PrefixMerge6_Pm2TypeOrExpr_Traverse.o ./Obj/PrefixMerge6_Pm2_Assembler.o ./Obj/PrefixMerge6_Pm2_Lexer.o ./Obj/PrefixMerge7_PmSwitchModuleParser.o ./Obj/PrefixMerge7_PmSwitchTypeOrExpr.o ./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Builder.o ./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Copy.o ./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Empty.o ./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Json.o ./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Traverse.o ./Obj/PrefixMerge7_PmSwitch_Assembler.o ./Obj/PrefixMerge7_PmSwitch_Lexer.o ./Obj/PrefixMerge8_PmVariadicModuleParser.o ./Obj/PrefixMerge8_PmVariadicTypeOrExpr.o ./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Builder.o ./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Copy.o ./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Empty.o ./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Json.o ./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Traverse.o ./Obj/PrefixMerge8_PmVariadic_Assembler.o ./Obj/PrefixMerge8_PmVariadic_Lexer.o ./Obj/PrefixMerge9_PmLoopFile.o ./Obj/PrefixMerge9_PmLoopFile_Builder.o ./Obj/PrefixMerge9_PmLoopFile_Copy.o ./Obj/PrefixMerge9_PmLoopFile_Empty.o ./Obj/PrefixMerge9_PmLoopFile_Json.o ./Obj/PrefixMerge9_PmLoopFile_Traverse.o ./Obj/PrefixMerge9_PmLoopModuleParser.o ./Obj/PrefixMerge9_PmLoop_Assembler.o ./Obj/PrefixMerge9_PmLoop_Lexer.o ./Obj/MemberPointerScopeTypeAst.o ./Obj/MemberPointerScopeTypeAst_Builder.o ./Obj/MemberPointerScopeTypeAst_Copy.o ./Obj/MemberPointerScopeTypeAst_Empty.o ./Obj/MemberPointerScopeTypeAst_Json.o ./Obj/MemberPointerScopeTypeAst_Traverse.o ./Obj/MemberPointerScopeModuleParser.o ./Obj/MemberPointerScope_Assembler.o ./Obj/MemberPointerScope_Lexer.o ./Obj/CommonMain.o ./Obj/TestParser_Generated.o

CPP_WASM_PTHREAD_POOL_SIZE=32
CPP_COMPILE_OPTIONS=-I ../../../Import
include $(VCPROOT)/vl/makefile-cpp

pre-build:
	if ! [ -d ./Bin ]; then mkdir ./Bin; fi
	if ! [ -d ./Obj ]; then mkdir ./Obj; fi
	if ! [ -d ./Coverage ]; then mkdir ./Coverage; fi
	if ! [ -d ../../Output ]; then mkdir ../../Output; fi

clean:
	if [ -d ./Bin ]; then rm -r ./Bin; fi
	if [ -d ./Obj ]; then rm -r ./Obj; fi
	if [ -d ./Coverage ]; then rm -r ./Coverage; fi
	if [ -d ./../../Output ]; then rm -r ../../Output; fi

all:pre-build ./Bin/UnitTest

$(CPP_TARGET) $(CPP_OBJECTS): | pre-build

$(CPP_TARGET):$(CPP_OBJECTS)
	$(CPP_LINK)

./Obj/Vlpp.o: ../../../Import/Vlpp.cpp
	$(CPP_COMPILE)

./Obj/Vlpp.Linux.o: ../../../Import/Vlpp.Linux.cpp
	$(CPP_COMPILE)

./Obj/VlppOS.o: ../../../Import/VlppOS.cpp
	$(CPP_COMPILE)

./Obj/VlppOS.Linux.o: ../../../Import/VlppOS.Linux.cpp
	$(CPP_COMPILE)

./Obj/VlppReflection.o: ../../../Import/VlppReflection.cpp
	$(CPP_COMPILE)

./Obj/VlppRegex.o: ../../../Import/VlppRegex.cpp
	$(CPP_COMPILE)

./Obj/AstBase.o: ../../../Source/AstBase.cpp
	$(CPP_COMPILE)

./Obj/AstPrint.o: ../../../Source/AstPrint.cpp
	$(CPP_COMPILE)

./Obj/Executable.o: ../../../Source/Executable.cpp
	$(CPP_COMPILE)

./Obj/SyntaxBase.o: ../../../Source/SyntaxBase.cpp
	$(CPP_COMPILE)

./Obj/TmPtr_AllocateExecutionData.o: ../../../Source/TraceManager/TmPtr_AllocateExecutionData.cpp
	$(CPP_COMPILE)

./Obj/TmPtr_BuildAmbiguityStructures.o: ../../../Source/TraceManager/TmPtr_BuildAmbiguityStructures.cpp
	$(CPP_COMPILE)

./Obj/TmPtr_PartialExecuteTraces.o: ../../../Source/TraceManager/TmPtr_PartialExecuteTraces.cpp
	$(CPP_COMPILE)

./Obj/TmPtr_PartialExecuteTraces_SummarizeInstructionRange.o: ../../../Source/TraceManager/TmPtr_PartialExecuteTraces_SummarizeInstructionRange.cpp
	$(CPP_COMPILE)

./Obj/TmPtr_PartialExecuteTraces_EnsureInsExecContextCompatible.o: ../../../Source/TraceManager/TmPtr_PartialExecuteTraces_EnsureInsExecContextCompatible.cpp
	$(CPP_COMPILE)

./Obj/TmPtr_PartialExecuteTraces_MergeInsExecContext.o: ../../../Source/TraceManager/TmPtr_PartialExecuteTraces_MergeInsExecContext.cpp
	$(CPP_COMPILE)

./Obj/TmPtr_PartialExecuteTraces_PartialExecuteOrdinaryTrace.o: ../../../Source/TraceManager/TmPtr_PartialExecuteTraces_PartialExecuteOrdinaryTrace.cpp
	$(CPP_COMPILE)

./Obj/TmRa.o: ../../../Source/TraceManager/TmRa.cpp
	$(CPP_COMPILE)

./Obj/TmRa_BuildExecutionOrder.o: ../../../Source/TraceManager/TmRa_BuildExecutionOrder.cpp
	$(CPP_COMPILE)

./Obj/TmRa_CheckMergeTraces.o: ../../../Source/TraceManager/TmRa_CheckMergeTraces.cpp
	$(CPP_COMPILE)

./Obj/TraceManager.o: ../../../Source/TraceManager/TraceManager.cpp
	$(CPP_COMPILE)

./Obj/TraceManager_Common.o: ../../../Source/TraceManager/TraceManager_Common.cpp
	$(CPP_COMPILE)

./Obj/TraceManager_ExecuteTrace.o: ../../../Source/TraceManager/TraceManager_ExecuteTrace.cpp
	$(CPP_COMPILE)

./Obj/TmInput.o: ../../../Source/TraceManager/TmInput.cpp
	$(CPP_COMPILE)

./Obj/TmInput_Ambiguity.o: ../../../Source/TraceManager/TmInput_Ambiguity.cpp
	$(CPP_COMPILE)

./Obj/TmInput_Competition.o: ../../../Source/TraceManager/TmInput_Competition.cpp
	$(CPP_COMPILE)

./Obj/TmInput_ReturnStack.o: ../../../Source/TraceManager/TmInput_ReturnStack.cpp
	$(CPP_COMPILE)

./Obj/TmInput_Walk.o: ../../../Source/TraceManager/TmInput_Walk.cpp
	$(CPP_COMPILE)

./Obj/TmPtr.o: ../../../Source/TraceManager/TmPtr.cpp
	$(CPP_COMPILE)

./Obj/JsonAst.o: ../../../Source/Json/Generated/JsonAst.cpp
	$(CPP_COMPILE)

./Obj/JsonAst_Builder.o: ../../../Source/Json/Generated/JsonAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/JsonAst_Copy.o: ../../../Source/Json/Generated/JsonAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/JsonAst_Empty.o: ../../../Source/Json/Generated/JsonAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/JsonAst_Json.o: ../../../Source/Json/Generated/JsonAst_Json.cpp
	$(CPP_COMPILE)

./Obj/JsonAst_Traverse.o: ../../../Source/Json/Generated/JsonAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/JsonParser.o: ../../../Source/Json/Generated/JsonParser.cpp
	$(CPP_COMPILE)

./Obj/Json_Assembler.o: ../../../Source/Json/Generated/Json_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Json_Lexer.o: ../../../Source/Json/Generated/Json_Lexer.cpp
	$(CPP_COMPILE)

./Obj/GlrJson.o: ../../../Source/Json/GlrJson.cpp
	$(CPP_COMPILE)

./Obj/BinaryOpExprAst.o: ../../Source/BinaryOp/Generated/BinaryOpExprAst.cpp
	$(CPP_COMPILE)

./Obj/BinaryOpExprAst_Builder.o: ../../Source/BinaryOp/Generated/BinaryOpExprAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/BinaryOpExprAst_Copy.o: ../../Source/BinaryOp/Generated/BinaryOpExprAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/BinaryOpExprAst_Empty.o: ../../Source/BinaryOp/Generated/BinaryOpExprAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/BinaryOpExprAst_Json.o: ../../Source/BinaryOp/Generated/BinaryOpExprAst_Json.cpp
	$(CPP_COMPILE)

./Obj/BinaryOpExprAst_Traverse.o: ../../Source/BinaryOp/Generated/BinaryOpExprAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/BinaryOpModuleParser.o: ../../Source/BinaryOp/Generated/BinaryOpModuleParser.cpp
	$(CPP_COMPILE)

./Obj/BinaryOp_Assembler.o: ../../Source/BinaryOp/Generated/BinaryOp_Assembler.cpp
	$(CPP_COMPILE)

./Obj/BinaryOp_Lexer.o: ../../Source/BinaryOp/Generated/BinaryOp_Lexer.cpp
	$(CPP_COMPILE)

./Obj/CalculatorExprAst.o: ../../Source/Calculator/Generated/CalculatorExprAst.cpp
	$(CPP_COMPILE)

./Obj/CalculatorExprAst_Builder.o: ../../Source/Calculator/Generated/CalculatorExprAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/CalculatorExprAst_Copy.o: ../../Source/Calculator/Generated/CalculatorExprAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/CalculatorExprAst_Empty.o: ../../Source/Calculator/Generated/CalculatorExprAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/CalculatorExprAst_Json.o: ../../Source/Calculator/Generated/CalculatorExprAst_Json.cpp
	$(CPP_COMPILE)

./Obj/CalculatorExprAst_Traverse.o: ../../Source/Calculator/Generated/CalculatorExprAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/CalculatorModuleParser.o: ../../Source/Calculator/Generated/CalculatorModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Calculator_Assembler.o: ../../Source/Calculator/Generated/Calculator_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Calculator_Lexer.o: ../../Source/Calculator/Generated/Calculator_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_BOFeatureAst.o: ../../Source/Feature_BO/Generated/Feature_BOFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_BOFeatureAst_Builder.o: ../../Source/Feature_BO/Generated/Feature_BOFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_BOFeatureAst_Copy.o: ../../Source/Feature_BO/Generated/Feature_BOFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_BOFeatureAst_Empty.o: ../../Source/Feature_BO/Generated/Feature_BOFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_BOFeatureAst_Json.o: ../../Source/Feature_BO/Generated/Feature_BOFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_BOFeatureAst_Traverse.o: ../../Source/Feature_BO/Generated/Feature_BOFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_BOModuleParser.o: ../../Source/Feature_BO/Generated/Feature_BOModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_BO_Assembler.o: ../../Source/Feature_BO/Generated/Feature_BO_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_BO_Lexer.o: ../../Source/Feature_BO/Generated/Feature_BO_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_CLFeatureAst.o: ../../Source/Feature_CL/Generated/Feature_CLFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_CLFeatureAst_Builder.o: ../../Source/Feature_CL/Generated/Feature_CLFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_CLFeatureAst_Copy.o: ../../Source/Feature_CL/Generated/Feature_CLFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_CLFeatureAst_Empty.o: ../../Source/Feature_CL/Generated/Feature_CLFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_CLFeatureAst_Json.o: ../../Source/Feature_CL/Generated/Feature_CLFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_CLFeatureAst_Traverse.o: ../../Source/Feature_CL/Generated/Feature_CLFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_CLModuleParser.o: ../../Source/Feature_CL/Generated/Feature_CLModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_CL_Assembler.o: ../../Source/Feature_CL/Generated/Feature_CL_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_CL_Lexer.o: ../../Source/Feature_CL/Generated/Feature_CL_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_EROFeatureAst.o: ../../Source/Feature_ERO/Generated/Feature_EROFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_EROFeatureAst_Builder.o: ../../Source/Feature_ERO/Generated/Feature_EROFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_EROFeatureAst_Copy.o: ../../Source/Feature_ERO/Generated/Feature_EROFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_EROFeatureAst_Empty.o: ../../Source/Feature_ERO/Generated/Feature_EROFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_EROFeatureAst_Json.o: ../../Source/Feature_ERO/Generated/Feature_EROFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_EROFeatureAst_Traverse.o: ../../Source/Feature_ERO/Generated/Feature_EROFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_EROModuleParser.o: ../../Source/Feature_ERO/Generated/Feature_EROModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_ERO_Assembler.o: ../../Source/Feature_ERO/Generated/Feature_ERO_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_ERO_Lexer.o: ../../Source/Feature_ERO/Generated/Feature_ERO_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_FAFeatureAst.o: ../../Source/Feature_FA/Generated/Feature_FAFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_FAFeatureAst_Builder.o: ../../Source/Feature_FA/Generated/Feature_FAFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_FAFeatureAst_Copy.o: ../../Source/Feature_FA/Generated/Feature_FAFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_FAFeatureAst_Empty.o: ../../Source/Feature_FA/Generated/Feature_FAFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_FAFeatureAst_Json.o: ../../Source/Feature_FA/Generated/Feature_FAFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_FAFeatureAst_Traverse.o: ../../Source/Feature_FA/Generated/Feature_FAFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_FAModuleParser.o: ../../Source/Feature_FA/Generated/Feature_FAModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_FA_Assembler.o: ../../Source/Feature_FA/Generated/Feature_FA_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_FA_Lexer.o: ../../Source/Feature_FA/Generated/Feature_FA_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinusFeatureAst.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinusFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinusFeatureAst_Builder.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinusFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinusFeatureAst_Copy.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinusFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinusFeatureAst_Empty.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinusFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinusFeatureAst_Json.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinusFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinusFeatureAst_Traverse.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinusFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinusModuleParser.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinusModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinus_Assembler.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinus_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOMinus_Lexer.o: ../../Source/Feature_NOMinus/Generated/Feature_NOMinus_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlusFeatureAst.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlusFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlusFeatureAst_Builder.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlusFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlusFeatureAst_Copy.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlusFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlusFeatureAst_Empty.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlusFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlusFeatureAst_Json.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlusFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlusFeatureAst_Traverse.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlusFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlusModuleParser.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlusModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlus_Assembler.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlus_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOPlus_Lexer.o: ../../Source/Feature_NOPlus/Generated/Feature_NOPlus_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOFeatureAst.o: ../../Source/Feature_NO/Generated/Feature_NOFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOFeatureAst_Builder.o: ../../Source/Feature_NO/Generated/Feature_NOFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOFeatureAst_Copy.o: ../../Source/Feature_NO/Generated/Feature_NOFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOFeatureAst_Empty.o: ../../Source/Feature_NO/Generated/Feature_NOFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOFeatureAst_Json.o: ../../Source/Feature_NO/Generated/Feature_NOFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOFeatureAst_Traverse.o: ../../Source/Feature_NO/Generated/Feature_NOFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_NOModuleParser.o: ../../Source/Feature_NO/Generated/Feature_NOModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_NO_Assembler.o: ../../Source/Feature_NO/Generated/Feature_NO_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_NO_Lexer.o: ../../Source/Feature_NO/Generated/Feature_NO_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinusFeatureAst.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinusFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinusFeatureAst_Builder.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinusFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinusFeatureAst_Copy.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinusFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinusFeatureAst_Empty.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinusFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinusFeatureAst_Json.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinusFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinusFeatureAst_Traverse.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinusFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinusModuleParser.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinusModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinus_Assembler.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinus_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptMinus_Lexer.o: ../../Source/Feature_OptMinus/Generated/Feature_OptMinus_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlusFeatureAst.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlusFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlusFeatureAst_Builder.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlusFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlusFeatureAst_Copy.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlusFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlusFeatureAst_Empty.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlusFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlusFeatureAst_Json.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlusFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlusFeatureAst_Traverse.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlusFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlusModuleParser.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlusModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlus_Assembler.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlus_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptPlus_Lexer.o: ../../Source/Feature_OptPlus/Generated/Feature_OptPlus_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptFeatureAst.o: ../../Source/Feature_Opt/Generated/Feature_OptFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptFeatureAst_Builder.o: ../../Source/Feature_Opt/Generated/Feature_OptFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptFeatureAst_Copy.o: ../../Source/Feature_Opt/Generated/Feature_OptFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptFeatureAst_Empty.o: ../../Source/Feature_Opt/Generated/Feature_OptFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptFeatureAst_Json.o: ../../Source/Feature_Opt/Generated/Feature_OptFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptFeatureAst_Traverse.o: ../../Source/Feature_Opt/Generated/Feature_OptFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_OptModuleParser.o: ../../Source/Feature_Opt/Generated/Feature_OptModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_Opt_Assembler.o: ../../Source/Feature_Opt/Generated/Feature_Opt_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_Opt_Lexer.o: ../../Source/Feature_Opt/Generated/Feature_Opt_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_PbaFeatureAst.o: ../../Source/Feature_Pba/Generated/Feature_PbaFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_PbaFeatureAst_Builder.o: ../../Source/Feature_Pba/Generated/Feature_PbaFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_PbaFeatureAst_Copy.o: ../../Source/Feature_Pba/Generated/Feature_PbaFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_PbaFeatureAst_Empty.o: ../../Source/Feature_Pba/Generated/Feature_PbaFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_PbaFeatureAst_Json.o: ../../Source/Feature_Pba/Generated/Feature_PbaFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_PbaFeatureAst_Traverse.o: ../../Source/Feature_Pba/Generated/Feature_PbaFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_PbaModuleParser.o: ../../Source/Feature_Pba/Generated/Feature_PbaModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_Pba_Assembler.o: ../../Source/Feature_Pba/Generated/Feature_Pba_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_Pba_Lexer.o: ../../Source/Feature_Pba/Generated/Feature_Pba_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwaFeatureAst.o: ../../Source/Feature_Pwa/Generated/Feature_PwaFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwaFeatureAst_Builder.o: ../../Source/Feature_Pwa/Generated/Feature_PwaFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwaFeatureAst_Copy.o: ../../Source/Feature_Pwa/Generated/Feature_PwaFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwaFeatureAst_Empty.o: ../../Source/Feature_Pwa/Generated/Feature_PwaFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwaFeatureAst_Json.o: ../../Source/Feature_Pwa/Generated/Feature_PwaFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwaFeatureAst_Traverse.o: ../../Source/Feature_Pwa/Generated/Feature_PwaFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwaModuleParser.o: ../../Source/Feature_Pwa/Generated/Feature_PwaModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_Pwa_Assembler.o: ../../Source/Feature_Pwa/Generated/Feature_Pwa_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_Pwa_Lexer.o: ../../Source/Feature_Pwa/Generated/Feature_Pwa_Lexer.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwlFeatureAst.o: ../../Source/Feature_Pwl/Generated/Feature_PwlFeatureAst.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwlFeatureAst_Builder.o: ../../Source/Feature_Pwl/Generated/Feature_PwlFeatureAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwlFeatureAst_Copy.o: ../../Source/Feature_Pwl/Generated/Feature_PwlFeatureAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwlFeatureAst_Empty.o: ../../Source/Feature_Pwl/Generated/Feature_PwlFeatureAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwlFeatureAst_Json.o: ../../Source/Feature_Pwl/Generated/Feature_PwlFeatureAst_Json.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwlFeatureAst_Traverse.o: ../../Source/Feature_Pwl/Generated/Feature_PwlFeatureAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/Feature_PwlModuleParser.o: ../../Source/Feature_Pwl/Generated/Feature_PwlModuleParser.cpp
	$(CPP_COMPILE)

./Obj/Feature_Pwl_Assembler.o: ../../Source/Feature_Pwl/Generated/Feature_Pwl_Assembler.cpp
	$(CPP_COMPILE)

./Obj/Feature_Pwl_Lexer.o: ../../Source/Feature_Pwl/Generated/Feature_Pwl_Lexer.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguityExprAst.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguityExprAst.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguityExprAst_Builder.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguityExprAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguityExprAst_Copy.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguityExprAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguityExprAst_Empty.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguityExprAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguityExprAst_Json.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguityExprAst_Json.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguityExprAst_Traverse.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguityExprAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguityModuleParser.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguityModuleParser.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguity_Assembler.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguity_Assembler.cpp
	$(CPP_COMPILE)

./Obj/GenericAmbiguity_Lexer.o: ../../Source/GenericAmbiguity/Generated/GenericAmbiguity_Lexer.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2ModuleParser.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2ModuleParser.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2StatAst.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2StatAst.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2StatAst_Builder.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2StatAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2StatAst_Copy.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2StatAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2StatAst_Empty.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2StatAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2StatAst_Json.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2StatAst_Json.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2StatAst_Traverse.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2StatAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2_Assembler.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2_Assembler.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity2_Lexer.o: ../../Source/IfElseAmbiguity2/Generated/IfElseAmbiguity2_Lexer.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2ModuleParser.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2ModuleParser.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2StatAst.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2StatAst.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2StatAst_Builder.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2StatAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2StatAst_Copy.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2StatAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2StatAst_Empty.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2StatAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2StatAst_Json.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2StatAst_Json.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2StatAst_Traverse.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2StatAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2_Assembler.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2_Assembler.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat2_Lexer.o: ../../Source/IfElseAmbiguityOnStat2/Generated/IfElseAmbiguityOnStat2_Lexer.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStatModuleParser.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStatModuleParser.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStatStatAst.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStatStatAst.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStatStatAst_Builder.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStatStatAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStatStatAst_Copy.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStatStatAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStatStatAst_Empty.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStatStatAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStatStatAst_Json.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStatStatAst_Json.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStatStatAst_Traverse.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStatStatAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat_Assembler.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStat_Assembler.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityOnStat_Lexer.o: ../../Source/IfElseAmbiguityOnStat/Generated/IfElseAmbiguityOnStat_Lexer.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityModuleParser.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguityModuleParser.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityStatAst.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguityStatAst.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityStatAst_Builder.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguityStatAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityStatAst_Copy.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguityStatAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityStatAst_Empty.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguityStatAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityStatAst_Json.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguityStatAst_Json.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguityStatAst_Traverse.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguityStatAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity_Assembler.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguity_Assembler.cpp
	$(CPP_COMPILE)

./Obj/IfElseAmbiguity_Lexer.o: ../../Source/IfElseAmbiguity/Generated/IfElseAmbiguity_Lexer.cpp
	$(CPP_COMPILE)

./Obj/IfElseManualModuleParser.o: ../../Source/IfElseManual/Generated/IfElseManualModuleParser.cpp
	$(CPP_COMPILE)

./Obj/IfElseManualStatAst.o: ../../Source/IfElseManual/Generated/IfElseManualStatAst.cpp
	$(CPP_COMPILE)

./Obj/IfElseManualStatAst_Builder.o: ../../Source/IfElseManual/Generated/IfElseManualStatAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/IfElseManualStatAst_Copy.o: ../../Source/IfElseManual/Generated/IfElseManualStatAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/IfElseManualStatAst_Empty.o: ../../Source/IfElseManual/Generated/IfElseManualStatAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/IfElseManualStatAst_Json.o: ../../Source/IfElseManual/Generated/IfElseManualStatAst_Json.cpp
	$(CPP_COMPILE)

./Obj/IfElseManualStatAst_Traverse.o: ../../Source/IfElseManual/Generated/IfElseManualStatAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/IfElseManual_Assembler.o: ../../Source/IfElseManual/Generated/IfElseManual_Assembler.cpp
	$(CPP_COMPILE)

./Obj/IfElseManual_Lexer.o: ../../Source/IfElseManual/Generated/IfElseManual_Lexer.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriorityModuleParser.o: ../../Source/IfElsePriority/Generated/IfElsePriorityModuleParser.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriorityStatAst.o: ../../Source/IfElsePriority/Generated/IfElsePriorityStatAst.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriorityStatAst_Builder.o: ../../Source/IfElsePriority/Generated/IfElsePriorityStatAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriorityStatAst_Copy.o: ../../Source/IfElsePriority/Generated/IfElsePriorityStatAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriorityStatAst_Empty.o: ../../Source/IfElsePriority/Generated/IfElsePriorityStatAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriorityStatAst_Json.o: ../../Source/IfElsePriority/Generated/IfElsePriorityStatAst_Json.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriorityStatAst_Traverse.o: ../../Source/IfElsePriority/Generated/IfElsePriorityStatAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriority_Assembler.o: ../../Source/IfElsePriority/Generated/IfElsePriority_Assembler.cpp
	$(CPP_COMPILE)

./Obj/IfElsePriority_Lexer.o: ../../Source/IfElsePriority/Generated/IfElsePriority_Lexer.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitchModuleParser.o: ../../Source/IfElseSwitch/Generated/IfElseSwitchModuleParser.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitchStatAst.o: ../../Source/IfElseSwitch/Generated/IfElseSwitchStatAst.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitchStatAst_Builder.o: ../../Source/IfElseSwitch/Generated/IfElseSwitchStatAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitchStatAst_Copy.o: ../../Source/IfElseSwitch/Generated/IfElseSwitchStatAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitchStatAst_Empty.o: ../../Source/IfElseSwitch/Generated/IfElseSwitchStatAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitchStatAst_Json.o: ../../Source/IfElseSwitch/Generated/IfElseSwitchStatAst_Json.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitchStatAst_Traverse.o: ../../Source/IfElseSwitch/Generated/IfElseSwitchStatAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitch_Assembler.o: ../../Source/IfElseSwitch/Generated/IfElseSwitch_Assembler.cpp
	$(CPP_COMPILE)

./Obj/IfElseSwitch_Lexer.o: ../../Source/IfElseSwitch/Generated/IfElseSwitch_Lexer.cpp
	$(CPP_COMPILE)

./Obj/LogAutomaton.o: ../../Source/LogAutomaton.cpp
	$(CPP_COMPILE)

./Obj/LogTrace.o: ../../Source/LogTrace.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_PmModuleParser.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_PmModuleParser.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_PmTypeOrExpr.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_PmTypeOrExpr.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_PmTypeOrExpr_Builder.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_PmTypeOrExpr_Builder.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_PmTypeOrExpr_Copy.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_PmTypeOrExpr_Copy.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_PmTypeOrExpr_Empty.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_PmTypeOrExpr_Empty.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_PmTypeOrExpr_Json.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_PmTypeOrExpr_Json.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_PmTypeOrExpr_Traverse.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_PmTypeOrExpr_Traverse.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_Pm_Assembler.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_Pm_Assembler.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge5_Pm_Lexer.o: ../../Source/PrefixMerge5_Pm/Generated/PrefixMerge5_Pm_Lexer.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2ModuleParser.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2ModuleParser.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2TypeOrExpr.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2TypeOrExpr.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2TypeOrExpr_Builder.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2TypeOrExpr_Builder.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2TypeOrExpr_Copy.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2TypeOrExpr_Copy.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2TypeOrExpr_Empty.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2TypeOrExpr_Empty.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2TypeOrExpr_Json.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2TypeOrExpr_Json.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2TypeOrExpr_Traverse.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2TypeOrExpr_Traverse.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2_Assembler.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2_Assembler.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge6_Pm2_Lexer.o: ../../Source/PrefixMerge6_Pm2/Generated/PrefixMerge6_Pm2_Lexer.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitchModuleParser.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitchModuleParser.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitchTypeOrExpr.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitchTypeOrExpr.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Builder.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitchTypeOrExpr_Builder.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Copy.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitchTypeOrExpr_Copy.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Empty.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitchTypeOrExpr_Empty.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Json.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitchTypeOrExpr_Json.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitchTypeOrExpr_Traverse.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitchTypeOrExpr_Traverse.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitch_Assembler.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitch_Assembler.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge7_PmSwitch_Lexer.o: ../../Source/PrefixMerge7_PmSwitch/Generated/PrefixMerge7_PmSwitch_Lexer.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadicModuleParser.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadicModuleParser.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadicTypeOrExpr.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadicTypeOrExpr.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Builder.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadicTypeOrExpr_Builder.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Copy.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadicTypeOrExpr_Copy.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Empty.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadicTypeOrExpr_Empty.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Json.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadicTypeOrExpr_Json.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadicTypeOrExpr_Traverse.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadicTypeOrExpr_Traverse.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadic_Assembler.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadic_Assembler.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge8_PmVariadic_Lexer.o: ../../Source/PrefixMerge8_PmVariadic/Generated/PrefixMerge8_PmVariadic_Lexer.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoopFile.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoopFile.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoopFile_Builder.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoopFile_Builder.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoopFile_Copy.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoopFile_Copy.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoopFile_Empty.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoopFile_Empty.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoopFile_Json.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoopFile_Json.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoopFile_Traverse.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoopFile_Traverse.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoopModuleParser.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoopModuleParser.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoop_Assembler.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoop_Assembler.cpp
	$(CPP_COMPILE)

./Obj/PrefixMerge9_PmLoop_Lexer.o: ../../Source/PrefixMerge9_PmLoop/Generated/PrefixMerge9_PmLoop_Lexer.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScopeTypeAst.o: ../../Source/MemberPointerScope/Generated/MemberPointerScopeTypeAst.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScopeTypeAst_Builder.o: ../../Source/MemberPointerScope/Generated/MemberPointerScopeTypeAst_Builder.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScopeTypeAst_Copy.o: ../../Source/MemberPointerScope/Generated/MemberPointerScopeTypeAst_Copy.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScopeTypeAst_Empty.o: ../../Source/MemberPointerScope/Generated/MemberPointerScopeTypeAst_Empty.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScopeTypeAst_Json.o: ../../Source/MemberPointerScope/Generated/MemberPointerScopeTypeAst_Json.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScopeTypeAst_Traverse.o: ../../Source/MemberPointerScope/Generated/MemberPointerScopeTypeAst_Traverse.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScopeModuleParser.o: ../../Source/MemberPointerScope/Generated/MemberPointerScopeModuleParser.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScope_Assembler.o: ../../Source/MemberPointerScope/Generated/MemberPointerScope_Assembler.cpp
	$(CPP_COMPILE)

./Obj/MemberPointerScope_Lexer.o: ../../Source/MemberPointerScope/Generated/MemberPointerScope_Lexer.cpp
	$(CPP_COMPILE)

./Obj/CommonMain.o: ../../UnitTest/CommonMain.cpp
	$(CPP_COMPILE)

./Obj/TestParser_Generated.o: ../../UnitTest/ParserTest_ParserGen_Generated/TestParser_Generated.cpp
	$(CPP_COMPILE)
