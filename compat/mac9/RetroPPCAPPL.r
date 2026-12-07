#include "Processes.r"
#include "CodeFragments.r"

#ifndef CFRAG_NAME
#define CFRAG_NAME "SwedenMC"
#endif

#define APP_STACK_SIZE (16 * 1024 * 1024)
#define APP_PREF_SIZE (128 * 1024 * 1024)
#define APP_MIN_SIZE (64 * 1024 * 1024)

resource 'cfrg' (0) {
	{
		kPowerPCCFragArch, kIsCompleteCFrag, kNoVersionNum, kNoVersionNum,
		APP_STACK_SIZE, kNoAppSubFolder,
		kApplicationCFrag, kDataForkCFragLocator, kZeroOffset, kCFragGoesToEOF,
		CFRAG_NAME
	}
};

resource 'SIZE' (-1) {
	reserved,
	acceptSuspendResumeEvents,
	reserved,
	cannotBackground,
	needsActivateOnFGSwitch,
	backgroundAndForeground,
	getFrontClicks,
	ignoreChildDiedEvents,
	is32BitCompatible,
	notHighLevelEventAware,
	onlyLocalHLEvents,
	notStationeryAware,
	dontUseTextEditServices,
	reserved,
	reserved,
	reserved,
	APP_PREF_SIZE,
	APP_MIN_SIZE
};
