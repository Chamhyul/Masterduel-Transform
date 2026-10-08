#include "AEConfig.h"
#include "AE_EffectVers.h"

#ifndef AE_OS_WIN
	#include <AE_General.r>
#endif
	
resource 'PiPL' (16000) {
	{	/* array properties: 12 elements */
		/* [1] */
		Kind {
			AEEffect
		},
		/* [2] */
		Name {
			"MasterDual Transform"
		},
		/* [3] */
		Category {
			"Transform"
		},
#ifdef AE_OS_WIN
    #if defined(AE_PROC_INTELx64)
		CodeWin64X86 {"EffectMain"},
    #elif defined(AE_PROC_ARM64)
		CodeWinARM64 {"EffectMain"},
    #endif
#elif defined(AE_OS_MAC)
		CodeMacARM64 {"EffectMain"},
		CodeMacIntel64 {"EffectMain"},
#endif
		/* [6] */
		AE_PiPL_Version {
			2,
			0
		},
		/* [7] */
		AE_Effect_Spec_Version {
			PF_PLUG_IN_VERSION,
			PF_PLUG_IN_SUBVERS
		},
		/* [8] */
		AE_Effect_Version {
		#ifdef AE_OS_MAC
			42497	/* PF_VERSION(0, 1, 4, PF_Stage_RELEASE, 1) */
		#else
			38913	/* PF_VERSION(0, 1, 3, PF_Stage_DEVELOP, 1) */
		#endif
		},
		/* [9] */
		AE_Effect_Info_Flags {
			0
		},
		/* [10] */
		AE_Effect_Global_OutFlags {
			0x208044	/* 0x8044 | PF_OutFlag_I_AM_OBSOLETE: hide from AE Effects menu */
		},
		AE_Effect_Global_OutFlags_2 {
			0x08
		},
		/* [11] */
		AE_Effect_Match_Name {
			"AutoTransform"
		},
		/* [12] */
		AE_Reserved_Info {
			8
		},
		/* [13] */
		AE_Effect_Support_URL {
			"https://github.com"
		}
	}
};
