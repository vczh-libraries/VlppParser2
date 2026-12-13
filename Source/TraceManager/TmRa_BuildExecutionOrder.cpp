#include "TraceManager.h"


namespace vl
{
	namespace glr
	{
		namespace automaton
		{
			using namespace collections;
#define TRACE_MAMAGER_PHRASE L"ResolveAmbiguity/BuildExecutionOrder"

/***********************************************************************
ExecutionStep Operations
***********************************************************************/

			void TraceManager::AppendStepsAfterList(ExecutionStepLinkedList steps, ExecutionStepLinkedList& current)
			{
				if (!steps.first)
				{
					return;
				}
				if (!current.first)
				{
					current = steps;
				}
				else
				{
					steps.first->parent = current.last;
					current.last = steps.last;
				}
			}

			void TraceManager::AppendLeafToTree(ExecutionStep* leaf, ExecutionStepTree& tree)
			{
				if (!tree.firstLeaf)
				{
					tree.firstLeaf = leaf;
					tree.lastLeaf = leaf;
				}
				else
				{
					tree.lastLeaf->leafNext = leaf;
					tree.lastLeaf = leaf;
				}
			}

			ExecutionStepLinkedList TraceManager::ConvertStepTreeToList(ExecutionStepTree tree)
			{
				ExecutionStepLinkedList result;

				// initialize visitCount and copyCount
				{
					Ref<ExecutionStep> currentLeafRef = tree.firstLeaf;
					while (currentLeafRef != nullref)
					{
						auto currentLeaf = GetExecutionStep(currentLeafRef);
						currentLeafRef = currentLeaf->leafNext;

						Ref<ExecutionStep> currentStepRef = currentLeaf;
						while (currentStepRef != nullref)
						{
							auto currentStep = GetExecutionStep(currentStepRef);
							currentStepRef = currentStep->parent;

							currentStep->visitCount = 0;
							currentStep->copyCount = 0;
						}
					}
				}
				{
					Ref<ExecutionStep> currentLeafRef = tree.firstLeaf;
					while (currentLeafRef != nullref)
					{
						auto currentLeaf = GetExecutionStep(currentLeafRef);
						currentLeafRef = currentLeaf->leafNext;

						Ref<ExecutionStep> currentStepRef = currentLeaf;
						while (currentStepRef != nullref)
						{
							auto currentStep = GetExecutionStep(currentStepRef);
							currentStepRef = currentStep->parent;

							currentStep->copyCount++;
						}
					}
				}

				// traverse through each leaf
				// make a list from root to leaf
				// join them
				{
					Ref<ExecutionStep> currentLeafRef = tree.firstLeaf;
					while (currentLeafRef != nullref)
					{
						auto currentLeaf = GetExecutionStep(currentLeafRef);
						currentLeafRef = currentLeaf->leafNext;

						ExecutionStepLinkedList leafList{ currentLeaf,currentLeaf };
						auto walkingStep = currentLeaf;
						while (walkingStep->parent != nullref)
						{
							walkingStep = GetExecutionStep(walkingStep->parent);

							if (++walkingStep->visitCount == walkingStep->copyCount)
							{
								leafList.first = walkingStep;
							}
							else
							{
								auto stepCopy = GetExecutionStep(executionSteps.Allocate());
								static_assert(sizeof(stepCopy->et_i) >= sizeof(stepCopy->et_ra));
								stepCopy->type = walkingStep->type;
								stepCopy->et_i = walkingStep->et_i;
								leafList.first->parent = stepCopy;
								leafList.first = stepCopy;
							}
						}
						AppendStepsAfterList(leafList, result);
					}
				}

				// clean leafPrev and leafNext
				{
					Ref<ExecutionStep> currentLeafRef = tree.firstLeaf;
					while (currentLeafRef != nullref)
					{
						auto currentLeaf = GetExecutionStep(currentLeafRef);
						currentLeafRef = currentLeaf->leafNext;

						currentLeaf->leafNext = nullref;
					}
				}

				return result;
			}

/***********************************************************************
CreateResolveAmbiguityStep
***********************************************************************/

