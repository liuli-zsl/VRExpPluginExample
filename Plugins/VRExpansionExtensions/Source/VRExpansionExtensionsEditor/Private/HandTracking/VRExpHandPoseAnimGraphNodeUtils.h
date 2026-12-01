// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HandTracking/VRExpHandPoseTypes.h"

class FCompilerResultsLog;
class UEdGraphNode;
class USkeleton;

namespace VRExpHandPoseAnimGraphNodeUtils
{
	void ValidateHandConfig(
		const FText& ConfigLabel,
		const FVRExpHandPoseConfig& Config,
		USkeleton* ForSkeleton,
		FCompilerResultsLog& MessageLog,
		UEdGraphNode* GraphNode);
}
