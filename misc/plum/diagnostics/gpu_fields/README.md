# GPU field matching regression

Some unrelated metadata keys contain a device fragment and a failure fragment.
A case-insensitive matcher can see both in a single message and report a false
graphics alert. The patch excludes only the embedded matches in the two exact
keys. A real error in the same message still counts.

Run `python3 -IB misc/plum/diagnostics/gpu_fields/test_gpu_fields.py -v` from
the repository root. The fixture exercises only the two lexical patterns.
It does not implement the full alert classifier or determine whether to stop a run.

`semantic.patch` is a review delta for the external test harness. Its target
is outside this engine repository. Neither the sample nor the patch is loaded
by Godot. The test uses synthetic text and needs no device or system log access.
