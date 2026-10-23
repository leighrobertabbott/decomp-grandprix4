"""gp4lift: the verified static lift of GP4.exe (plan: build/research/fast_path_plan.md, M1).

Only the catalog exists so far: ``python -m gp4re.lift.catalog`` writes build/lift/catalog.json,
the read-only inventory of everything a lifter has to handle (entries, jump tables, code
pointers, indirect sites, non-local control, instruction forms, flags liveness).
"""