			ExecutionStep* TraceManager::CreateResolveAmbiguityStep(TraceAmbiguity* ta)
			{
				auto taFirst = GetTrace(ta->firstTrace);
				auto taLast = GetTrace(ta->lastTrace);
				auto step = GetExecutionStep(executionSteps.Allocate());
				step->type = ExecutionType::RA_End;
				step->et_ra.type = -1;
				step->et_ra.trace = taLast->allocatedIndex;
				{
					if (typeCallback == nullptr)
					{
						throw TraceException(*this, TRACE_MAMAGER_PHRASE, L"Missing ITypeCallback to resolve the type from multiple objects.");
					}
					auto currentStackLinkRef = ta->bottomCreateObjectStacks;
					while (currentStackLinkRef != nullref)
					{
						auto currentStackLink = GetInsExec_StackRefLink(currentStackLinkRef);
						currentStackLinkRef = currentStackLink->previous;
						auto ieObject = GetInsExec_Stack(currentStackLink->id);

						// find all CreateObject instructions in that stack
						if (ieObject->summarizing.indirectCreateObjectInsRefs == nullref)
						{
							throw TraceException(*this, ieObject, TRACE_MAMAGER_PHRASE, L"indirectCreateObjectInsRefs should not be null.");
						}
						auto coInsRefLink = ieObject->summarizing.indirectCreateObjectInsRefs;
						while (coInsRefLink != nullref)
						{
							auto coInsRef = GetInsExec_InsRefLink(coInsRefLink);
							coInsRefLink = coInsRef->previous;

							auto coTrace = GetTrace(coInsRef->insRef.trace);
							auto coTraceExec = GetTraceExec(coTrace->traceExecRef);
							auto&& coIns = ReadInstruction(coInsRef->insRef.ins, coTraceExec->insLists);
							if (coIns.type != AstInsType::CreateObject || coIns.param == -1)
							{
								throw TraceException(*this, ieObject, TRACE_MAMAGER_PHRASE, L"indirectCreateObjectInsRefs points to an unexpected instruction.");
							}

							if (step->et_ra.type == -1)
							{
								step->et_ra.type = coIns.param;
							}
							else if (step->et_ra.type != coIns.param)
							{
								vint32_t baseClass = typeCallback->FindCommonBaseClass(step->et_ra.type, coIns.param);
								if (baseClass == -1)
								{
									throw UnableToResolveAmbiguityException(
										WString::Unmanaged(L"Unable to resolve ambiguity type from ") +
										typeCallback->GetClassName(step->et_ra.type) +
										WString::Unmanaged(L" and ") +
										typeCallback->GetClassName(coIns.param) +
										WString::Unmanaged(L"."),
										step->et_ra.type,
										coIns.param,
										EnsureTraceWithValidStates(taFirst)->currentTokenIndex,
										EnsureTraceWithValidStates(taLast)->currentTokenIndex
									);
								}
								step->et_ra.type = baseClass;
							}
						}
					}
				}
				return step;
			}

/***********************************************************************
CollectAmbiguityPaths
***********************************************************************/

			void TraceManager::CollectAmbiguityPaths(BSL_Guidance& paths, Trace* first, BSL_Guidance* enclosing, Trace* exclude)
			{
				// A forward segment is either a merge or the unique successor edge
				// of a fork. Walk each segment backwards once, skipping its interior.
				auto begin = GetTrace(GetTraceExec(first->traceExecRef)->branchData.forwardTrace);
				List<Trace*> pending;
				pending.Add(GetTrace(paths.active->lastTrace));
				while (pending.Count())
				{
					auto trace = pending[pending.Count() - 1];
					pending.RemoveAt(pending.Count() - 1);
					auto segment = GetTraceExec(trace->traceExecRef)->branchData.forwardTrace;
					if (segment == exclude || paths.segments.Contains(segment.handle)) continue;
					if (enclosing && !enclosing->segments.Contains(segment.handle)) continue;
					auto head = GetTrace(segment);
					if (head->traceExecRef < begin->traceExecRef) continue;
					paths.segments.Add(segment.handle);
					if (segment == begin) continue;

					// This includes earlier merges in the overridedAmbiguity chain.
					auto predecessor = head->predecessors.first;
					while (predecessor != nullref)
					{
						auto prev = GetTrace(predecessor);
						pending.Add(prev);
						predecessor = prev->predecessors.siblingNext;
					}
				}
			}

/***********************************************************************
BuildStepListThroughAmbiguity
***********************************************************************/

