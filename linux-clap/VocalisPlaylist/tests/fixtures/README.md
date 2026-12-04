# Compatibility fixtures

The eight binary `.vplaylist` files were captured from the Release processor before
this debugging pass on 2026-10-18, using AuditTests' capture mode. They preserve
schema 1, factory IDs 0–7 and all nine actual parameter values. AuditTests reads
these files and compares them against the original factory table, then exercises
repeated restore cycles. Do not regenerate them to accommodate a failing test.
