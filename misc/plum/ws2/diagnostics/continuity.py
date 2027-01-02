"""Post-close formatter. Does not sample, monitor, classify severity or launch.
Use only after the matching first STOP is durable and necessary cleanup complete.
The tuple and winning token must stay in the same owner process.
"""
import math

FIELDS = ("index", "internal", "scale", "bounds", "mode_pixels", "hz",
          "active", "asleep", "main")
NO_DETAIL = {"branch": "UNKNOWN", "available": False}


def _num(x):
    return type(x) in (float, int) and math.isfinite(x)


def _panels(rows):
    if type(rows) is not list or len(rows) > 64:
        return False
    for i, r in enumerate(rows):
        if type(r) is not dict or set(r) != set(FIELDS):
            return False
        if type(r["index"]) is not int or r["index"] != i:
            return False
        for k in ("internal", "active", "asleep", "main"):
            if type(r[k]) is not bool and not (type(r[k]) is int and r[k] in (0, 1)):
                return False
        for k, n in (("bounds", 4), ("mode_pixels", 2)):
            if type(r[k]) is not list or len(r[k]) != n or not all(_num(v) for v in r[k]):
                return False
        if not (_num(r["hz"]) and _num(r["scale"])):
            return False
    return True


def _without_index(rows):
    return [{k:r[k] for k in FIELDS if k!="index"} for r in rows]


def _same_bag(before, after):
    left = _without_index(before)
    for r in _without_index(after):
        if r not in left:
            return False
        left.remove(r)
    return not left


def report(pending, winning_token, first_stop_ns):
    """Input: (token, checked_ns, branch, idle, required_idle, baseline, observed).
    Only pass an opaque new object() from the winning call at both ends.
    Times use the same monotonic origin. No persistent identifiers in output."""
    try:
        if type(pending) is not tuple or len(pending) != 7:
            return dict(NO_DETAIL)
        token, t, branch, age, required, before, after = pending
        if type(token) is not object or token is not winning_token:
            return dict(NO_DETAIL)
        if type(t) is not int or type(first_stop_ns) is not int or not 0 <= t <= first_stop_ns:
            return dict(NO_DETAIL)
        out = dict(available=True, check_to_stop_ns=first_stop_ns-t)
        if branch == "idle":
            if not _num(required) or required < 0:
                return dict(NO_DETAIL)
            if type(age) not in (float,int):
                return dict(NO_DETAIL)
            if not _num(age) or age < 0:
                return dict(out,branch="IDLE_INVALID",threshold_s=required)
            if age >= required:
                return dict(NO_DETAIL)
            return dict(out,branch="IDLE_SHORT",idle_s=age,threshold_s=required)
        if branch == "panels":
            if before == after:
                return dict(NO_DETAIL)
            if not _panels(before) or not _panels(after) or not before or not after:
                return dict(out,branch="PANELS_MISMATCH",detail="UNAVAILABLE")
            changed = [k for k in FIELDS if any(x[k]!=y[k] for x,y in zip(before,after))]
            return dict(out,branch="PANELS_MISMATCH",before_n=len(before),after_n=len(after),
                        fields_by_position=changed,same_multiset_without_index=_same_bag(before,after))
        if branch == "focus_lost":
            return dict(out,branch="TARGET_FOCUS")
    except Exception:
        pass
    return dict(NO_DETAIL)