			ExecutionStepLinkedList TraceManager::BuildStepListThroughAmbiguity(
				Trace*& currentTrace,
				vint32_t& currentIns,
				TraceAmbiguity* ta,
				BSL_Guidance* enclosing
			)
			{
				ExecutionStepLinkedList result;

				auto taFirst = GetTrace(ta->firstTrace);
				auto taLast = GetTrace(ta->lastTrace);
				auto taFirstExec = GetTraceExec(taFirst->traceExecRef);
				auto taLastExec = GetTraceExec(taLast->traceExecRef);
				vint32_t prefixExtra = ta->prefix - taFirstExec->insLists.countAll;
				vint32_t postfixExtra = ta->postfix - taLastExec->insLists.countAll;

				// A nested prefix can start inside the same group of successor instructions.
				auto firstCount = taFirstExec->insLists.countAll;
				auto consumed = currentTrace == taFirst && currentIns > firstCount ? currentIns - firstCount : 0;
				if (currentTrace != taFirst || (currentIns < firstCount && currentIns < ta->prefix))
				{
					auto step = GetExecutionStep(executionSteps.Allocate());
					step->et_i.startTrace = currentTrace->allocatedIndex;
					step->et_i.startIns = currentIns;
					if (ta->prefix == 0)
					{
						if (taFirst->predecessors.first != taFirst->predecessors.last)
						{
							throw TraceException(*this, ta, nullptr, TRACE_MAMAGER_PHRASE, L"The prefix of the TraceAmbiguity is 0, but its firstTrace is a merge trace.");
						}
						auto taFirstPrev = GetTrace(taFirst->predecessors.first);
						auto taFirstPrevExec = GetTraceExec(taFirstPrev->traceExecRef);
						step->et_i.endTrace = taFirstPrev->allocatedIndex;
						step->et_i.endIns = taFirstPrevExec->insLists.countAll - 1;
					}
					else if (prefixExtra <= 0)
					{
						step->et_i.endTrace = taFirst->allocatedIndex;
						step->et_i.endIns = ta->prefix - 1;
					}
					else
					{
						step->et_i.endTrace = taFirst->allocatedIndex;
						step->et_i.endIns = taFirstExec->insLists.countAll - 1;
					}
					AppendStepsAfterList({ step, step }, result);
				}

				ExecutionStepTree branches;
				BSL_Guidance paths{ ta,branches };
				auto successor = taFirst->successors.first;
				if (enclosing)
				{
					CollectAmbiguityPaths(paths, taFirst, enclosing, nullptr);
					if (prefixExtra >= 0)
					{
						while (successor != nullref && !paths.segments.Contains(successor.handle))
						{
							successor = GetTrace(successor)->successors.siblingNext;
						}
						if (successor == nullref)
						{
							throw TraceException(*this, ta, nullptr, TRACE_MAMAGER_PHRASE, L"No successor leads to the ambiguity merge.");
						}
					}
				}

				if (prefixExtra > consumed)
				{
					auto step = GetExecutionStep(executionSteps.Allocate());
					step->et_i = { successor.handle,consumed,successor.handle,prefixExtra - 1 };
					AppendStepsAfterList({ step,step }, result);
				}

				// A prefix ending on the fork belongs to the surrounding object.
				auto begin = GetExecutionStep(executionSteps.Allocate());
				begin->type = ExecutionType::RA_Begin;
				begin->et_ra.trace = prefixExtra < 0 ? taFirst->allocatedIndex : successor.handle;
				begin->et_ra.type = -1;
				AppendStepsAfterList({ begin,begin }, result);

				BuildStepList(taFirst, ta->prefix, taLast, -postfixExtra - 1, &paths);
				if (!branches.firstLeaf || branches.firstLeaf == branches.lastLeaf)
				{
					throw TraceException(*this, ta, nullptr, TRACE_MAMAGER_PHRASE, L"Missing ambiguity branches.");
				}
				AppendStepsAfterList(ConvertStepTreeToList(branches), result);
				auto end = CreateResolveAmbiguityStep(ta);
				AppendStepsAfterList({ end,end }, result);

				// Step (currentTrace, currentIns) forward to right after TraceAmbiguity
				if (postfixExtra > 0)
				{
					// at the moment taLast should be taMerge
					// TraceAmbiguity ends at each predecessor of taMerge, instead of after taMerge
					auto taLastPredecessor = GetTrace(taLast->predecessors.first);
					auto taLastPredecessorExec = GetTraceExec(taLastPredecessor->traceExecRef);
					auto step = GetExecutionStep(executionSteps.Allocate());
					step->et_i.startTrace = taLastPredecessor->allocatedIndex;
					step->et_i.startIns = taLastPredecessorExec->insLists.countAll - postfixExtra;
					step->et_i.endTrace = taLastPredecessor->allocatedIndex;
					step->et_i.endIns = taLastPredecessorExec->insLists.countAll - 1;
					AppendStepsAfterList({ step, step }, result);
				}

				currentTrace = taLast;
				currentIns = postfixExtra < 0 ? -postfixExtra : 0;
				return result;
			}

/***********************************************************************
BuildStepList
***********************************************************************/

