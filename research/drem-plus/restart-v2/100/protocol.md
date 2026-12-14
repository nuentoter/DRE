# 100 restart

Compact payload estimates omit decoding and framing.

Build exact roundtrip vectors with headers, truncated and malformed inputs, and state versus history requirements.

Diagnostic. Reconstruct all cells, reject broken magic, version and length, explicitly exclude history.

Reject loss of required fields, accepted malformed frames or missing conversion time.

[Common protocol](../PROTOCOL.md) applies.
