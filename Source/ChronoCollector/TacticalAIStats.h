#pragma once

#include "CoreMinimal.h"
#include "Stats/Stats.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

// Run console command `stat TacticalAI` in PIE to display live C++ microsecond execution metrics
DECLARE_STATS_GROUP(TEXT("TacticalAI"), STATGROUP_TacticalAI, STATCAT_Advanced);