			ExecutionStepLinkedList TraceManager::BuildStepList(
				Trace* startTrace,
				vint32_t startIns,
				Trace* endTrace,
				vint32_t endIns,
				BSL_Guidance* guidance,
				ExecutionStep* parent)
			{
				ExecutionStepLinkedList result;
				auto current = startTrace;
				auto ins = startIns;
				auto appendRange = [&](Trace* last, vint32_t lastIns)
				{
					if (current->traceExecRef > last->traceExecRef || (current == last && ins > lastIns + 1))
					{
						throw TraceException(*this, current, last, TRACE_MAMAGER_PHRASE, L"Execution range starts past its end.");
					}
					if (current == last && ins == lastIns + 1) return;
					auto step = GetExecutionStep(executionSteps.Allocate());
					step->et_i = { current->allocatedIndex,ins,last->allocatedIndex,lastIns };
					AppendStepsAfterList({ step,step }, result);
				};

				while (current != endTrace)
				{
					auto exec = GetTraceExec(current->traceExecRef);
					auto critical = exec->nextAmbiguityCriticalTrace != nullref ? current : GetTrace(exec->branchData.forwardTrace);
					while (critical->traceExecRef < current->traceExecRef)
					{
						auto next = GetTraceExec(critical->traceExecRef)->nextAmbiguityCriticalTrace;
						if (next == nullref) break;
						critical = GetTrace(next);
					}
					if (critical->traceExecRef < current->traceExecRef || critical->traceExecRef >= endTrace->traceExecRef) break;

					auto criticalExec = GetTraceExec(critical->traceExecRef);
					TraceAmbiguity* nested = nullptr;
					auto link = criticalExec->ambiguityBegins;
					while (link != nullref)
					{
						auto entry = GetTraceAmbiguityLink(link);
						link = entry->previous;
						auto ta = GetTraceAmbiguity(entry->ambiguity);
						// A shared prefix can contain the active region and other
						// independent regions with the same start or fork.
						if (guidance && ta == guidance->active) continue;
						if (current == critical && ins > ta->prefix) continue;

						// An intermediate merge can report the end of an object
						// on a sibling arm, or beyond a later join. Only resolve
						// independently if every path to that end goes through it.
						auto last = GetTrace(ta->lastTrace);
						auto merge = GetTrace(ta->mergeTrace);
						auto segment = GetTrace(GetTraceExec(last->traceExecRef)->branchData.forwardTrace);
						while (segment && segment->traceExecRef > merge->traceExecRef)
						{
							segment = StepForward(segment);
						}
						if (segment != merge) continue;
						if (guidance)
						{
							if (last->traceExecRef >= endTrace->traceExecRef) continue;

							// A merge immediately before the same result slot is
							// another group of peer candidates for that slot.
							if (ta->postfix == 0 && endIns == -1 && last->successorCount == 1 && last->successors.first == endTrace) continue;
							if (guidance->segments.Count() == 0)
							{
								CollectAmbiguityPaths(*guidance, GetTrace(guidance->active->firstTrace), nullptr, nullptr);
							}
							if (!guidance->segments.Contains(ta->mergeTrace.handle)) continue;
						}
						nested = ta;
						break;
					}

					if (nested)
					{
						if (guidance)
						{
							// Paths through the nested merge form one object. Replay
							// the remaining paths with their own copy of this prefix.
							BSL_Guidance bypass{ guidance->active,guidance->branches };
							CollectAmbiguityPaths(bypass, critical, guidance, GetTrace(nested->mergeTrace));
							if (bypass.segments.Contains(criticalExec->branchData.forwardTrace.handle))
							{
								if (result.first) result.first->parent = parent;
								auto shared = result.last ? result.last : parent;
								auto from = current;
								auto fromIns = ins;
								auto steps = BuildStepListThroughAmbiguity(current, ins, nested, guidance);
								steps.first->parent = shared;
								BuildStepList(current, ins, endTrace, endIns, guidance, steps.last);
								BuildStepList(from, fromIns, endTrace, endIns, &bypass, shared);
								return {};
							}
						}
						auto steps = BuildStepListThroughAmbiguity(current, ins, nested, guidance);
						AppendStepsAfterList(steps, result);
						continue;
					}

					auto count = criticalExec->insLists.countAll;
					if (critical->successorCount > 1)
					{
						if (!guidance)
						{
							throw TraceException(*this, current, critical, TRACE_MAMAGER_PHRASE, L"Unclaimed branch outside an ambiguity.");
						}
						auto extra = current == critical && ins > count ? ins - count : 0;
						if (!extra) appendRange(critical, count - 1);
						if (result.first) result.first->parent = parent;
						auto successor = critical->successors.first;
						bool found = false;
						while (successor != nullref)
						{
							auto next = GetTrace(successor);
							if (guidance->segments.Count() == 0 || guidance->segments.Contains(successor.handle))
							{
								found = true;
								BuildStepList(next, extra, endTrace, endIns, guidance, result.last ? result.last : parent);
							}
							successor = next->successors.siblingNext;
						}
						if (!found)
						{
							throw TraceException(*this, critical, endTrace, TRACE_MAMAGER_PHRASE, L"No branch reaches the selected merge.");
						}
						return {};
					}

					if (critical->successors.first == nullref)
					{
						throw TraceException(*this, critical, endTrace, TRACE_MAMAGER_PHRASE, L"Missing successor before the end of an execution range.");
					}
					// A postfix shared by the predecessors ends on the selected
					// incoming arm, even if the preceding segment contained forks.
					if (endIns < -1 && critical->successors.first == endTrace)
					{
						endTrace = critical;
						endIns += count;
						break;
					}
					appendRange(critical, count - 1);
					current = GetTrace(critical->successors.first);
					ins = 0;
				}

				if (endIns < -1)
				{
					throw TraceException(*this, current, endTrace, TRACE_MAMAGER_PHRASE, L"Missing predecessor for an ambiguity postfix.");
				}
				appendRange(endTrace, endIns);
				if (guidance)
				{
					auto leaf = GetExecutionStep(executionSteps.Allocate());
					leaf->type = ExecutionType::RA_Branch;
					leaf->et_ra.trace = guidance->active->lastTrace.handle;
					leaf->et_ra.type = -1;
					AppendStepsAfterList({ leaf,leaf }, result);
					result.first->parent = parent;
					AppendLeafToTree(leaf, guidance->branches);
					return {};
				}
				return result;
			}

/***********************************************************************
BuildExecutionOrder
***********************************************************************/

			void TraceManager::BuildExecutionOrder()
			{
				// get the instruction range
				auto startTrace = initialTrace;
				vint32_t startIns = 0;
				auto endTrace = concurrentTraces->Get(0);
				vint32_t endIns = GetTraceExec(endTrace->traceExecRef)->insLists.countAll - 1;

				auto steps = BuildStepList(startTrace, startIns, endTrace, endIns, nullptr);
				{
					auto current = steps.last;
					while (current != steps.first)
					{
						auto parent = GetExecutionStep(current->parent);
						parent->next = current;
						current = parent;
					}
				}
				firstStep = steps.first;
			}
#undef TRACE_MAMAGER_PHRASE
		}
	}
}
