#pragma once

// Beta testers' builds keep a log of what was done, so a bug report can say how the plugin got where
// it was, and add Menu > Report a bug or idea. A build is one only when it is compiled with
// KRONOS_BETA_DIAGNOSTICS=1; regular builds never set it. A note written through this macro costs
// nothing elsewhere: without the switch its arguments are not compiled at all, so neither the code nor
// the words reach a regular binary. See docs/beta-feedback.md.
#if KRONOS_BETA_DIAGNOSTICS
 #include "KronosBeta.h"
 #define KRONOS_BETA_NOTE(processor, text) (processor).betaSession.event (text)
#else
 #define KRONOS_BETA_NOTE(processor, text) do {} while (false)
#endif
