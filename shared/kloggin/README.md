# Logging

`LogDispatcher` owns at most one configured console sink and one file sink. Add
each sink by moving it into `emplace`; attempting to fill an occupied slot
returns `false` and leaves the existing sink intact. This prevents a live file
writer and its rotation state from being replaced accidentally.

The dispatch methods return `false` when their sink is not configured and
otherwise call that sink and return `true`. Sink write exceptions propagate to
the caller. `AsyncWorker` handles the console and file write paths separately
so a failure in one does not prevent attempting the other.

`FileSink` appends to an existing path by default. Its
`clear_existing_file_on_start` template argument can be set to `true` to
truncate that path when the sink is constructed.
