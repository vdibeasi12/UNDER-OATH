#pragma once

#include "CoreMinimal.h"
#include "Core/UOStateRules.h"

/**
 * Dialogue data model. A dialogue is a set of nodes. Each node is one line
 * from one speaker, with optional effects applied when the line is shown and
 * optional choices. See Docs/MODDING.md for the file format.
 */

struct UNDEROATH_API FUODialogueChoice
{
	FText Text;
	TArray<FUOStateCondition> Conditions;
	TArray<FUOStateEffect> Effects;
	/** Node to show next. None ends the conversation. */
	FName Next;
};

struct UNDEROATH_API FUODialogueNode
{
	FName Id;
	FText Speaker;
	FText Text;
	TArray<FUOStateEffect> Effects;
	TArray<FUODialogueChoice> Choices;
	/** Used when the node has no choices. None ends the conversation. */
	FName Next;
};

struct UNDEROATH_API FUODialogueStart
{
	TArray<FUOStateCondition> Conditions;
	FName Node;
};

struct UNDEROATH_API FUODialogue
{
	FName Id;
	/** File the dialogue was loaded from, for error messages. */
	FString Source;
	/** Checked in order; the first entry whose conditions pass is used. */
	TArray<FUODialogueStart> Starts;
	FName DefaultStart;
	TMap<FName, FUODialogueNode> Nodes;

	const FUODialogueNode* FindNode(FName NodeId) const;

	/** Picks the opening node for the current state. */
	FName ResolveStart(const FUOPersistentState& State) const;

	/**
	 * Parses one dialogue from JSON text and validates every node reference.
	 * On failure returns false and sets OutError to a message a mod author can act on.
	 */
	static bool ParseJson(const FString& JsonText, FUODialogue& Out, FString& OutError);
};
