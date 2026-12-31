#include "pgduckdb/pg/interrupts.hpp"

#ifdef _WIN32
#include "pgduckdb/utility/main_thread_dispatcher.hpp"
#endif

extern "C" {
#include "postgres.h"

#include "miscadmin.h"
#include "storage/proc.h" // TransactionTimeout
}

namespace pgduckdb::pg {

bool
QueryInterruptPending(bool include_held_cancel) {
#ifdef WIN32
	/* Dispatch queued signals on the backend's main thread, as PostgreSQL does. */
	if (MainThreadDispatcher::IsMainThread() && UNBLOCKED_SIGNAL_QUEUE()) {
		pgwin32_dispatch_queued_signals();
	}
#endif
	if (InterruptHoldoffCount != 0 || CritSectionCount != 0) {
		// Postgres does not process any interrupt now
		return false;
	}
	if (ProcDiePending) {
		return true;
	}
	if (QueryCancelPending && (include_held_cancel || QueryCancelHoldoffCount == 0)) {
		return true;
	}
#if PG_VERSION_NUM >= 170000
	if (TransactionTimeoutPending && TransactionTimeout > 0) {
		return true;
	}
#endif
	return false;
}

void
ProcessInterrupts() {
	::ProcessInterrupts();
}

} // namespace pgduckdb::pg
