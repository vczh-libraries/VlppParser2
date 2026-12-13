#include "TraceManager.h"

namespace vl
{
	namespace glr
	{
		namespace automaton
		{
			using namespace collections;

#define NEW_MERGE_STACK_MAGIC_COUNTER (void)(MergeStack_MagicCounter++)

/***********************************************************************
IterateStackWithDependency
***********************************************************************/

			template<typename TCallback>
			void TraceManager::IterateStackWithDependency(Ref<InsExec_StackRefLink>(InsExec_Stack::* dependencies), TCallback&& callback)
			{
				NEW_MERGE_STACK_MAGIC_COUNTER;
				auto stackMagicCounter = MergeStack_MagicCounter;

				// Shared fields can be reached at different depths. Finish each dependency
				// before its owner, even if another path reaches it in fewer steps.
				List<Pair<InsExec_Stack*, Ref<InsExec_StackRefLink>>> visiting;
				auto visit = [&](InsExec_Stack* stack)
				{
					if (stack->mergeCounter == stackMagicCounter) return;
					stack->mergeCounter = stackMagicCounter;
					visiting.Add({ stack, stack->*dependencies });
				};

				auto currentStackRef = firstStack;
				while (currentStackRef != nullref)
				{
					auto currentStack = GetInsExec_Stack(currentStackRef);
					currentStackRef = currentStack->previous;
					visit(currentStack);
					while (visiting.Count() > 0)
					{
						auto&& [stack, next] = visiting[visiting.Count() - 1];
						if (next == nullref)
						{
							callback(stack);
							visiting.RemoveAt(visiting.Count() - 1);
						}
						else
						{
							auto link = GetInsExec_StackRefLink(next);
							next = link->previous;
							visit(GetInsExec_Stack(link->id));
						}
					}
				}
			}

/***********************************************************************
SummarizeEarilestLocalInsRefs
***********************************************************************/

			void TraceManager::SummarizeEarilestLocalInsRefs()
			{
				IterateStackWithDependency(&InsExec_Stack::useFromStacks, [this](InsExec_Stack* stack)
				{
					SortedList<InsRef> insRefs;
					auto currentStackRefLink = stack->useFromStacks;
					while (currentStackRefLink != nullref)
					{
						auto stackRefLink = GetInsExec_StackRefLink(currentStackRefLink);
						currentStackRefLink = stackRefLink->previous;

						auto useFromStack = GetInsExec_Stack(stackRefLink->id);
						UpdateTopTrace(stack->summarizing.earliestLocalInsRef, useFromStack->summarizing.earliestLocalInsRef);
						CollectInsRefs(insRefs, useFromStack->summarizing.indirectCreateObjectInsRefs);
					}
					UpdateTopTrace(stack->summarizing.earliestLocalInsRef, stack->beginInsRef);
					CollectInsRefs(insRefs, stack->createObjectInsRefs);

					for (auto insRef : insRefs)
					{
						PushInsRefLink(stack->summarizing.indirectCreateObjectInsRefs, insRef);
					}
				});
			}

/***********************************************************************
SummarizeEarilestStackInsRefs
***********************************************************************/

			void TraceManager::SummarizeEarilestStackInsRefs()
			{
				{
					auto currentStackRef = firstStack;
					while (currentStackRef != nullref)
					{
						auto currentStack = GetInsExec_Stack(currentStackRef);
						currentStackRef = currentStack->previous;

						currentStack->allDependentStacks = JoinStackRefLink(currentStack->fieldStacks, currentStack->useFromStacks);
					}
				}
				IterateStackWithDependency(&InsExec_Stack::allDependentStacks, [this](InsExec_Stack* stack)
				{
					auto currentStackRefLink = stack->allDependentStacks;
					while (currentStackRefLink != nullref)
					{
						auto stackRefLink = GetInsExec_StackRefLink(currentStackRefLink);
						currentStackRefLink = stackRefLink->previous;

						auto fieldStack = GetInsExec_Stack(stackRefLink->id);
						UpdateTopTrace(stack->summarizing.earliestStackInsRef, fieldStack->summarizing.earliestStackInsRef);
					}
					UpdateTopTrace(stack->summarizing.earliestStackInsRef, stack->summarizing.earliestLocalInsRef);
				});
			}

/***********************************************************************
SummarizeEarilestInsRefs
***********************************************************************/

			void TraceManager::SummarizeEarilestInsRefs()
			{
				List<InsExec_Stack*> indirectStacks;

				// traverse through all stacks
				auto currentStackRef = firstStack;
				while (currentStackRef != nullref)
				{
					auto currentStack = GetInsExec_Stack(currentStackRef);
					currentStackRef = currentStack->previous;

					indirectStacks.Clear();
					indirectStacks.Add(currentStack);

					// traverse through all useFromStacks recursively
					for (vint i = 0; i < indirectStacks.Count(); i++)
					{
						auto stack = indirectStacks[i];
						// if earliestInsRef could be refreshed, propogate it into useFromStacks
						if (!UpdateTopTrace(stack->summarizing.earliestInsRef, currentStack->summarizing.earliestStackInsRef))
						{
							continue;
						}

						if (stack == currentStack)
						{
							stack->summarizing.bottomInsRefs = JoinInsRefLink(stack->endWithCreateInsRefs, stack->endWithReuseInsRefs);
						}
						else
						{
							stack->summarizing.bottomInsRefs = currentStack->summarizing.bottomInsRefs;
						}

						auto currentInsRefLink = stack->useFromStacks;
						while (currentInsRefLink != nullref)
						{
							auto insRefLink = GetInsExec_StackRefLink(currentInsRefLink);
							currentInsRefLink = insRefLink->previous;

							auto useFromStack = GetInsExec_Stack(insRefLink->id);
							indirectStacks.Add(useFromStack);
						}
					}
				}
			}

/***********************************************************************
SummarizeInstructionRange
***********************************************************************/

			bool TraceManager::UpdateTopTrace(InsRef& topInsRef, InsRef newInsRef)
			{
				if (
					topInsRef.trace == nullref ||
					topInsRef.trace > newInsRef.trace ||
					(topInsRef.trace == newInsRef.trace && topInsRef.ins > newInsRef.ins)
					)
				{
					topInsRef = newInsRef;
					return true;
				}
				else
				{
					return false;
				}
			}

			void TraceManager::CollectInsRefs(collections::SortedList<InsRef>& insRefs, Ref<InsExec_InsRefLink> link)
			{
				auto currentInsRefLink = link;
				while (currentInsRefLink != nullref)
				{
					auto insRefLink = GetInsExec_InsRefLink(currentInsRefLink);
					currentInsRefLink = insRefLink->previous;

					if (!insRefs.Contains(insRefLink->insRef))
					{
						insRefs.Add(insRefLink->insRef);
					}
				}
			}

			void TraceManager::SummarizeInstructionRange()
			{
				SummarizeEarilestLocalInsRefs();
				SummarizeEarilestStackInsRefs();
				SummarizeEarilestInsRefs();
			}

#undef NEW_MERGE_STACK_MAGIC_COUNTER
		}
	}
}