/* Compatibility shims for building ntsync against an unpatched GKI 5.10 tree.
 *
 * ntsync.c is written against newer lockdep helpers (lockdep_assert(),
 * LOCK_STATE_*). WildKernels carries these as a patch to
 * include/linux/lockdep.h; here they are supplied from the module side so the
 * kernel source stays untouched.
 *
 * With CONFIG_LOCKDEP off (the config used for this build) lockdep_is_held()
 * is "always held" and every assertion compiles to nothing, so the module
 * references no lockdep symbols at all.
 */
#ifndef _NTSYNC_COMPAT_H
#define _NTSYNC_COMPAT_H

#include <linux/kernel.h>
#include <linux/lockdep.h>

#ifndef LOCK_STATE_UNKNOWN
#define LOCK_STATE_UNKNOWN	(-1)
#endif
#ifndef LOCK_STATE_NOT_HELD
#define LOCK_STATE_NOT_HELD	0
#endif
#ifndef LOCK_STATE_HELD
#define LOCK_STATE_HELD		1
#endif

#ifndef lockdep_assert
#ifdef CONFIG_LOCKDEP
#define lockdep_assert(cond)		do { WARN_ON(debug_locks && !(cond)); } while (0)
#define lockdep_assert_once(cond)	do { WARN_ON_ONCE(debug_locks && !(cond)); } while (0)
#else
#define lockdep_assert(cond)		do { } while (0)
#define lockdep_assert_once(cond)	do { } while (0)
#endif
#endif

#ifndef lockdep_assert_none_held_once
#define lockdep_assert_none_held_once()	do { } while (0)
#endif

#endif /* _NTSYNC_COMPAT_H */
