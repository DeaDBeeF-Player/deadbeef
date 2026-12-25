#ifndef scriptable_dsp_h
#define scriptable_dsp_h

#include "scriptable.h"
#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

void
scriptableDspInit(DB_functions_t *deadbeef);

scriptableItem_t *
scriptableDspRoot (scriptableItem_t *scriptableRoot);

void
scriptableDspLoadPresets (scriptableItem_t *scriptableRoot);

scriptableItem_t *
scriptableDspNodeItemFromDspContext (ddb_dsp_context_t *context);

scriptableItem_t *
scriptableDspPresetFromDspChain (ddb_dsp_context_t *chain);

/// Takes over the parameters and the on/off states of the chain, without telling anybody about the changes.
/// Returns 0 on success, or -1, without any change, if the preset doesn't have the same plugins in the same order.
int
scriptableDspPresetUpdateFromDspChain (scriptableItem_t *preset, ddb_dsp_context_t *chain);

ddb_dsp_context_t *
scriptableDspConfigToDspChain (scriptableItem_t *item);

/// The @c isSubItemNameAllowed of the lists of presets, DSP and encoder presets: the name is also the one of the file.
int
scriptableIsPresetNameAllowed (scriptableItem_t *presetList, const char *name);

#ifdef __cplusplus
}
#endif

#endif /* scriptable_dsp_h */
